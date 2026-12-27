"""Card pictures of the first-hero page (offline/assets/ui/first_hero.html): hero_card_<id>.webp.

They are the ones of the hero row, with hero 1001 on the SR plate. Usage: python tools/assets/make_first_hero_art.py
"""
import json, zipfile

import make_robin_art as art
from PIL import Image

ORIGINAL = {4002: ('clienttextures99.ht', 'hero_2'), 4003: ('clienttextures98.ht', 'hero_3')}
OURS = {1001: 'blade_card.png', 4004: 'robin_card.png', 4005: 'mage_card.png'}

if __name__ == '__main__':
    apk = zipfile.ZipFile(art.REPO / json.loads((art.REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    cards = {i: art.texture(apk, *where) for i, where in ORIGINAL.items()}
    cards.update({i: Image.open(art.UI / name) for i, name in OURS.items()})
    for i, card in cards.items():
        # Without the bands of the level and of the name, which this page does not use.
        card.convert('RGBA').crop((0, 0, 256, 176)).save(art.UI / ('hero_card_%d.webp' % i), quality=88, method=6)
