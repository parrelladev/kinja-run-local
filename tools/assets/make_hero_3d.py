"""Put a hero of the game, in 3D and standing still, in a file a page can draw: offline/assets/ui/hero3d_<id>.js.

Everything comes from the APK or from this project: mesh and paint (4004 and 4005 are ours), skeleton (the prefab of
the hero screen) and movement (an animation of the game, decoded here). Reading the pose from the running game does
not work: the hero screen's controller goes back to the run by itself. hero3d.js draws the result.
How it all works, and how to use it for something else: docs/development/HERO_3D_PAGES.md.
Usage: python tools/assets/make_hero_3d.py [--heroes 1001,4005] [--clip cat01_settle] [--out <folder>]
       python tools/assets/make_hero_3d.py --list idle   (animations of the game with this word in the name)
"""
import argparse, base64, io, json, pathlib, struct, zipfile, zlib

import make_robin_model as base
import numpy as np
import UnityPy
from PIL import Image

UI = base.REPO / 'offline' / 'assets' / 'ui'
# Where the mesh is: prefab bundle and name of its renderer, or our own bundle and paint.
ORIGINAL = {1001: ('clientgameobjects2.ht', 'kinjia'), 4002: ('clientgameobjectsc.ht', 'Starknight'), 4003: ('clientgameobjects4.ht', 'Count_low')}
OURS = {4004: 'robin', 4005: 'mage'}
SKELETON = {1001: 'display_cat01', 4002: 'display_cat_tsar', 4003: 'display_cat_count', 4004: 'display_cat01', 4005: 'display_cat01'}
# Standing animations of the game: bundle and object.
CLIPS = {
    'cat01_settle': ('clientgameobjectscharacters5.ht', 6592033871170860336),
    'a_settle': ('clientgameobjectscharacters8.ht', -1550091962939653943),
    'b_settle': ('clientgameobjectscharacters8.ht', 5030091337951090114),
    'burst_settle': ('clientgameobjectscharactersb8.ht', -4200840851594586896),
    'robin_ui': ('clientgameobjectscharacters4.ht', 7755546061653421442),
}
# The clip made for each skeleton, and the one each hero uses.
OWN = {'display_cat01': 'cat01_settle', 'display_cat_tsar': 'a_settle', 'display_cat_count': 'cat01_settle'}
POSE = {1001: 'cat01_settle', 4002: 'a_settle', 4003: 'b_settle', 4004: 'robin_ui', 4005: 'cat01_settle'}
# Which way each pose looks best, in radians.
TURN = {'cat01_settle': 3.6, 'a_settle': 2.6, 'b_settle': 3.6, 'burst_settle': 3.6, 'robin_ui': 3.6}
FRAMES = 40
PAINT = 2048  # largest side of the picture
UNIT = 4096   # the matrices travel as 16 bit integers


class Game:
    """Objects of the APK by file name and id, opening each bundle once."""

    def __init__(self, apk):
        self.apk, self.env, self.where = apk, {}, {}
        self.names = [n for n in apk.namelist() if 'AssetBundles/Android/client' in n and n.endswith('.ht')]

    def bundle(self, name):
        if name not in self.env:
            self.env[name] = {o.path_id: o for o in UnityPy.load(self.apk.read(name)).objects}
            for o in self.env[name].values():
                self.where[o.assets_file.name.lower()] = name
        return self.env[name]

    def follow(self, source, pointer, kinds):
        if pointer['m_FileID'] == 0:
            return self.bundle(self.where[source.assets_file.name.lower()])[pointer['m_PathID']]
        file = source.assets_file.externals[pointer['m_FileID'] - 1].path.split('/')[-1].lower()
        for name in ([self.where[file]] if file in self.where else [n for n in self.names if any(k in n for k in kinds)]):
            objects = self.bundle(name)
            if self.where.get(file) == name:
                return objects[pointer['m_PathID']]
        raise SystemExit('file %s not found' % file)


