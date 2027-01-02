"""Portraits of the characters for the profile screen: ten tiles of one sheet, and their rows in the game's tables.

- offline/assets/ui/portrait_icons.png: 512x512 sheet used as an NGUI atlas at run time. The faces are the ones of
  the HeroIcon atlas of the 1.9.1 APK; the one of the Shadow Mage is ours (mage_icons.png).
- offline/native/player_portraits.h: PlayerPortraitCfg 401 to 410, the five names that had no text, and the tiles.

Read-only on the APK. Usage: python tools/assets/make_portraits.py
"""
import json, re, sys, zipfile

import make_robin_model as model
import UnityPy
from PIL import Image, ImageDraw

REPO = model.REPO
UI = REPO / 'offline' / 'assets' / 'ui'
SIZE, STEP = 120, 127

# id, face, text key of the name, colours of the background (top, bottom)
PORTRAITS = [
    (401, 'shizhe', 'c_hero_name_1001', (150, 84, 232), (84, 34, 150)),
    (402, 'hanfengqishi', 'c_hero_name_4002', (92, 138, 240), (34, 58, 150)),
    (403, 'zhanyue', 'c_hero_name_4003', (240, 130, 190), (150, 48, 112)),
    (404, 'linke', 'c_hero_name_4004', (140, 206, 84), (52, 118, 44)),
    (405, 'anying', 'c_hero_name_4005', (116, 96, 214), (46, 32, 110)),
    (406, 'paluoluo', 'portrait_name_406', (240, 172, 84), (168, 88, 30)),
    (407, 'huya', 'portrait_name_407', (96, 196, 206), (28, 104, 128)),
    (408, 'jieke', 'portrait_name_408', (214, 96, 104), (118, 30, 50)),
    (409, 'huangya', 'portrait_name_409', (106, 168, 232), (38, 82, 152)),
    (410, 'cangyingzhizhua', 'portrait_name_410', (120, 190, 150), (38, 104, 84)),
]
# zh-Hans, zh-Hant, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr. Chinese is the internal name of the game.
NAMES = {
    406: ['酒桶', '酒桶', 'Barrel', '술통', '酒樽', 'Fass', 'Barrique', 'Barril', 'Barril', 'Бочка', 'Barile', 'Tong', 'ถังเหล้า', 'Thùng Rượu', 'البرميل', 'Fıçı'],
    407: ['虎牙', '虎牙', 'Tiger Fang', '호랑이 송곳니', '虎の牙', 'Tigerzahn', 'Croc de tigre', 'Colmillo de tigre', 'Presa de Tigre', 'Тигриный Клык', 'Zanna di tigre', 'Taring Harimau', 'เขี้ยวเสือ', 'Nanh Hổ', 'ناب النمر', 'Kaplan Dişi'],
    408: ['杰克', '傑克', 'Jack', '잭', 'ジャック', 'Jack', 'Jack', 'Jack', 'Jack', 'Джек', 'Jack', 'Jack', 'แจ็ค', 'Jack', 'جاك', 'Jack'],
    409: ['黄牙', '黃牙', 'Yellow Fang', '누런 이빨', '黄色い牙', 'Gelbzahn', 'Croc jaune', 'Diente amarillo', 'Dente Amarelo', 'Жёлтый Клык', 'Dente giallo', 'Taring Kuning', 'เขี้ยวเหลือง', 'Nanh Vàng', 'الناب الأصفر', 'Sarı Diş'],
    410: ['苍鹰', '蒼鷹', 'Goshawk', '참매', 'オオタカ', 'Habicht', 'Autour', 'Azor', 'Açor', 'Ястреб', 'Astore', 'Elang', 'เหยี่ยวนกเขา', 'Ó Xám', 'الباز', 'Çakır Kuşu'],
}


