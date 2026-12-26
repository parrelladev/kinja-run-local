"""Draw the 2D art of the fourth hero (Robin): his card, his shard and his eight star icons.

- robin_card.png: 256x256 card of the hero bar, rendered from his own 3D model (make_robin_model.py) with a
  cartoon outline, inside the slanted frame of the original cards (hero_2 of the 1.9.1 APK).
- robin_icons.png: 512x384 sheet used as an NGUI atlas at run time. Star icons are drawn here; the shard and the
  last star use `linke_c`, his illustrated icon that the game kept in the HeroIcon atlas.
- offline/native/robin_icons.h: where each icon is in the sheet.

Read-only on the APK. Usage: python tools/assets/make_robin_art.py [--sheet <preview.png>]
"""
import json, math, pathlib, sys, zipfile

import make_robin_model as model
import numpy as np
import UnityPy
from PIL import Image, ImageChops, ImageDraw, ImageFilter

REPO = model.REPO
UI = REPO / 'offline' / 'assets' / 'ui'
SS = 8  # icons are drawn 8 times larger
N = 128


def texture(apk, bundle, name):
    for o in UnityPy.load(apk.read(model.BUNDLES + bundle)).objects:
        if o.type.name == 'Texture2D' and o.peek_name() == name:
            return o.read().image.convert('RGBA')
    raise SystemExit('missing texture ' + name)


# ---- 3D card ------------------------------------------------------------------------------------