def original(game, bundle, renderer):
    objects = game.bundle(base.BUNDLES + bundle)
    for o in objects.values():
        if o.type.name == 'SkinnedMeshRenderer':
            d = o.read_typetree()
            if objects[d['m_GameObject']['m_PathID']].peek_name() == renderer and 'display' in ''.join(roots(objects, d['m_GameObject']['m_PathID'])):
                mesh = game.follow(o, d['m_Mesh'], ['characters'])
                material = game.follow(o, d['m_Materials'][0], ['material'])
                slots = dict((k, v) for k, v in material.read_typetree()['m_SavedProperties']['m_TexEnvs'])
                return mesh.read_typetree(), game.follow(material, slots['_MainTex']['m_Texture'], ['texture']).read().image
    raise SystemExit('renderer %s not found' % renderer)


def roots(objects, thing):
    """Name of the prefab a game object belongs to."""
    transform = next(o for o in objects.values() if o.type.name == 'Transform' and o.read_typetree()['m_GameObject']['m_PathID'] == thing)
    while True:
        t = transform.read_typetree()
        if t['m_Father']['m_PathID'] not in objects:
            return [objects[t['m_GameObject']['m_PathID']].peek_name()]
        transform = objects[t['m_Father']['m_PathID']]


def skeleton(game, bundle, prefab):
    """[path, parent, position, rotation, size] of every part of a prefab, parents first."""
    objects = game.bundle(base.BUNDLES + bundle)
    name = lambda t: objects[t['m_GameObject']['m_PathID']].peek_name()
    trees = {i: o.read_typetree() for i, o in objects.items() if o.type.name == 'Transform'}
    root = next(i for i, t in trees.items() if t['m_Father']['m_PathID'] == 0 and name(t) == prefab)
    parts, pending = [], [(root, -1, '')]
    while pending:
        i, parent, path = pending.pop(0)
        t = trees[i]
        parts.append([path, parent, [t['m_LocalPosition'][k] for k in 'xyz'], [t['m_LocalRotation'][k] for k in 'xyzw'], [t['m_LocalScale'][k] for k in 'xyz']])
        here = len(parts) - 1
        pending += [(c['m_PathID'], here, (path + '/' if path else '') + name(trees[c['m_PathID']])) for c in t['m_Children']]
    return parts


def animation(tree, times):
    """{(crc of the path, attribute): values at each time} of a clip: streamed, dense and constant curves."""
    clip = tree['m_MuscleClip']['m_Clip']['data']
    streamed, dense, constant = clip['m_StreamedClip'], clip['m_DenseClip'], clip['m_ConstantClip']['data']
    raw, at, keys = struct.pack('<%dI' % len(streamed['data']), *streamed['data']), 0, {}
    while at < len(raw):
        time, count = struct.unpack_from('<fi', raw, at)
        at += 8
        for _ in range(count):
            curve, *k = struct.unpack_from('<i4f', raw, at)
            at += 20
            keys.setdefault(curve, []).append((time, k))
    n, m = streamed['curveCount'], dense['m_CurveCount']
    values = np.zeros((len(times), n + m + len(constant)))
    for curve, list_ in keys.items():
        for f, time in enumerate(times):
            start, k = next((x for x in reversed(list_) if x[0] <= time), list_[0])
            d = time - start if np.isfinite(start) and start > -1e30 else 0
            values[f, curve] = ((k[0] * d + k[1]) * d + k[2]) * d + k[3]
    if m:
        samples = np.array(dense['m_SampleArray']).reshape(-1, m)
        place = np.clip((np.array(times) - dense['m_BeginTime']) * dense['m_SampleRate'], 0, len(samples) - 1)
        low = np.floor(place).astype(int)
        high, part = np.minimum(low + 1, len(samples) - 1), (place - low)[:, None]
        values[:, n:n + m] = samples[low] * (1 - part) + samples[high] * part
    values[:, n + m:] = constant
    out, at = {}, 0
    for b in tree['m_ClipBindingConstant']['genericBindings']:
        size = {1: 3, 2: 4, 3: 3, 4: 3}.get(b['attribute'], 1) if b['typeID'] == 4 else 1
        if b['typeID'] == 4:
            out[b['path'], b['attribute']] = values[:, at:at + size]
        at += size
    if at != values.shape[1]:
        raise SystemExit('%d curves read, the clip has %d' % (at, values.shape[1]))
    return out