def hero_icons(apk):
    """Name -> picture of the HeroIcon atlas."""
    sheet = next(o.read().image.convert('RGBA') for o in UnityPy.load(apk.read(model.BUNDLES + 'atlasheroicon.ht')).objects
                 if o.type.name == 'Texture2D' and o.peek_name() == 'HeroIcon')
    for o in UnityPy.load(apk.read(model.BUNDLES + 'clientgameobjectsuie.ht')).objects:
        if o.type.name != 'MonoBehaviour':
            continue
        try:
            tree = o.read_typetree()
        except Exception:
            continue
        if tree.get('m_Name') == 'HeroIcon' and 'mSprites' in tree:
            return {s['name']: sheet.crop((s['x'], s['y'], s['x'] + s['width'], s['y'] + s['height'])) for s in tree['mSprites']}
    raise SystemExit('HeroIcon atlas not found')


def mage_face():
    text = (REPO / 'offline' / 'native' / 'mage_icons.h').read_text(encoding='utf-8')
    x, y, w, h = map(int, re.search(r'\{"anying", (\d+), (\d+), (\d+), (\d+)\}', text).groups())
    return Image.open(UI / 'mage_icons.png').convert('RGBA').crop((x, y, x + w, y + h))


def tile(face, top, bottom):
    """The face over a coloured square: cut on the left and below, like the faces of the original cards."""
    out = Image.new('RGBA', (SIZE, SIZE))
    draw = ImageDraw.Draw(out)
    for y in range(SIZE):
        k = y / (SIZE - 1)
        draw.line([(0, y), (SIZE, y)], fill=tuple(round(a + (b - a) * k) for a, b in zip(top, bottom)) + (255,))
    face = face.crop(face.getchannel('A').getbbox())
    scale = SIZE * 0.97 / max(face.size)
    face = face.resize((round(face.width * scale), round(face.height * scale)), Image.LANCZOS)
    out.alpha_composite(face, (0, SIZE - face.height))
    return out


def main():
    apk = zipfile.ZipFile(REPO / json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    faces = dict(hero_icons(apk), anying=mage_face())
    sheet, rows, icons = Image.new('RGBA', (512, 512)), [], []
    for n, (key, face, text, top, bottom) in enumerate(PORTRAITS):
        x, y = 4 + n % 4 * STEP, 4 + n // 4 * STEP
        picture = tile(faces[face], top, bottom)
        # Repeat the border outwards so that filtering never mixes in the empty sheet.
        sheet.paste(picture.resize((SIZE + 4, SIZE + 4)), (x - 2, y - 2))
        sheet.paste(picture, (x, y))
        icons.append('    {"perfil_%d", %d, %d, %d, %d},' % (key, x, y, SIZE, SIZE))
        row = dict(IconId=key, CoverId=key, Quality=3, IconType=1, IconExpireType=1, ExpireTime=0, IconName=text, IconDes=text,
                   IconRes='perfil_%d' % key, effect=None)
        rows.append('    {"PlayerPortraitCfg", %d, R"~(%s)~"},' % (key, json.dumps(row, separators=(',', ':'))))
    for n, (key, names) in enumerate(NAMES.items()):
        assert len(names) == 16
        row = {'languages': [str(90200 + n), 'portrait_name_%d' % key, '', ''] + names}
        rows.append('    {"Language", 0, R"~(%s)~"},' % json.dumps(row, ensure_ascii=False, separators=(',', ':')))
    sheet.save(UI / 'portrait_icons.png', optimize=True)
    lines = ['#pragma once', '// Generated by tools/assets/make_portraits.py; do not edit.', '#include "extra_hero_types.h"', '', 'namespace kinja {', '',
             'constexpr HeroRow kPortraitRows[] = {', *rows, '};', '', 'constexpr HeroIcon kPortraitIcons[] = {', *icons, '};', '', '}  // namespace kinja', '']
    (REPO / 'offline' / 'native' / 'player_portraits.h').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    print(len(PORTRAITS), 'portraits written,', (UI / 'portrait_icons.png').stat().st_size, 'bytes')


if __name__ == '__main__':
    main()
