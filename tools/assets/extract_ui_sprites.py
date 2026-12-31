"""Extract original 1.9.1 icon sprites for the HTML screens (chest reveal, pause menu).

Reads the NGUI UIAtlas definitions (sprite rects and trim padding) from
clientgameobjectsuie.ht and the atlas textures from atlas<name>.ht inside the
original APK named in config/local.json. Each sprite is cropped to its trimmed
rect (the atlas padding is dropped so every icon fills an HTML tile alike) and
saved as WebP (quality 90, lossless alpha) in offline/assets/ui with a flat name, because
offline/build.ps1 packages only the top level of assets/ui:

  eq_<EquipCfg.icon>.webp    equipment/weapons that chests can drop
  it_<Item.icon>.webp        items that chests can drop (keys, crystals, stones...)
  hal_<HalidomCfg.icon>.webp run skills shown in the pause menu
  item_frames.webp           item backgrounds of the chest reveal, in one 5x5 sheet (see FRAMES)
(see ALLOW below)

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
    'Common_N': ('assets/AssetBundles/Android/atlascommon_n.ht', 'cmn_'),
}
# Only the sprites the pages can request are extracted: offline/build.ps1 passes every
# assets/ui file as one repack argument and ~300 files exceed the Windows command line.
# Derived from the 1.9.1 tables (analysis/bundles/tables):
#   EquipIcon: EquipCfg.icon of every equipment in the chest pools 1011/1021, the Sanguis
#              rows 5111-5130 and the weapon chest (1001-1008).
#   ItemIcon:  Item.icon of weapon_chest.h chest_item_table (14 items), except 1002.
#   Halidom:   every non-empty HalidomCfg.icon (pause menu skills).
ALLOW = {
    'EquipIcon': {
        '1001', '1002', '1003', '1004', '1005', '1006', '1008', '1009', '2001', '2002', '2003', '2004',
        '2005', '2006', '3001', '3002', '3003', '3004', '3005', '3006', '4001', '4002', '4003', '4004',
        '4005', '4006', '5001', '5002', '5003', '5004', '5005', '5006', '6001', '6002', '6003', '6004',
        '6005', '6006',
    },
    'ItemIcon': {
        # '1002' (purple key) is left out: it_1002.webp is our own art, see make_chest_key.py
        '10002', '1001', '1004', '104', '105', '3002', '40002', '50001', '60001', '60002', '60003',
        '60004', 'hero_exp',
    },
    'Halidom': {
        # card frames and level stars of the skill cards (not normalized, see FRAME_SPRITES)
        'dikuang', 'dikuang_s', 'dikuang_ss', 'dikuang_sss', 'skill_on', 'skill_off',
        'all', 'baoji_3', 'bingzhang', 'coin', 'combo_daoguang', 'combo_shanghai', 'ewailianji',
        'fantan', 'feibiao', 'fenlie', 'fu_huoqiu', 'fu_huoqiu_s', 'fu_jiguang', 'fu_jiguang_s',
        'fu_kuwu', 'fu_kuwu_s', 'fu_leiji', 'fu_leiji_s', 'fu_up', 'fuhuo', 'gongjili_3', 'gongsu_3',
        'gugong', 'huanfufazhang', 'hudun', 'huifuxueliang_2', 'item', 'jinbizengjia', 'juediqiusheng',
        'leimingqiang', 'liandao', 'lianji_jinengfanbei', 'lianji_sanshe', 'lianji_sanshe_2',
        'lianji_sanshe_3', 'lianji_yunshi', 'lianji_yunshi_2', 'lianji_yunshi_3', 'lianxusheji',
        'lindong', 'quanshuxingzengqiang', 'shuangxiangsheji', 'taidao', 'time', 'xiexiangjian',
        'xixue', 'xuenu_baoji', 'xuenu_baoshang', 'xuenu_gongji', 'xuenu_gongsu',
        'yingwuzhe_dianqiu_1', 'yingwuzhe_dianqiu_2', 'yingwuzhe_dianqiu_3', 'yingwuzhe_guang',
        'yingwuzhe_huo', 'yingwuzhe_ji', 'yingwuzhe_paoshe_1', 'yingwuzhe_paoshe_2',
        'yingwuzhe_paoshe_3', 'yingwuzhe_qianghua', 'yingwuzhe_tanqiu_1', 'yingwuzhe_tanqiu_2',
        'yingwuzhe_tanqiu_3', 'yiwuzhe_jiguang',
    },
    'Common_N': {
        'hpp',
    },
}
OUT = REPO / 'offline' / 'assets' / 'ui'

# Halidom sprites are drawn at very different sizes inside the game's tall skill card
# (canvas 210x390) and their atlas rects keep glows of varying size. For the pause
# grid every skill icon is normalized: cropped to its visible outline (alpha above
# NORMALIZE_ALPHA, so faint glow does not count), then fitted into the same box on a
# square transparent canvas. Result: all hal_*.webp are 128x128 with equal margins.
NORMALIZE = {'Halidom'}
# Skill card frames (UIFightPause.UpdateSkillBg picks one per skill) and level stars are
# kept as drawn, with their own size cap: frames are shown ~60x125 CSS px on 3x screens.
FRAME_SPRITES = {'dikuang': 460, 'dikuang_s': 460, 'dikuang_ss': 460, 'dikuang_sss': 460,
                 'skill_on': 64, 'skill_off': 64}
NORMALIZE_ALPHA = 48
NORMALIZE_CANVAS = 128
NORMALIZE_BOX = 112


# Backgrounds that EquipItem and GoodsItem draw behind an item. One file, because every file of
# assets/ui is one argument of the repack. Each cell is 128 px: the whole 120 px canvas of the
# sprite (atlas padding included, so parts line up as in the game) with 4 px of clear margin.
# chest_open.js (frameTile) counts on this order.
FRAMES = (['quality_%d' % n for n in range(1, 7)] + ['S_quality_%d' % n for n in range(1, 7)] + ['item_kuang'] +
          ['quality_part%d' % n for n in range(1, 7)] + ['equip_part%d' % n for n in range(1, 7)])


def frame_sheet(sheet, sprites):
    by_name = {s['name']: s for s in sprites}
    out = Image.new('RGBA', (640, 640), (0, 0, 0, 0))
    for i, name in enumerate(FRAMES):
        s = by_name[name]
        size = (s['paddingLeft'] + s['width'] + s['paddingRight'], s['paddingTop'] + s['height'] + s['paddingBottom'])
        tile = Image.new('RGBA', size, (0, 0, 0, 0))
        tile.paste(sheet.crop((s['x'], s['y'], s['x'] + s['width'], s['y'] + s['height'])), (s['paddingLeft'], s['paddingTop']))
        if size != (120, 120):  # the part glyphs use a 200 px canvas on the same widget
            tile = tile.convert('RGBa').resize((120, 120), Image.LANCZOS).convert('RGBA')
        out.paste(tile, (i % 5 * 128 + 4, i // 5 * 128 + 4))
    buf = io.BytesIO()
    out.save(buf, 'WEBP', lossless=True, method=6)
    return buf.getvalue()


def normalize_icon(img):
    mask = img.getchannel('A').point(lambda a: 255 if a > NORMALIZE_ALPHA else 0)
    box = mask.getbbox()
    if box:
        img = img.crop(box)
    # Tall, thin drawings (the "fu_*" secondary weapons: a projectile over a feather) would
    # look small at the common box height; they may use the full canvas height instead.
    tall = img.height > img.width * 1.6
    scale = min(NORMALIZE_BOX / float(img.width), (NORMALIZE_CANVAS if tall else NORMALIZE_BOX) / float(img.height))
    img = img.resize((max(1, round(img.width * scale)), max(1, round(img.height * scale))), Image.LANCZOS)
    canvas = Image.new('RGBA', (NORMALIZE_CANVAS, NORMALIZE_CANVAS), (0, 0, 0, 0))
    canvas.paste(img, ((NORMALIZE_CANVAS - img.width) // 2, (NORMALIZE_CANVAS - img.height) // 2), img)
    return canvas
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
        if atlas == 'Common_N':
            data = frame_sheet(sheet, defs[atlas])
            total += len(data)
            count += 1
            if not dry:
                (OUT / 'item_frames.webp').write_bytes(data)
        for sp in defs[atlas]:
            if sp['name'] not in ALLOW[atlas]:
                continue
            x, y, w, h = sp['x'], sp['y'], sp['width'], sp['height']
            if w <= 0 or h <= 0 or x + w > sheet.width or y + h > sheet.height:
                print('skip out-of-bounds', atlas, sp['name'])
                continue
            crop = sheet.crop((x, y, x + w, y + h))
            # The atlas already trims transparent margins; keep the trimmed rect so every
            # icon (small equipment, large keys) fills the HTML tile the same way.
            full = crop
            cap = 128
            if atlas == 'Halidom' and sp['name'] in FRAME_SPRITES:
                cap = FRAME_SPRITES[sp['name']]
            elif atlas in NORMALIZE:
                full = normalize_icon(full)
            # Icons are shown at ~80 CSS px; cap the long side at 128 px to keep the APK small.
            longest = max(full.size)
            if longest > cap:
                scale = float(cap) / longest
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
