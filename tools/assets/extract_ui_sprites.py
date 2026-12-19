"""Extract original 1.9.1 icon sprites for the HTML screens (chest reveal, pause menu).

Reads the NGUI UIAtlas definitions (sprite rects and trim padding) from
clientgameobjectsuie.ht and the atlas textures from atlas<name>.ht inside the
original APK named in config/local.json. Each sprite is cropped to its trimmed
rect (the atlas padding is dropped so every icon fills an HTML tile alike) and
saved as WebP (quality 90, lossless alpha) in offline/assets/ui with a flat name, because
offline/build.ps1 packages only the top level of assets/ui:

  eq_<EquipCfg.icon>.webp   all EquipIcon sprites (equipment and weapons)
  it_<ItemCfg.icon>.webp    all ItemIcon sprites (keys, crystals, stones, coins...)
  hal_<HalidomCfg.icon>.webp all Halidom sprites (run skills shown in the pause menu)

Read-only on the APK. Usage: python tools/assets/extract_ui_sprites.py [--dry-run] [--out <dir>]
"""
import io, json, pathlib, sys, zipfile

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / 'tools' / 'bundles' / 'python-libs'))
import UnityPy  # noqa: E402
from PIL import Image  # noqa: E402

APK_SHA256 = '7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e'
ATLAS_DEFS_BUNDLE = 'assets/AssetBundles/Android/clientgameobjectsuie.ht'
# UIAtlas MonoBehaviour name -> (texture bundle, output prefix)
ATLASES = {
    'EquipIcon': ('assets/AssetBundles/Android/atlasequipicon.ht', 'eq_'),
    'ItemIcon': ('assets/AssetBundles/Android/atlasitemicon.ht', 'it_'),
    'Halidom': ('assets/AssetBundles/Android/atlashalidom.ht', 'hal_'),
}
OUT = REPO / 'offline' / 'assets' / 'ui'
for _i, _a in enumerate(sys.argv):
    if _a == '--out' and _i + 1 < len(sys.argv):
        OUT = pathlib.Path(sys.argv[_i + 1])


def safe_name(name):
    return ''.join(c if c.isalnum() or c in '-_' else '_' for c in name)


def main():
    dry = '--dry-run' in sys.argv
    cfg = json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8'))
    apk = REPO / cfg['originalApk']
    import hashlib
    digest = hashlib.sha256(apk.read_bytes()).hexdigest()
    if digest != APK_SHA256:
        raise SystemExit('Original APK hash differs from 1.9.1: ' + digest)
    z = zipfile.ZipFile(apk)
    defs = {}
    env = UnityPy.load(z.read(ATLAS_DEFS_BUNDLE))
    for obj in env.objects:
        if obj.type.name != 'MonoBehaviour':
            continue
        try:
            tree = obj.read_typetree()
        except Exception:
            continue
        name = tree.get('m_Name')
        if name in ATLASES and 'mSprites' in tree and name not in defs:
            defs[name] = tree['mSprites']
    missing = set(ATLASES) - set(defs)
    if missing:
        raise SystemExit('UIAtlas definitions not found: ' + ', '.join(sorted(missing)))
    total = 0
    count = 0
    for atlas, (bundle, prefix) in ATLASES.items():
        tex_env = UnityPy.load(z.read(bundle))
        textures = [o.read() for o in tex_env.objects if o.type.name == 'Texture2D']
        if len(textures) != 1:
            raise SystemExit(atlas + ': expected one Texture2D, found %d' % len(textures))
        sheet = textures[0].image.convert('RGBA')
        for sp in defs[atlas]:
            x, y, w, h = sp['x'], sp['y'], sp['width'], sp['height']
            if w <= 0 or h <= 0 or x + w > sheet.width or y + h > sheet.height:
                print('skip out-of-bounds', atlas, sp['name'])
                continue
            crop = sheet.crop((x, y, x + w, y + h))
            # The atlas already trims transparent margins; keep the trimmed rect so every
            # icon (small equipment, large keys) fills the HTML tile the same way.
            full = crop
            # Icons are shown at ~80 CSS px; cap the long side at 128 px to keep the APK small.
            longest = max(full.size)
            if longest > 128:
                scale = 128.0 / longest
                full = full.resize((max(1, round(full.width * scale)), max(1, round(full.height * scale))),
                                   Image.LANCZOS)
            buf = io.BytesIO()
            full.save(buf, 'WEBP', quality=90, alpha_quality=100, method=6)
            data = buf.getvalue()
            total += len(data)
            count += 1
            if not dry:
                (OUT / (prefix + safe_name(sp['name']) + '.webp')).write_bytes(data)
        print(atlas, len(defs[atlas]), 'sprites')
    print('%d files, %.1f KB%s' % (count, total / 1024.0, ' (dry run)' if dry else ''))


if __name__ == '__main__':
    main()
