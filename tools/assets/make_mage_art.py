"""2D art of the fifth hero (the Shadow Mage): card, portraits, shard and eight star icons.

Everything is drawn here from his 3D model and simple shapes. A picture placed in
docs/development/source-art/mage/art/ takes the place of ours: card.png, portrait.png and icon_1.png to
icon_8.png (square; white around the figure becomes transparent in card and portrait).

Output: offline/assets/ui/mage_card.png and mage_icons.png, offline/native/mage_icons.h.
Usage: python tools/assets/make_mage_art.py [--sheet <preview.png>]
"""
import json, math, sys, zipfile

import make_mage_model as mage
import make_robin_art as art
import make_robin_model as model
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage

UI, REPO, N = art.UI, art.REPO, art.N
GIVEN = REPO / 'docs/development/source-art/mage/art'
NIGHT, VIOLET, GLOW, INK, BONE, EYE = (30, 12, 52), (150, 60, 230), (232, 130, 255), (12, 6, 22), (236, 224, 255), (70, 245, 150)
SHEET = 640
CARD_ZOOM, CARD_AT = 1130, (-45, -200)  # size and place of card.png in the 1024x1024 card


def given(name, cut):
    path = GIVEN / name
    if not path.exists():
        return None
    im = Image.open(path).convert('RGBA')
    side = min(im.size)
    im = im.crop(((im.width - side) // 2, (im.height - side) // 2, (im.width + side) // 2, (im.height + side) // 2))
    if cut and np.asarray(im)[..., 3].min() > 250:  # white background: only the part that touches the border
        a = np.asarray(im).copy()
        label, _ = ndimage.label(a[..., :3].min(2) > 238)
        edge = set(label[0]) | set(label[-1]) | set(label[:, 0]) | set(label[:, -1])
        a[..., 3] = np.where(np.isin(label, [e for e in edge if e]), 0, 255)
        im = Image.fromarray(a)
        im.putalpha(im.getchannel('A').filter(ImageFilter.GaussianBlur(side / 900)))
    print('using', path.name)
    return im


def figure(apk):
    """The model as the renderer of make_robin_art takes it."""
    m = mage.build(apk)
    atlas, uv = mage.paint(m)
    views = mage.fill(m, *mage.pack(m, uv))
    return m['tree'], views, m['binds'], m['hashes'], UI / 'mage_color.jpg'


def icon(centre=(50, 50), rays=12):
    return art.Icon(centre=centre, dark=(36, 8, 66), light=(196, 70, 250), rays=rays)


def star(c, r, turn=0.0, waist=0.3):
    return [(c[0] + math.sin(turn + k * math.pi / 4) * (r if k % 2 == 0 else r * waist), c[1] - math.cos(turn + k * math.pi / 4) * (r if k % 2 == 0 else r * waist)) for k in range(8)]


def dark_star(d, P, c, r, turn=0.0):
    d.polygon(P(star(c, r, turn)), fill=GLOW)
    d.polygon(P(star(c, r * 0.8, turn, 0.26)), fill=INK)
    d.polygon(P(star(c, r * 0.3, turn, 0.4)), fill=BONE)


def trail(d, P, start, bend, end, width):
    pts = [((1 - t) ** 2 * start[0] + 2 * t * (1 - t) * bend[0] + t * t * end[0], (1 - t) ** 2 * start[1] + 2 * t * (1 - t) * bend[1] + t * t * end[1]) for t in np.linspace(0, 1, 24)]
    left, right = [], []
    for n, (x, y) in enumerate(pts):
        a, b = pts[max(0, n - 1)], pts[min(len(pts) - 1, n + 1)]
        l = math.hypot(b[0] - a[0], b[1] - a[1]) + 1e-6
        w = width * n / (len(pts) - 1)
        left.append((x - (b[1] - a[1]) / l * w, y + (b[0] - a[0]) / l * w))
        right.append((x + (b[1] - a[1]) / l * w, y - (b[0] - a[0]) / l * w))
    d.polygon(P(left + right[::-1]), fill=VIOLET)


def flying(ends):
    def paint(d, P, k):
        for bend, end, r in ends:
            trail(d, P, (8, 94), bend, end, r * 0.42)
        for bend, end, r in ends:
            dark_star(d, P, end, r, 0.35)
    return icon((14, 88)).layer(paint, glow=3, colour=INK).done()


def icon_stars():
    return flying([((8, 40), (40, 20), 17), ((40, 50), (72, 38), 21), ((60, 92), (76, 78), 17)])


def icon_claw():
    def paint(d, P, k):
        for n, x in enumerate((22, 42, 62)):
            d.polygon(P([(x + 12, 8 + n * 3), (x + 20, 12 + n * 3), (x + 8, 60), (x - 10, 94 - n * 4), (x - 4, 56)]), fill=GLOW)
            d.polygon(P([(x + 13, 14 + n * 3), (x + 16, 16 + n * 3), (x + 5, 58), (x - 7, 86 - n * 4), (x, 56)]), fill=INK)
    return icon(rays=14).layer(paint, glow=4, colour=INK).done()


def icon_book():
    def book(d, P, k):
        d.polygon(P([(10, 66), (48, 76), (48, 94), (10, 84)]), fill=(92, 40, 150))
        d.polygon(P([(90, 66), (52, 76), (52, 94), (90, 84)]), fill=(70, 28, 122))
        d.polygon(P([(14, 60), (48, 70), (48, 86), (14, 77)]), fill=BONE)
        d.polygon(P([(86, 60), (52, 70), (52, 86), (86, 77)]), fill=(200, 184, 230))
    def stars(d, P, k):
        for a, l, r in ((-1.15, 44, 10), (-0.6, 50, 11), (0, 52, 13), (0.6, 50, 11), (1.15, 44, 10)):
            dark_star(d, P, (50 + l * math.sin(a) * 0.95, 72 - l * math.cos(a)), r)
    return icon((50, 74), 16).layer(book, colour=INK).layer(stars, glow=2, colour=INK).done()


def icon_eye():
    i = art.Icon(centre=(50, 50), dark=(6, 2, 14), light=(58, 20, 98), rays=10)
    def paint(d, P, k):
        up = [(5 + 90 * t, 52 - 32 * math.sin(math.pi * t) ** 0.9) for t in np.linspace(0, 1, 40)]
        down = [(5 + 90 * t, 52 + 24 * math.sin(math.pi * t)) for t in np.linspace(1, 0, 40)]
        d.polygon(P(up + down), fill=EYE)
        d.polygon(P([(x, 52 + (y - 52) * 0.62) for x, y in up] + [(x, 52 + (y - 52) * 0.62) for x, y in down]), fill=(190, 255, 200))
        d.ellipse(P([(43, 20), (57, 78)]), fill=INK)
        d.ellipse(P([(56, 34), (64, 42)]), fill=(255, 255, 255))
    return i.layer(paint, glow=5, colour=INK).done()


def icon_burst():
    def shards(d, P, k):
        for n in range(10):
            a = n * math.pi / 5 + 0.2
            r = 46 if n % 2 else 38
            q = lambda t, l: (50 + l * math.cos(a + t), 50 + l * math.sin(a + t))
            d.polygon(P([q(0, r), q(0.2, r - 14), q(0, r - 20), q(-0.16, r - 12)]), fill=GLOW)
    return icon(rays=18).layer(shards, colour=INK).layer(lambda d, P, k: dark_star(d, P, (50, 50), 34), glow=4, colour=INK).done()


def icon_skull():
    def smoke(d, P, k):
        for x, y, r in ((24, 70, 17), (76, 70, 17), (50, 82, 18), (18, 48, 11), (82, 48, 11)):
            d.ellipse(P([(x - r, y - r), (x + r, y + r)]), fill=(96, 36, 160))
    def skull(d, P, k):
        d.polygon(P([(20, 46), (22, 12), (40, 26), (60, 26), (78, 12), (80, 46), (72, 66), (62, 70), (60, 82), (40, 82), (38, 70), (28, 66)]), fill=BONE)
        for s in (-1, 1):
            d.polygon(P([(50 + s * 8, 52), (50 + s * 24, 40), (50 + s * 23, 56), (50 + s * 12, 60)]), fill=INK)
            d.ellipse(P([(50 + s * 17 - 3.5, 48), (50 + s * 17 + 3.5, 55)]), fill=GLOW)
        d.polygon(P([(50, 60), (45, 67), (55, 67)]), fill=INK)
        for x in (45, 50, 55):
            d.line(P([(x, 72), (x, 82)]), fill=INK, width=int(1.6 * k))
    return icon((50, 40)).layer(smoke, colour=INK).layer(skull, glow=2, colour=INK).done()


def icon_ring():
    def paint(d, P, k):
        d.ellipse(P([(26, 26), (74, 74)]), fill=VIOLET)
        d.ellipse(P([(31, 31), (69, 69)]), fill=INK)
        for n in range(7):
            a = n * 2 * math.pi / 7
            dark_star(d, P, (50 + 36 * math.sin(a), 50 - 36 * math.cos(a)), 11.5, a)
    return icon(rays=14).layer(paint, glow=3, colour=INK).done()


def icon_lord():
    i = art.Icon(centre=(50, 70), dark=(8, 2, 18), light=(120, 30, 190), rays=12)
    def hat(d, P, k):
        d.polygon(P([(26, 58), (38, 26), (58, 8), (88, 22), (66, 26), (74, 58)]), fill=(112, 48, 184))
        d.polygon(P([(50, 20), (58, 8), (88, 22), (66, 26), (74, 58), (60, 58)]), fill=(78, 28, 138))
        d.polygon(P([(27, 48), (72, 48), (75, 58), (25, 58)]), fill=(206, 150, 60))
        d.polygon(P([(2, 66), (26, 55), (74, 55), (98, 66), (50, 74)]), fill=(132, 60, 208))
    def eyes(d, P, k):
        for s in (-1, 1):
            d.polygon(P([(50 + s * 7, 86), (50 + s * 31, 76), (50 + s * 27, 90), (50 + s * 14, 93)]), fill=EYE)
            d.polygon(P([(50 + s * 19, 80), (50 + s * 22, 86), (50 + s * 19, 92), (50 + s * 16, 86)]), fill=INK)
    return i.layer(hat, glow=2, colour=INK).layer(eyes, glow=4, colour=INK).done()


def round_face(face):
    size = 117
    out = Image.new('RGBA', (size * 4, size * 4))
    big = face.resize(out.size, Image.LANCZOS)
    mask = Image.new('L', out.size)
    ImageDraw.Draw(mask).ellipse([4, 4, size * 4 - 5, size * 4 - 5], fill=255)
    out.paste((92, 40, 150, 255), (0, 0), mask)
    out.paste(big, (0, 0), Image.composite(big.getchannel('A'), Image.new('L', out.size), mask))
    return out.resize((size, size), Image.LANCZOS)


def main():
    apk = zipfile.ZipFile(REPO / json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    source = figure(apk)
    hero = given('card.png', True)
    if hero is None:
        hero = art.render(apk, 1024, math.radians(-30), math.radians(-7), 2.45, np.array([0.02, 0.375, 0.0]), source)
    else:
        # Framed like the original cards: big face, chin well above the level band, hat and ears running off the top.
        big = hero.resize((CARD_ZOOM, CARD_ZOOM), Image.LANCZOS)
        hero = Image.new('RGBA', (1024, 1024))
        hero.paste(big, CARD_AT)
    art.card(apk, hero.resize((1024, 1024), Image.LANCZOS)).save(UI / 'mage_card.png', optimize=True)
    face = given('portrait.png', True)
    if face is None:
        face = art.render(apk, 936, math.radians(-28), math.radians(-4), 2.75, np.array([0.0, 0.44, -0.01]), source)
    face = face.resize((468, 468), Image.LANCZOS)
    square = face.resize((117, 117), Image.LANCZOS)
    makers = [icon_stars, icon_claw, icon_book, icon_eye, icon_burst, icon_skull, icon_ring, icon_lord]
    icons = [('hero51', art.shard(apk, face, (232, 170, 255, 255), (62, 20, 110, 255), (140, 60, 214, 255))), ('anying', square), ('anying_c', round_face(face))]
    for n, make in enumerate(makers, 1):
        mine = given('icon_%d.png' % n, False)
        icons.append(('hero_talent_4005010%d' % n, mine.convert('RGBA').resize((N, N), Image.LANCZOS) if mine else make()))
    sheet = Image.new('RGBA', (SHEET, SHEET))
    lines = ['#pragma once', '// Generated by tools/assets/make_mage_art.py; do not edit.', '#include "extra_hero_types.h"', '', 'namespace kinja {', '',
             'constexpr int kMageSheetSize = %d;' % SHEET, '', 'constexpr HeroIcon kMageIcons[] = {']
    for n, (name, im) in enumerate(icons):
        x, y = 4 + (n % 4) * 136, 4 + (n // 4) * 136
        if im.size == (N, N):
            sheet.paste(im.resize((N + 4, N + 4)), (x - 2, y - 2))
        sheet.paste(im, (x, y))
        lines.append('    {"%s", %d, %d, %d, %d},' % (name, x, y, *im.size))
    lines += ['};', '', '}  // namespace kinja', '']
    sheet.save(UI / 'mage_icons.png', optimize=True)
    (REPO / 'offline' / 'native' / 'mage_icons.h').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    if '--sheet' in sys.argv:
        view = Image.new('RGB', (1000, 580), (62, 92, 160))
        for n, name in enumerate(('mage_card.png', 'robin_card.png')):
            c = Image.open(UI / name)
            view.paste(c, (10 + n * 260, 10), c)
        for n, (_, im) in enumerate(icons):
            view.paste(im, (10 + (n % 7) * 140, 285 + (n // 7) * 140), im)
        view.save(sys.argv[sys.argv.index('--sheet') + 1])
    print('card, portraits, shard and', len(makers), 'star icons written')


if __name__ == '__main__':
    main()
