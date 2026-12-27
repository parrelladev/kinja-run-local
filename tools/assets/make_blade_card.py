"""Card of hero 1001 (Vengeance Blade) in the SR colours: the original picture with its blue plate turned magenta.

Only the plate changes: pixels are recoloured by how blue they are, so the white, red and black hero stays as drawn.
Output: offline/assets/ui/blade_card.png. Usage: python tools/assets/make_blade_card.py [--preview out.png]
"""
import json, sys, zipfile

import numpy as np
from PIL import Image

import make_robin_art as art

TOP, BOTTOM = np.array([178, 40, 255.0]), np.array([255, 74, 255.0])  # the plate of heroes 4002 and 4003


def recolour(card):
    a = np.asarray(card.convert('RGBA')).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    # The plate has almost no red in it; the greyish blue of the head has a lot. The dark right edge stays blue, as in the SR cards.
    blue = np.clip(((b - r) / np.maximum(b, 1) - 0.5) / 0.25, 0, 1) * (b > g + 8)
    light = np.clip(b / 255, 0, 1)[..., None]
    down = np.linspace(0, 1, a.shape[0])[:, None, None]
    plate = (TOP * (1 - down) + BOTTOM * down) * light
    a[..., :3] = a[..., :3] * (1 - blue[..., None]) + plate * blue[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')


def main(argv):
    apk = zipfile.ZipFile(art.REPO / json.loads((art.REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    before = art.texture(apk, 'clienttextures73.ht', 'hero_1')
    after = recolour(before)
    after.save(art.UI / 'blade_card.png', optimize=True)
    if '--preview' in argv:
        sheet = Image.new('RGB', (1560, 520), (20, 40, 90))
        for i, c in enumerate((before, after, art.texture(apk, 'clienttextures98.ht', 'hero_3'))):
            c = c.convert('RGBA').resize((512, 512), Image.LANCZOS)
            sheet.paste(c, (i * 520, 4), c)
        sheet.save(argv[argv.index('--preview') + 1])


if __name__ == '__main__':
    main(sys.argv[1:])
