"""The engine settings of the game without the logos it shows before the loading screen (Habby, Hotoon, Gorilla), and
with the statistics of Unity off (UnityConnectSettings: they went to cloud.unity3d.com at every start).

They are the splash screen of Unity: PlayerSettings.m_SplashScreenLogos in globalgamemanagers. The list becomes empty and the
switches false; the file keeps its length and everything else.
Usage: python tools/assets/remove_splash_logos.py --out <globalgamemanagers>
"""
import argparse, json, pathlib, struct, zipfile

import make_robin_model as base
import UnityPy

MEMBER = 'assets/bin/Data/globalgamemanagers'


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--out', type=pathlib.Path, required=True)
    a = p.parse_args()
    data = zipfile.ZipFile(base.REPO / json.loads((base.REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk']).read(MEMBER)
    settings = lambda b: next(o for o in UnityPy.load(b).assets[0].objects.values() if o.type.name == 'PlayerSettings')
    player = settings(data)
    before, raw = player.read_typetree(), bytes(player.get_raw_data())
    logos = before['m_SplashScreenLogos']
    old = struct.pack('<i', len(logos)) + b''.join(struct.pack('<iqf', l['logo']['m_FileID'], l['logo']['m_PathID'], l['duration']) for l in logos)
    if len(logos) != 1 or raw.count(old) != 1 or data.count(raw) != 1:
        raise SystemExit('unexpected engine settings')
    new = raw.replace(old, struct.pack('<i', 0))
    data = data.replace(raw, new + bytes(len(raw) - len(new)))
    # The entry of the object in the table of the file: id, start, length.
    entry = struct.pack('<q', player.path_id)
    at = [i for i in range(len(data) - 24) if data[i:i + 8] == entry and struct.unpack_from('<I', data, i + 16)[0] == len(raw)]
    if len(at) != 1:
        raise SystemExit('the entry of the settings was not found once')
    data = data[:at[0] + 16] + struct.pack('<I', len(new)) + data[at[0] + 20:]
    after = settings(data).read_typetree()
    before['m_SplashScreenLogos'] = []
    if after != before:
        raise SystemExit('the new settings read differently')
    connect = lambda b: next(o for o in UnityPy.load(b).assets[0].objects.values() if o.type.name == 'UnityConnectSettings')
    raw, tree = bytes(connect(data).get_raw_data()), connect(data).read_typetree()
    # Everything that starts or sends, in the object and in its parts (Analytics, Crash Reporting...).
    off = lambda d: {k: off(v) if isinstance(v, dict) else False if k in ('m_Enabled', 'm_InitializeOnStartup') else v for k, v in d.items()}
    want = off(tree)
    # Every `true` of the object is a byte 1: the ones whose change gives exactly the settings wanted.
    new = bytearray(raw)
    for i in [i for i in range(len(raw)) if raw[i] == 1]:
        trial = data.replace(raw, bytes(new[:i] + b'\0' + new[i + 1:]))
        got = connect(trial).read_typetree() if data.count(raw) == 1 else None
        flat = lambda t: {**{k: v for k, v in t.items() if not isinstance(v, dict)}, **{(k, x): y for k, v in t.items() if isinstance(v, dict) for x, y in v.items()}}
        now, goal, was = flat(got), flat(want), flat(tree)
        if any(now[k] != was[k] for k in was) and all(now[k] in (was[k], goal[k]) for k in was):
            new[i] = 0
    data = data.replace(raw, bytes(new))
    checked = connect(data).read_typetree() == want
    # And the addresses lead nowhere: a name of the same length that can never exist.
    data = data.replace(b'cloud.unity3d.com', b'off-line0.invalid')
    if not checked or b'cloud.unity3d.com' in data or settings(data).read_typetree() != before:
        raise SystemExit('the statistics of Unity were not turned off')
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_bytes(data)
    print('%s: %d logo(s) removed, statistics off' % (a.out.name, len(logos)))


if __name__ == '__main__':
    main()