def matrices(parts, moves, frame, own):
    """Place of every part, by its path. own: the clip was made for this skeleton, so its bone lengths are right too."""
    world, out = [], {}
    for n, (path, parent, p, q, s) in enumerate(parts):
        key = zlib.crc32(path.encode())
        if (key, 2) in moves:
            q = moves[key, 2][frame]
        if (key, 1) in moves and own:
            p = moves[key, 1][frame]
        if (key, 3) in moves and own:
            s = moves[key, 3][frame]
        x, y, z, w = np.array(q) / np.linalg.norm(q)
        m = np.eye(4)
        m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                              [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                              [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * s
        m[:3, 3] = p
        world.append(np.eye(4) if n == 0 else world[parent] @ m)
        out[path] = world[-1]
    return out


def text(array):
    return base64.b64encode(array.tobytes()).decode()


def convert(hero, tree, paint, parts, clip, own, turn):
    raw, views = base.channels(tree)
    binds = np.array([base.mat(b) for b in tree['m_BindPose']])
    seconds = clip['m_MuscleClip']['m_StopTime'] - clip['m_MuscleClip']['m_StartTime']
    moves = animation(clip, [clip['m_MuscleClip']['m_StartTime'] + seconds * k / FRAMES for k in range(FRAMES)])
    known = {zlib.crc32(p[0].encode()): p[0] for p in parts}
    print('hero %d: %d of %d animated parts are in this skeleton' % (hero, len({k for k, _ in moves if k in known}), len({k for k, _ in moves})))
    bones = [known.get(h) for h in tree['m_BoneNameHashes']]
    if None in bones:
        raise SystemExit('hero %d: %d bones without a place' % (hero, bones.count(None)))
    skin = np.array([[m[b] @ k for b, k in zip(bones, binds)] for m in (matrices(parts, moves, f, own) for f in range(FRAMES))])  # frame, bone, 4, 4
    position = views[0].astype(float)
    weight, joint = (views[12].astype(float), views[13].astype(int)) if 13 in views else (np.eye(1, 4).repeat(len(position), 0), np.zeros((len(position), 4), int))
    if weight.max() > 1.5:
        weight = weight / np.iinfo(views[12].dtype).max
    weight = np.pad(weight, ((0, 0), (0, 4 - weight.shape[1])))
    joint = np.pad(joint, ((0, 0), (0, 4 - joint.shape[1])))
    weight /= weight.sum(1, keepdims=True)
    # Corners of the same point that differ by a hair leave gaps, and the dark outline behind shows through them.
    _, first, twin = np.unique(np.round(np.c_[position * 5000, weight * 20 * (weight > 0.02), joint * (weight > 0.02)]).astype(int), axis=0, return_index=True, return_inverse=True)
    position, weight, joint = position[first][twin.ravel()], weight[first][twin.ravel()], joint[first][twin.ravel()]
    # What the page frames the hero with: the floor (lowest foot), the top, the middle and the reach to the sides.
    feet = np.isin(joint[np.arange(len(joint)), weight.argmax(1)], [n for n, b in enumerate(bones) if 'Foot' in b or 'Toe' in b])
    seen, floor = [], 9e9
    p = np.c_[position, np.ones(len(position))]
    low, high = np.full(3, 9e9), np.full(3, -9e9)
    for f in skin:
        moved = np.einsum('nk,nkij,nj->ni', weight, f[joint], p)[:, :3]
        low, high = np.minimum(low, moved.min(0)), np.maximum(high, moved.max(0))
        seen.append(moved)
        floor = min(floor, moved[feet][:, 1].min())
    middle = np.concatenate(seen).mean(0)
    across = np.concatenate([(m[:, 0] - middle[0]) * np.cos(turn) + (m[:, 2] - middle[2]) * np.sin(turn) for m in seen])
    index = np.frombuffer(bytes(tree['m_IndexBuffer']), '<u2' if tree.get('m_IndexFormat', 0) == 0 else '<u4').astype('<u2')
    picture = io.BytesIO()
    paint.convert('RGB').resize((min(PAINT, paint.width),) * 2, Image.LANCZOS).save(picture, 'WEBP', quality=88, method=6)
    limit = np.abs(position).max()
    data = {
        'vertices': len(position), 'bones': len(bones), 'frames': len(skin), 'seconds': round(seconds, 3), 'size': float(limit), 'unit': UNIT,
        'turn': turn, 'floor': round(float(floor), 4), 'top': round(float(high[1]), 4), 'middle': middle.round(4).tolist(), 'reach': round(float(np.abs(across).max()), 4),
        'position': text(np.round(position / limit * 32767).astype('<i2')), 'normal': text(np.round(np.clip(np.nan_to_num(views[1][:, :3].astype(float)), -1, 1) * 127).astype('i1')),
        'uv': text(np.round((views[4][:, :2].astype(float) % 1.000001) * 65535).astype('<u2')), 'joint': text(joint.astype('u1')),
        'weight': text(np.round(weight * 255).astype('u1')), 'index': text(index),
        'skin': text(np.round(np.clip(skin[:, :, :3, :], -7.9, 7.9) * UNIT).astype('<i2')),
        'paint': 'data:image/webp;base64,' + base64.b64encode(picture.getvalue()).decode()}
    return data


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--clip', choices=CLIPS)
    p.add_argument('--heroes', default='1001,4002,4003,4004,4005')
    p.add_argument('--out', type=pathlib.Path, default=UI)
    p.add_argument('--list', metavar='WORD')
    a = p.parse_args()
    apk = zipfile.ZipFile(base.REPO / json.loads((base.REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    game = Game(apk)
    if a.list is not None:
        for name in (n for n in game.names if 'characters' in n):
            for i, o in game.bundle(name).items():
                if o.type.name == 'AnimationClip' and a.list.lower() in o.peek_name().lower():
                    print(name.split('/')[-1], i, o.peek_name())
        return
    for hero in map(int, a.heroes.split(',')):
        if hero in ORIGINAL:
            tree, paint = original(game, *ORIGINAL[hero])
        else:
            tree = next(o for o in UnityPy.load(str(UI / (OURS[hero] + '_model.bundle'))).objects if o.type.name == 'Mesh').read_typetree()
            paint = Image.open(next(iter(UI.glob(OURS[hero] + '_color.*'))))
        parts = skeleton(game, ORIGINAL.get(hero, ORIGINAL[1001])[0], SKELETON[hero])
        name = a.clip or POSE[hero]
        clip = game.bundle(base.BUNDLES + CLIPS[name][0])[CLIPS[name][1]].read_typetree()
        data = convert(hero, tree, paint, parts, clip, name == OWN[SKELETON[hero]], TURN[name])
        out = a.out / ('hero3d_%d.js' % hero)
        out.write_text('// Generated by tools/assets/make_hero_3d.py; do not edit.\nHero3D.add(%d,%s);\n' % (hero, json.dumps(data, separators=(',', ':'))), encoding='utf-8', newline='\n')
        print('%s: %d vertices, %d bones, %d KB, floor %s, top %s, reach %s' % (out.name, data['vertices'], data['bones'], out.stat().st_size // 1024, data['floor'], data['top'], data['reach']))


if __name__ == '__main__':
    main()