def render(apk, size, yaw, pitch, zoom, centre, source=None):
    """Cartoon render of the posed model: RGBA image of `size` pixels, supersampled by the caller.
    source: (mesh tree, vertex views, bind matrices, bone hashes, colour file), Robin's by default."""
    if source is None:
        env, obj, tree, views, binds, hashes = model.retarget(apk)
        paint = UI / 'robin_color.png'
    else:
        tree, views, binds, hashes, paint = source
    world = model.host_paths(apk)
    names = {model.crc(p): p for p in world}
    skin = np.array([world[names[h]] @ b for h, b in zip(hashes, binds)])
    pos = np.c_[views[0].astype(float), np.ones(len(views[0]))]
    nor = views[1].astype(float)
    p, n = np.zeros((len(pos), 3)), np.zeros((len(pos), 3))
    for k in range(views[13].shape[1]):
        m, w = skin[views[13][:, k]], views[12][:, k:k + 1]
        p += np.einsum('nij,nj->ni', m, pos)[:, :3] * w
        n += np.einsum('nij,nj->ni', m[:, :3, :3], nor) * w
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
    c, s, a, b = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    R = np.array([[1, 0, 0], [0, a, -b], [0, b, a]]) @ np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    p, n = (p - centre) @ R.T, n @ R.T
    faces = np.frombuffer(bytes(tree['m_IndexBuffer']), '<u2').reshape(-1, 3)
    uv = views[4].astype(float)
    colour = np.asarray(Image.open(paint).convert('RGB')).astype(float)
    X, Y, Z = size / 2 + p[:, 0] * zoom * size, size / 2 - p[:, 1] * zoom * size, p[:, 2]
    rgb, depth, normal = np.zeros((size, size, 3)), np.full((size, size), -1e9), np.zeros((size, size, 3))
    light = np.array([-0.45, 0.6, 0.66])
    for i, j, k in faces:
        x0, x1 = int(max(0, min(X[i], X[j], X[k]))), int(min(size - 1, max(X[i], X[j], X[k]) + 1))
        y0, y1 = int(max(0, min(Y[i], Y[j], Y[k]))), int(min(size - 1, max(Y[i], Y[j], Y[k]) + 1))
        area = (X[j] - X[i]) * (Y[k] - Y[i]) - (X[k] - X[i]) * (Y[j] - Y[i])
        if x1 < x0 or y1 < y0 or abs(area) < 1e-9:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        u1 = ((gx - X[i]) * (Y[k] - Y[i]) - (X[k] - X[i]) * (gy - Y[i])) / area
        u2 = ((X[j] - X[i]) * (gy - Y[i]) - (gx - X[i]) * (Y[j] - Y[i])) / area
        u0 = 1 - u1 - u2
        z = u0 * Z[i] + u1 * Z[j] + u2 * Z[k]
        ok = (u0 >= 0) & (u1 >= 0) & (u2 >= 0) & (z > depth[y0:y1 + 1, x0:x1 + 1])
        if not ok.any():
            continue
        u = (u0 * uv[i, 0] + u1 * uv[j, 0] + u2 * uv[k, 0]) % 1 * (colour.shape[1] - 1)
        v = (1 - (u0 * uv[i, 1] + u1 * uv[j, 1] + u2 * uv[k, 1])) % 1 * (colour.shape[0] - 1)
        nn = u0[..., None] * n[i] + u1[..., None] * n[j] + u2[..., None] * n[k]
        lit = np.clip((nn @ light + 0.12) * 9, 0, 1)[..., None]   # two tones with a short edge
        px = colour[v.astype(int), u.astype(int)]
        shade = px * (0.62 + 0.46 * lit) * np.array([1, 1, 1]) + (1 - lit) * np.array([10, 4, 26])
        rgb[y0:y1 + 1, x0:x1 + 1][ok] = shade[ok]
        depth[y0:y1 + 1, x0:x1 + 1][ok] = z[ok]
        normal[y0:y1 + 1, x0:x1 + 1][ok] = nn[ok]
    solid = depth > -1e8
    # Lines where the depth jumps, thick outside and thin inside.
    d = np.where(solid, depth, -1.0)
    jump = np.zeros_like(solid)
    for axis in (0, 1):
        jump |= np.abs(d - np.roll(d, 1, axis)) > 0.022
    inner = Image.fromarray((jump * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(size // 340 * 2 + 1))
    mask = Image.fromarray((solid * 255).astype(np.uint8))
    outer = mask.filter(ImageFilter.MaxFilter(size // 110 * 2 + 1))
    image = Image.new('RGBA', (size, size), (24, 14, 30, 0))
    image.putalpha(outer)
    body = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).convert('RGBA')
    image.paste(body, (0, 0), mask)
    image.paste(Image.new('RGBA', (size, size), (36, 20, 30, 255)), (0, 0), ImageChops.multiply(inner, mask))
    return image


def card(apk, hero=None):
    frame = texture(apk, 'clienttextures99.ht', 'hero_2')
    big = 1024
    if hero is None:
        hero = render(apk, big, math.radians(-30), math.radians(-9), 3.0, np.array([0.022, 0.352, 0.03]))
    shape = frame.getchannel('A').resize((big, big), Image.LANCZOS)
    back = Image.new('RGBA', (big, big))
    draw = ImageDraw.Draw(back)
    top, bottom = (255, 74, 255), (178, 40, 255)     # the SR magenta of heroes 4002 and 4003
    for y in range(big):
        t = y / big
        draw.line([(0, y), (big, y)], fill=tuple(int(a + (b - a) * (1 - t)) for a, b in zip(top, bottom)) + (255,))
    back.alpha_composite(hero)
    # Bands of the level and of the name, as in the original cards.
    level = Image.new('RGBA', (big, big))
    ImageDraw.Draw(level).rectangle([0, 176 * 4, big, 217 * 4], fill=(20, 8, 30, 178))
    ImageDraw.Draw(level).rectangle([0, 217 * 4, big, big], fill=(247, 78, 255, 255))
    back.alpha_composite(level)
    # Lit left edge and dark right edge of the slanted plate.
    edge = Image.new('RGBA', (big, big))
    left = ImageChops.subtract(shape, ImageChops.offset(shape, 12, 0))
    right = ImageChops.subtract(shape, ImageChops.offset(shape, -20, 0))
    edge.paste((255, 190, 255, 150), (0, 0), left)
    edge.paste((48, 28, 140, 255), (0, 0), right)
    back.alpha_composite(edge)
    back.putalpha(shape)
    return back.resize((256, 256), Image.LANCZOS)


# ---- Icons --------------------------------------------------------------------------------------

GOLD, CREAM, DARK, LINE = (255, 196, 40), (255, 244, 190), (20, 58, 26), (14, 40, 22)
WOOD, LEAF, RED, STEEL = (150, 84, 34), (120, 200, 40), (226, 40, 36), (214, 230, 240)


class Icon:
    """Square canvas in units of 0..100, drawn large."""

    def __init__(self, centre=(50, 50), dark=(12, 74, 34), light=(150, 214, 44), rays=12, turn=0.1):
        self.k = N * SS / 100
        size = N * SS
        yy, xx = np.mgrid[0:size, 0:size] / self.k
        dx, dy = xx - centre[0], yy - centre[1]
        r = np.clip(np.hypot(dx, dy) / 78, 0, 1)[..., None]
        ray = (np.floor((np.arctan2(dy, dx) / (2 * math.pi) + turn) * rays * 2) % 2)[..., None]
        base = np.array(light) * (1 - r) ** 1.3 + np.array(dark) * (1 - (1 - r) ** 1.3)
        base = base * (1 - 0.24 * ray * np.clip(r * 2.4, 0, 1))
        self.im = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8)).convert('RGBA')

    def _pts(self, pts):
        return [(x * self.k, y * self.k) for x, y in pts]

    def layer(self, paint, line=2.6, glow=0, colour=LINE):
        """Paint on a layer, then add it with an outline around the whole shape."""
        top = Image.new('RGBA', self.im.size)
        paint(ImageDraw.Draw(top), self._pts, self.k)
        alpha = top.getchannel('A')
        if glow:
            soft = alpha.filter(ImageFilter.MaxFilter(int(glow * self.k / 2) * 2 + 1)).filter(ImageFilter.GaussianBlur(glow * self.k * 0.6))
            self.im.paste((255, 250, 170, 255), (0, 0), soft)
        # A round outline: blur then threshold, much faster than one huge MaxFilter.
        wide = alpha.filter(ImageFilter.GaussianBlur(line * self.k * 0.62)).point(lambda v: 255 if v > 26 else 0)
        self.im.paste(colour + (255,), (0, 0), ImageChops.lighter(wide, alpha))
        self.im.alpha_composite(top)
        return self

    def done(self):
        return self.im.resize((N, N), Image.LANCZOS)


def turned(points, angle, at, scale=1.0):
    c, s = math.cos(angle), math.sin(angle)
    return [(at[0] + (x * c - y * s) * scale, at[1] + (x * s + y * c) * scale) for x, y in points]


def arrow(draw, P, tail, angle, length, scale=1.0, head=CREAM, shaft=GOLD, feather=RED):
    """Arrow from its tail; `angle` 0 points right."""
    def put(points, fill):
        draw.polygon(P(turned(points, angle, tail, scale)), fill=fill)
    l = length / scale
    put([(4, -1.9), (l - 10, -1.9), (l - 10, 1.9), (4, 1.9)], shaft)
    put([(l - 13, -7.5), (l, 0), (l - 13, 7.5), (l - 9.5, 0)], head)
    put([(l - 13, 7.5), (l, 0), (l - 9.5, 0)], tuple(int(v * 0.8) for v in head))
    put([(0, -6), (13, -6), (18, -1.6), (5, -1.6)], feather)
    put([(0, 6), (13, 6), (18, 1.6), (5, 1.6)], tuple(int(v * 0.7) for v in feather))


def icon_volley():
    i = Icon(centre=(18, 84))
    def paint(d, P, k):
        for a, l in ((-1.17, 72), (-0.4, 72), (-0.785, 92)):
            arrow(d, P, (17 + 6 * math.cos(a), 83 + 6 * math.sin(a)), a, l, 1.25)
    return i.layer(paint, glow=3).done()


def icon_attack():
    i = Icon()
    def bow(d, P, k):
        arc = [(26 + 46 * math.cos(t) * 0.72, 50 + 43 * math.sin(t)) for t in np.linspace(-1.42, 1.42, 40)]
        inner = [(26 + 46 * math.cos(t) * 0.72 - 9 * math.cos(t) ** 0.7 - 1.5, 50 + 40 * math.sin(t)) for t in np.linspace(1.36, -1.36, 40)]
        d.polygon(P(arc + inner), fill=GOLD)
        d.polygon(P([(50, 40), (61, 40), (61, 60), (50, 60)]), fill=RED)
        d.line(P([(31, 8), (17, 50), (31, 92)]), fill=CREAM, width=int(2 * k))
    def shot(d, P, k):
        arrow(d, P, (12, 50), 0, 82, 1.3)
    return i.layer(bow, glow=2).layer(shot).done()


def quiver(i, arrows):
    def heads(d, P, k):
        for x, a, l in arrows:
            arrow(d, P, (x + l * math.cos(a), 52 + l * math.sin(a)), a + math.pi, l, 1.2)
    def body(d, P, k):
        d.polygon(P([(24, 46), (72, 34), (76, 82), (68, 92), (46, 96), (38, 90)]), fill=WOOD)
        d.polygon(P([(24, 46), (72, 34), (73, 45), (26, 57)]), fill=GOLD)
        d.polygon(P([(35, 80), (75, 70), (76, 80), (37, 90)]), fill=GOLD)
        d.polygon(P([(49, 58), (58, 56), (61, 70), (54, 76), (48, 71)]), fill=LEAF)
    return i.layer(heads, glow=2).layer(body).done()


def icon_quiver():
    return quiver(Icon(centre=(50, 40)), [(38, -1.95, 44), (50, -1.72, 48), (62, -1.42, 42)])


def icon_quiver2():
    return quiver(Icon(centre=(50, 40), dark=(96, 60, 4), light=(255, 226, 70)),
                  [(32, -2.2, 44), (41, -1.98, 47), (50, -1.76, 50), (59, -1.5, 47), (66, -1.22, 42)])


def icon_eye():
    i = Icon(rays=16)
    def paint(d, P, k):
        up = [(6 + 88 * t, 52 - 33 * math.sin(math.pi * t) ** 0.85) for t in np.linspace(0, 1, 40)]
        down = [(6 + 88 * t, 52 + 27 * math.sin(math.pi * t) ** 0.95) for t in np.linspace(1, 0, 40)]
        d.polygon(P(up + down), fill=CREAM)
        for r, c in ((22, (28, 92, 34)), (18.5, LEAF), (11.5, GOLD), (6, (24, 20, 12))):
            d.ellipse(P([(50 - r, 50 - r), (50 + r, 50 + r)]), fill=c)
        for a in range(4):
            q = a * math.pi / 2
            d.line(P([(50 + 9 * math.cos(q), 50 + 9 * math.sin(q)), (50 + 21 * math.cos(q), 50 + 21 * math.sin(q))]), fill=(24, 20, 12), width=int(2 * k))
        d.ellipse(P([(53, 38), (60, 45)]), fill=(255, 255, 255))
    def brow(d, P, k):
        d.polygon(P([(4, 34), (30, 12), (62, 7), (96, 22), (64, 18), (34, 24)]), fill=GOLD)
    return i.layer(paint, glow=2).layer(brow).done()


def icon_steel():
    i = Icon(centre=(64, 36))
    def paint(d, P, k):
        a, at = -math.pi / 4, (22, 78)
        def put(points, fill):
            d.polygon(P(turned(points, a, at)), fill=fill)
        put([(-20, -5), (36, -5), (36, 5), (-20, 5)], GOLD)
        put([(20, -27), (84, 0), (31, 0)], (244, 250, 255))
        put([(20, 27), (84, 0), (31, 0)], (120, 150, 176))
        put([(30, -9), (66, 0), (36, 0)], STEEL)
        put([(26, -9), (34, -9), (34, 9), (26, 9)], RED)
    return i.layer(paint, glow=4).done()


def icon_target():
    i = Icon(rays=14)
    def board(d, P, k):
        for r, c in ((38, RED), (30, CREAM), (21.5, RED), (13, CREAM), (6, RED)):
            d.ellipse(P([(47 - r, 53 - r), (47 + r, 53 + r)]), fill=c)
    def shot(d, P, k):
        a = math.pi * 0.75
        def put(points, fill):
            d.polygon(P(turned(points, a, (47, 53))), fill=fill)
        put([(0, -2.4), (-46, -2.4), (-46, 2.4), (0, 2.4)], GOLD)
        put([(-36, -2), (-44, -10), (-62, -10), (-52, -2)], LEAF)
        put([(-36, 2), (-44, 10), (-62, 10), (-52, 2)], (70, 140, 30))
    return i.layer(board, glow=3).layer(shot).done()


def icon_master(face):
    i = Icon(centre=(50, 46), rays=14, dark=(96, 60, 4), light=(255, 232, 90))
    big = face.resize((int(112 * i.k), int(112 * i.k)), Image.LANCZOS)
    layer = Image.new('RGBA', i.im.size)
    layer.paste(big, (int(-7 * i.k), int(-3 * i.k)), big)
    i.im.alpha_composite(layer)
    return i.done()


def shard(apk, face, rim=(214, 255, 120, 255), dark=(52, 150, 40, 255), light=(120, 206, 52, 255)):
    """Same crystal as the other hero shards: their outline and rim, with his face on green."""
    items = texture(apk, 'atlasitemicon.ht', 'ItemIcon')
    old = items.crop((1963, 659, 1963 + 81, 659 + 100))
    alpha = np.asarray(old.getchannel('A')).astype(float)
    grey = np.asarray(old.convert('L')).astype(float)
    # Crystal without its black drop shadow.
    solid = Image.fromarray(((alpha > 200) & (grey > 34)).astype(np.uint8) * 255).filter(ImageFilter.MedianFilter(5))
    big = 8
    plate = solid.resize((81 * big, 100 * big), Image.BICUBIC).filter(ImageFilter.GaussianBlur(6)).point(lambda v: 255 if v > 127 else 0)
    core = plate.filter(ImageFilter.GaussianBlur(11)).point(lambda v: 255 if v > 214 else 0)
    out = Image.new('RGBA', plate.size)
    out.paste((8, 8, 16, 255), (22, 26), plate)
    out.paste((8, 8, 16, 255), (0, 0), plate.filter(ImageFilter.MaxFilter(13)))
    out.paste(rim, (0, 0), plate)
    inside = Image.new('RGBA', plate.size, dark)
    shine = ImageDraw.Draw(inside)
    shine.polygon([(0, 0), (81 * big, 0), (30 * big, 100 * big), (0, 100 * big)], fill=light)
    portrait = face.resize((74 * big, 74 * big), Image.LANCZOS)
    inside.alpha_composite(portrait, (3 * big, 17 * big))
    out.paste(inside, (0, 0), core)
    return out.resize((81, 100), Image.LANCZOS)


def main():
    apk = zipfile.ZipFile(REPO / json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    face = texture(apk, 'atlasheroicon.ht', 'HeroIcon').crop((810, 646, 927, 763))
    card(apk).save(UI / 'robin_card.png', optimize=True)
    icons = [('hero41', shard(apk, face))]
    makers = [icon_volley, icon_attack, icon_quiver, icon_eye, icon_steel, icon_target, icon_quiver2, lambda: icon_master(face)]
    icons += [('hero_talent_4004010%d' % (n + 1), m()) for n, m in enumerate(makers)]
    sheet = Image.new('RGBA', (512, 512))
    lines = ['#pragma once', '// Generated by tools/assets/make_robin_art.py; do not edit.', '#include "extra_hero_types.h"', '', 'namespace kinja {', '',
             'constexpr int kRobinSheetSize = 512;', '', 'constexpr HeroIcon kRobinIcons[] = {']
    for n, (name, im) in enumerate(icons):
        x, y = 4 + (n % 3) * 136, 4 + (n // 3) * 136
        # Repeat the border outwards so that filtering never mixes in the empty sheet.
        if im.size == (N, N):
            sheet.paste(im.resize((N + 4, N + 4)), (x - 2, y - 2))
        sheet.paste(im, (x, y))
        lines.append('    {"%s", %d, %d, %d, %d},' % (name, x, y, *im.size))
    lines += ['};', '', '}  // namespace kinja', '']
    sheet.save(UI / 'robin_icons.png', optimize=True)
    (REPO / 'offline' / 'native' / 'robin_icons.h').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    if '--sheet' in sys.argv:
        view = Image.new('RGB', (900, 560), (62, 92, 160))
        c = Image.open(UI / 'robin_card.png')
        view.paste(c, (10, 10), c)
        for n, name in enumerate(('hero_1', 'hero_2')):
            o = texture(apk, ('clienttextures73.ht', 'clienttextures99.ht')[n], name)
            view.paste(o, (270 + n * 260, 10), o)
        for n, (_, im) in enumerate(icons):
            view.paste(im, (10 + (n % 6) * 140, 280 + (n // 6) * 140), im)
        view.save(sys.argv[sys.argv.index('--sheet') + 1])
    print('card, shard and', len(makers), 'star icons written')


if __name__ == '__main__':
    main()
