"""Sheet of effects of the Primordial specials.

Writes offline/assets/ui/prim_fx.png (one texture, so every particle shares a material), prim_rune.png and
offline/native/primordial_atlas.h (cell of each drawing). White drawings are tinted in the game.
All of it is drawn here, except the blade, which is the game's own icon (eq_1001.webp) in steel.
"""
import math, os, random
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageOps

HERE = os.path.dirname(os.path.abspath(__file__))
UI = os.path.join(HERE, "..", "..", "offline", "assets", "ui")
HEADER = os.path.join(HERE, "..", "..", "offline", "native", "primordial_atlas.h")
SHEET, PAD, K = 1024, 4, 4   # K: supersampling of the vector drawings
WHITE = (255, 255, 255)
cells = {}


def canvas(w, h):
    im = Image.new("RGBA", (w * K, h * K), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


def scaled(points):
    return [(x * K, y * K) for x, y in points]


def tinted(alpha, colour):
    im = Image.new("RGBA", alpha.size, colour + (0,))
    im.putalpha(alpha)
    return im


def add(name, im, glow=None, blur=5, strength=1.4):
    """Stores a drawing; with glow, a coloured halo goes behind it."""
    if glow:
        halo = im.getchannel("A").filter(ImageFilter.GaussianBlur(blur * K)).point(lambda v: min(255, int(v * strength)))
        back = tinted(halo, glow)
        back.alpha_composite(im)
        im = back
    if im.width % K == 0 and im.height % K == 0 and name not in raw:
        im = im.resize((im.width // K, im.height // K), Image.LANCZOS)
    cells[name] = im


raw = set()


def field(name, w, h, f, colour=WHITE):
    """Soft white drawing from a function of (x, y) in -1..1."""
    y, x = np.mgrid[0:h, 0:w]
    a = np.clip(f((x + .5) / w * 2 - 1, (y + .5) / h * 2 - 1), 0, 1)
    raw.add(name)
    add(name, tinted(Image.fromarray((a * 255).astype("uint8"), "L"), colour))


def noise(w, h, seed, octaves=((6, .55), (12, .3), (24, .15))):
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w))
    for n, weight in octaves:
        grid = Image.fromarray((rng.random((n, n)) * 255).astype("uint8"), "L").resize((w, h), Image.BICUBIC)
        out += np.asarray(grid) / 255 * weight
    return out


# ---- Shared, white ----
def shared():
    r = lambda x, y: np.hypot(x, y)
    field("Glow", 128, 128, lambda x, y: np.clip(1 - r(x, y), 0, 1) ** 2.2)
    field("Ring", 224, 224, lambda x, y: np.exp(-((r(x, y) - .82) / .045) ** 2) + .45 * np.clip((r(x, y) - .35) / .47, 0, 1) ** 3 * (r(x, y) < .82))
    field("Streak", 256, 24, lambda x, y: np.clip(1 - np.abs(x), 0, 1) ** .8 * np.exp(-(y / (.12 + .4 * np.clip(1 - np.abs(x), 0, 1))) ** 2))
    field("Spark", 64, 64, lambda x, y: np.clip(.13 / (np.abs(x * y) * 9 + .05) * np.clip(1 - r(x, y), 0, 1) ** 1.3 - .12, 0, 1))
    n = noise(128, 128, 5)
    field("Smoke", 128, 128, lambda x, y: np.clip((1 - r(x, y)) * 1.7, 0, 1) * np.clip(n * 1.9 - .45, 0, 1))
    cut, d = canvas(192, 64)                                   # sword cut, thick in the middle
    d.polygon(scaled([(2, 40), (50, 20), (104, 12), (190, 26), (112, 26), (54, 34)]), fill=WHITE + (255,))
    add("Cut", cut, WHITE, 4, 1.0)


# ---- Iron Cyclone ----
def blade():
    im = Image.open(os.path.join(UI, "eq_1001.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = int(math.hypot(*im.size)) + 60
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    a = sq.getchannel("A").point(lambda v: 255 if v > 200 else 0)
    grey = ImageOps.autocontrast(sq.convert("L"), cutoff=3, mask=a)
    steel = ImageOps.colorize(grey, (30, 52, 84), (250, 253, 255), (142, 178, 205)).convert("RGBA")
    steel.putalpha(a)
    trail = Image.new("L", sq.size, 0)
    for k in range(1, 13):
        trail = ImageChops.lighter(trail, a.rotate(-k * 5, Image.BICUBIC).point(lambda v, f=.5 * (1 - k / 12): int(v * f)))
    out = tinted(trail, (190, 232, 255))
    out.alpha_composite(steel)
    add("Blade", out.resize((128 * K, 128 * K), Image.LANCZOS), (70, 170, 240), 4, 1.1)


def wind():
    im, d = canvas(384, 164)
    for start, sweep, inset in ((8, 120, 10), (150, 85, 15), (245, 95, 11), (60, 90, 22), (200, 110, 25), (320, 70, 18)):
        for k in range(sweep * 6):
            t = k / (sweep * 6)
            f = math.sin(math.pi * t) ** 1.3
            a = math.radians(start + sweep * t)
            x, y = (192 + (186 - inset) * math.cos(a)) * K, (82 + (78 - inset * .6) * math.sin(a)) * K
            q = (.4 + 3.2 * f) * K
            d.ellipse([x - q, y - q, x + q, y + q], fill=(232, 248, 255, int(240 * f)))
    add("Wind", im, (90, 190, 255), 3, 1.0)


# ---- Ice Age and Endless Blizzard ----
def ice():
    im, d = canvas(160, 208)
    # crystal block: silhouette, facets and edges, see-through in the middle
    outline = [(80, 4), (118, 30), (134, 22), (150, 70), (156, 150), (138, 200), (22, 200), (4, 152), (10, 84), (28, 36), (44, 44)]
    d.polygon(scaled(outline), fill=(120, 200, 255, 120))
    for shape, colour in (([(80, 4), (118, 30), (104, 120), (62, 96), (44, 44)], (225, 246, 255, 120)),
                          ([(10, 84), (28, 36), (44, 44), (62, 96), (40, 170), (4, 152)], (170, 224, 255, 135)),
                          ([(134, 22), (150, 70), (156, 150), (118, 168), (104, 120), (118, 30)], (96, 176, 246, 150)),
                          ([(40, 170), (62, 96), (104, 120), (118, 168), (138, 200), (22, 200)], (140, 208, 255, 105))):
        d.polygon(scaled(shape), fill=colour)
    for line in ([(80, 4), (44, 44), (62, 96), (104, 120), (118, 30)], [(62, 96), (40, 170), (22, 200)], [(104, 120), (118, 168), (138, 200)], [(40, 170), (4, 152)], [(118, 168), (156, 150)]):
        d.line(scaled(line), fill=(255, 255, 255, 210), width=2 * K, joint="curve")
    d.line(scaled(outline + outline[:2]), fill=(236, 250, 255, 255), width=4 * K, joint="curve")
    d.polygon(scaled([(24, 72), (34, 50), (40, 58), (28, 104)]), fill=(255, 255, 255, 235))
    d.polygon(scaled([(24, 112), (28, 110), (24, 138), (20, 134)]), fill=(255, 255, 255, 200))
    add("Ice", im, (80, 175, 255), 3, .9)
    for name, shape, light in (("ShardA", [(20, 2), (36, 26), (26, 62), (6, 40)], [(20, 2), (20, 34), (6, 40)]),
                               ("ShardB", [(8, 6), (38, 14), (30, 50), (14, 60)], [(8, 6), (38, 14), (18, 30)])):
        im, d = canvas(44, 64)
        d.polygon(scaled(shape), fill=(140, 208, 255, 235))
        d.polygon(scaled(light), fill=(245, 252, 255, 255))
        d.line(scaled(shape + shape[:1]), fill=(255, 255, 255, 255), width=2 * K)
        add(name, im, (80, 175, 255), 2, 1.0)


def flake():
    im, d = canvas(72, 72)
    for k in range(6):
        a = math.radians(60 * k)
        p = lambda q, b=a: (36 + q * math.cos(b), 36 + q * math.sin(b))
        d.line(scaled([(36, 36), p(30)]), fill=(245, 252, 255, 255), width=3 * K)
        for q in (14, 22):
            for s in (-1, 1):
                x, y = p(q)
                b = a + s * math.radians(55)
                d.line(scaled([(x, y), (x + 9 * math.cos(b), y + 9 * math.sin(b))]), fill=(245, 252, 255, 255), width=int(2.4 * K))
    add("Flake", im, (90, 180, 255), 2, .9)


def frost():
    """Ice crystals growing from a corner of the screen (top left); mirrored for the other three."""
    random.seed(11)
    im, d = canvas(224, 224)
    crystals = []
    for k in range(17):
        along = (k // 2) * 23 + random.uniform(-6, 6)
        root = (along, -6) if k % 2 else (-6, along)
        lean = math.radians(45 + (28 if k % 2 else -28) * min(1, along / 150) + random.uniform(-9, 9))
        crystals.append((root, lean, (128 - along * .5) * random.uniform(.72, 1.1), random.uniform(9, 15)))
    for (x, y), a, n, w in sorted(crystals, key=lambda c: -c[2]):
        ux, uy = math.cos(a), math.sin(a)
        p = lambda t, side: (x + ux * n * t - uy * w * side, y + uy * n * t + ux * w * side)
        d.polygon(scaled([p(0, -1), p(.72, -1), p(1, 0), p(.72, .15), p(0, .15)]), fill=(226, 246, 255, 215))
        d.polygon(scaled([p(0, .15), p(.72, .15), p(1, 0), p(.72, 1), p(0, 1)]), fill=(128, 200, 240, 205))
        d.line(scaled([p(0, .15), p(.72, .15), p(1, 0)]), fill=WHITE + (255,), width=int(1.4 * K))
        d.line(scaled([p(0, -1), p(.72, -1), p(1, 0), p(.72, 1), p(0, 1)]), fill=(70, 150, 205, 230), width=int(1.2 * K), joint="curve")
    y, x = np.mgrid[0:224 * K, 0:224 * K] / (224 * K)
    mist = np.clip(1 - np.hypot(x, y) * 1.05, 0, 1) ** 1.5 * .75
    back = tinted(Image.fromarray((mist * 255).astype("uint8"), "L"), (200, 234, 255))
    fade = Image.fromarray((np.clip(1.25 - np.hypot(x, y) * 1.2, 0, 1) * 255).astype("uint8"), "L")
    im.putalpha(ImageChops.multiply(im.getchannel("A"), fade))
    back.alpha_composite(im)
    add("Frost", back)


def ground_rune():
    """Circle of the Endless Blizzard. It lies on the ground of the scene, under the hero, so it
    is a texture of its own (prim_rune.png) and not a cell of the sheet."""
    colour, glow, teeth = (226, 247, 255), (70, 170, 255), 12
    im, d = canvas(208, 208)
    c = 104
    for q, w in ((98, 4), (84, 1.6), (54, 2)):
        d.ellipse([(c - q) * K, (c - q) * K, (c + q) * K, (c + q) * K], outline=colour + (255,), width=int(w * K))
    p = lambda q, a: (c + q * math.cos(a), c + q * math.sin(a))
    for turn in (0, math.pi / teeth):
        pts = [p(84, turn + 2 * math.pi * k * (teeth // 2 - 1) / teeth) for k in range(teeth + 1)]
        d.line(scaled(pts), fill=colour + (190,), width=int(1.8 * K), joint="curve")
    for k in range(teeth * 2):
        a = math.pi * k / teeth
        d.polygon(scaled([p(86, a - .06), p(96, a), p(86, a + .06)]), fill=colour + (255,))
    halo = tinted(im.getchannel("A").filter(ImageFilter.GaussianBlur(4 * K)).point(lambda v: min(255, int(v * 1.2))), glow)
    halo.alpha_composite(im)
    halo.resize((512, 512), Image.LANCZOS).save(os.path.join(UI, "prim_rune.png"), optimize=True)


def ice_arrow():
    im, d = canvas(44, 176)
    d.polygon(scaled([(22, 4), (36, 46), (26, 52), (18, 52), (8, 46)]), fill=(150, 214, 255, 255))
    d.polygon(scaled([(22, 4), (22, 52), (8, 46)]), fill=(248, 253, 255, 255))
    for k in range(60):
        t = k / 60
        q = 5.5 * (1 - t) + .5
        y = 52 + 118 * t
        d.rectangle([(22 - q) * K, y * K, (22 + q) * K, (y + 2.2) * K], fill=(205, 238, 255, int(235 * (1 - t) ** 1.2)))
    add("IceArrow", im, (70, 165, 255), 3, 1.1)
    im, d = canvas(144, 128)   # spikes bursting from a point at the bottom
    for x, top, w in ((72, 4, 13), (40, 30, 11), (106, 26, 11), (14, 66, 9), (132, 62, 9)):
        base = 72 + (x - 72) * .35
        d.polygon(scaled([(x, top), (base + w, 122), (base - w, 122)]), fill=(136, 206, 255, 245))
        d.polygon(scaled([(x, top), (base, 122), (base - w, 122)]), fill=(246, 252, 255, 255))
    add("Spikes", im, (80, 175, 255), 3, 1.1)


# ---- Rain of Fire ----
FIRE = ((0, (120, 16, 4)), (.3, (226, 52, 8)), (.55, (255, 136, 20)), (.78, (255, 214, 84)), (1, (255, 252, 222)))


def heat(name, w, h, f):
    """Drawing coloured by temperature: f gives 0..1, below .12 is empty."""
    y, x = np.mgrid[0:h, 0:w]
    t = np.clip(f((x + .5) / w * 2 - 1, (y + .5) / h * 2 - 1), 0, 1)
    stops = np.array([s for s, _ in FIRE])
    rgb = [np.interp(t, stops, [c[i] for _, c in FIRE]) for i in range(3)]
    raw.add(name)
    add(name, Image.fromarray(np.dstack(rgb + [np.clip((t - .1) / .22, 0, 1) * 255]).astype("uint8"), "RGBA"))


def fire():
    n = noise(192, 192, 8)
    ang = lambda x, y: np.arctan2(y, x)
    heat("Burst", 192, 192, lambda x, y: 1.35 - np.hypot(x, y) * (1.55 + .28 * np.sin(ang(x, y) * 9 + 1) + .2 * np.sin(ang(x, y) * 5)) + (n - .5) * .9)
    n2 = noise(56, 80, 3, ((4, .6), (8, .4)))
    heat("Flame", 56, 80, lambda x, y: 1.25 - np.hypot(x * (1.3 + .9 * (.6 - y)), (y - .3) * (.95 + .5 * (y > .3))) * 1.25 + (n2 - .5) * .35)
    n3 = noise(64, 208, 9, ((5, .5), (11, .5)))
    heat("Comet", 64, 208, lambda x, y: np.where(y > .72, 1.35 - np.hypot(x * 1.5, (y - .72) * 4.4), 1.32 - np.abs(x) * (1.5 + 2.2 * (.72 - y)) - (.72 - y) * .62) + (n3 - .5) * .5 * (.9 - y))


# ---- Thor's Judgment ----
def bolts():
    for name, seed in (("BoltA", 21), ("BoltB", 34), ("BoltC", 47)):
        random.seed(seed)
        im, d = canvas(96, 384)

        def path(x, y, end, spread, step):
            pts = [(x, y)]
            while y < end:
                y = min(end, y + random.uniform(step * .6, step * 1.4))
                x = min(68, max(28, x + random.uniform(-spread, spread)))
                pts.append((x, y))
            return pts
        main = path(48, 0, 370, 22, 30)
        main.append((48, 383))
        side = []
        for k in range(2, len(main) - 2, 3):
            x, y = main[k]
            s = 1 if x < 48 else -1
            side.append([(x, y), (x + s * 14, y + 16), (x + s * 12, y + 30), (x + s * 26, y + 48)])
        for pts, w in [(main, 9)] + [(p, 4) for p in side]:
            d.line(scaled(pts), fill=(120, 190, 255, 255), width=w * K, joint="curve")
        for pts, w in [(main, 4)] + [(p, 1.8) for p in side]:
            d.line(scaled(pts), fill=(250, 253, 255, 255), width=int(w * K), joint="curve")
        add(name, im, (70, 130, 255), 5, 1.5)


# ---- Soul Harvest ----
def harvest():
    w, h = 384, 176
    im = Image.new("RGBA", (w * K, h * K), (0, 0, 0, 0))
    for inset, colour in ((0, (28, 196, 110)), (7, (120, 255, 176)), (15, (240, 255, 246))):
        a = Image.new("L", im.size, 0)
        d = ImageDraw.Draw(a)
        d.ellipse([(6 + inset) * K, (6 + inset) * K, (w - 6 - inset) * K, (330 - inset) * K], fill=255)
        d.ellipse([(-10 + inset * .4) * K, (44 - inset * .9) * K, (w + 10 - inset * .4) * K, (400) * K], fill=0)
        im.paste(colour + (255,), (0, 0), a)
    add("Scythe", im, (24, 210, 120), 4, 1.1)
    im, d = canvas(64, 112)            # soul: round head, hollow eyes, tail upwards
    d.polygon(scaled([(12, 78), (20, 44), (16, 22), (28, 4), (30, 24), (42, 40), (52, 78)]), fill=(150, 255, 206, 225))
    d.ellipse([10 * K, 58 * K, 54 * K, 104 * K], fill=(214, 255, 234, 255))
    for x in (24, 41):
        d.ellipse([(x - 5) * K, 74 * K, (x + 5) * K, 88 * K], fill=(10, 74, 54, 255))
    d.ellipse([29 * K, 91 * K, 36 * K, 99 * K], fill=(10, 74, 54, 255))
    add("Soul", im, (30, 220, 140), 4, 1.2)


# ---- Eternal Night ----
def night():
    ink, edge = (38, 12, 60, 255), (150, 76, 214, 255)
    for name, wing in (("BatUp", [(20, 8), (32, 20), (46, 22), (58, 40)]), ("BatDown", [(8, 78), (26, 62), (40, 58), (56, 48)])):
        im, d = canvas(144, 96)
        for flip in (1, -1):
            m = lambda pts: scaled([(72 + flip * (x - 72), y) for x, y in pts])
            if name == "BatUp":
                shape = [(66, 44), (52, 26), (36, 14), (14, 2), (20, 24), (12, 40), (30, 40), (34, 56), (48, 54), (62, 66)]
            else:
                shape = [(66, 40), (48, 32), (30, 38), (8, 62), (4, 90), (20, 76), (30, 86), (40, 70), (52, 76), (64, 62)]
            d.polygon(m(shape), fill=ink)
            d.line(m(shape[:4]), fill=edge, width=3 * K, joint="curve")
            d.polygon(m([(68, 34), (60, 18), (76, 28)]), fill=ink)
        d.ellipse([58 * K, 28 * K, 86 * K, 74 * K], fill=ink)
        for x in (66, 78):
            d.polygon(scaled([(x - 5, 38), (x + 5, 38 + (2 if x < 72 else -2)), (x, 46)]), fill=(255, 70, 96, 255))
        add(name, im, (168, 70, 255), 3, 1.1)
    y, x = np.mgrid[0:192, 0:192]
    x, y = (x + .5) / 96 - 1, (y + .5) / 96 - 1
    r = np.hypot(x, y)
    n = noise(192, 192, 14, ((5, .6), (11, .4)))
    disc = np.clip((.78 - r) * 40, 0, 1)
    halo = np.clip(1 - (r - .74) / .26, 0, 1) ** 2 * .55
    light = np.clip(.72 + .35 * (n - .5) * 2 - .25 * (x * .6 + y * .5), 0, 1)
    rgb = np.dstack([140 + 115 * light, 20 + 120 * light ** 2, 58 + 110 * light ** 1.5])
    a = np.maximum(disc, halo)
    raw.add("Moon")
    add("Moon", Image.fromarray(np.dstack([np.where(disc[..., None] > .5, rgb, (214, 52, 110)), a * 255]).astype("uint8"), "RGBA"))
    im, d = canvas(104, 104)           # three claw marks
    for dx in (-26, 0, 26):
        d.polygon(scaled([(66 + dx * .9, 8), (62 + dx, 46), (36 + dx * .9, 98), (50 + dx, 48)]), fill=(255, 226, 236, 255))
    add("Claw", im, (236, 24, 74), 4, 1.6)


# ---- Ashes ----
def ash():
    random.seed(3)
    for name in ("AshA", "AshB"):
        im, d = canvas(36, 36)
        pts = [(18 + random.uniform(8, 16) * math.cos(a), 18 + random.uniform(8, 16) * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 8)[:-1]]
        d.polygon(scaled(pts), fill=(46, 38, 42, 255))
        d.line(scaled(pts[:4]), fill=(255, 122, 40, 255), width=int(2.2 * K), joint="curve")
        add(name, im, (150, 34, 14), 2, .8)


def pack():
    sheet = Image.new("RGBA", (SHEET, SHEET), (255, 255, 255, 0))
    x = y = row = 0
    spots = {}
    for name in sorted(cells, key=lambda n: -cells[n].height):
        im = cells[name]
        if x + im.width + PAD > SHEET:
            x, y, row = 0, y + row, 0
        assert y + im.height + PAD <= SHEET, f"sheet full at {name}"
        sheet.paste(im, (x + PAD // 2, y + PAD // 2))
        spots[name] = (x + PAD // 2, y + PAD // 2, im.width, im.height)
        x += im.width + PAD
        row = max(row, im.height + PAD)
    sheet.save(os.path.join(UI, "prim_fx.png"), optimize=True)
    names = sorted(spots)
    with open(HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Generated by tools/assets/make_primordial_fx.py: cells of ui/prim_fx.png, in pixels from the top left.\n#pragma once\n\nnamespace primordial {\n\n")
        f.write(f"constexpr float kSheetSize = {SHEET};\nenum class Art : int {{ {', '.join(names)}, Count }};\nstruct ArtCell {{ short x, y, w, h; }};\nconstexpr ArtCell kArt[] = {{\n")
        f.writelines(f"    {{{', '.join(map(str, spots[n]))}}},  // {n}\n" for n in names)
        f.write("};\n\n}  // namespace primordial\n")
    print(len(names), "drawings, height used", y + row, os.path.getsize(os.path.join(UI, "prim_fx.png")), "bytes")


for draw in (shared, blade, wind, ice, flake, frost, ice_arrow, fire, bolts, harvest, night, ash):
    draw()
ground_rune()
pack()
