"""Art of the Primordial tier, written to offline/assets/ui. The effects of the specials are in
make_primordial_fx.py.

- prim_weapon_<id>.png: the game's own weapon icon (eq_*.webp) as PNG, because
  Unity's ImageConversion.LoadImage does not read WebP.
- prim_white.png: flat texture of the screen tint.
- prim_frame.png, prim_mythic.png: background of Primordial weapons and of the Mythic piece in
  the fusion window, both from the user's art (fusion_sources/prim_piece_art.png), 240x240 with
  the atlas padding of quality_6.
- prim_mythic_badge.png: the original quality_add6 (circle of the "+4"), unchanged.
- prim_tiles.png: strip of 120x120 tiles for the fusion levels: quality_1..6 with their atlas
  padding and the Primordial one; prim_badges.png: circles of the epic, legendary and mythic "+N";
  prim_part.png: the "any weapon" glyph; prim_info.png: the game's own "i" button.
"""
import os
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter, ImageOps

UI = os.path.join(os.path.dirname(__file__), "..", "..", "offline", "assets", "ui")
ICON = {1001: 1001, 1002: 1003, 1003: 1002, 1004: 1004, 1005: 1005, 1006: 1006, 1007: 1008, 1008: 1009}


SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fusion_sources")


def ramp(stops, t):
    t = max(0.0, min(1.0, t))
    for (a, ca), (b, cb) in zip(stops, stops[1:]):
        if t <= b:
            k = (t - a) / (b - a)
            return tuple(round(x + (y - x) * k) for x, y in zip(ca, cb))
    return stops[-1][1]


def piece_art():
    """The user's art on the 120x120 grid of quality_6 (padding 14, 14, 15, 7) at twice the size,
    so it covers the same pixels as the original background."""
    im = Image.open(os.path.join(SOURCES, "prim_piece_art.png")).convert("RGBA")
    im = im.crop(im.getchannel("A").point(lambda a: 255 if a > 24 else 0).getbbox())
    # premultiplied: the grey left under transparent pixels must not reach the edge
    small = im.convert("RGBa").resize((182, 198), Image.LANCZOS).convert("RGBA")
    out = Image.new("RGBA", (240, 240), (0, 0, 0, 0))
    out.paste(small, (28, 28))
    for name in ("prim_frame.png", "prim_mythic.png"):
        out.save(os.path.join(UI, name), optimize=True)


def frame():
    """quality_6 of the game (91x99) in black and gold, for the fusion levels strip: same shape,
    light, volume and shadow.

    The result keeps the atlas padding (14, 14, 15, 7), so at the size of the original
    background widget it lands on the same pixels as the red one."""
    im = Image.open(os.path.join(SOURCES, "quality_6.png")).convert("RGBA")
    w, h = im.size
    px = im.load()
    light = lambda x, y: (px[x, y][0] * 3 + px[x, y][1] * 5 + px[x, y][2]) / 9
    # inside: grows from the centre, where the light only falls outwards, until it rises at the rim
    inside, todo = {(w // 2, h // 2)}, [(w // 2, h // 2)]
    while todo:
        x, y = todo.pop()
        for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if n not in inside and 0 <= n[0] < w and 0 <= n[1] < h and px[n][3] > 250 and \
                    light(*n) < light(x, y) + 3:
                inside.add(n)
                todo.append(n)
    low, high = min(light(*q) for q in inside), max(light(*q) for q in inside)
    dark = ((0, (10, 8, 12)), (0.35, (30, 24, 24)), (0.7, (72, 52, 27)), (1, (116, 82, 34)))
    gold = ((0, (20, 13, 8)), (0.3, (96, 58, 16)), (0.5, (214, 146, 34)), (0.62, (250, 194, 62)), (0.8, (255, 232, 140)), (1, (255, 252, 224)))
    core, rim, mask = Image.new("RGB", (w, h)), Image.new("RGB", (w, h)), Image.new("L", (w, h), 0)
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if not a:
                continue
            core.putpixel((x, y), ramp(dark, (light(x, y) - low) / (high - low) if (x, y) in inside else 0))
            # below 40: original outline and shadow
            rim.putpixel((x, y), (r, g, b) if max(r, g, b) < 40 else ramp(gold, light(x, y) / 175))
            if (x, y) in inside:
                mask.putpixel((x, y), 255)
    piece = Image.composite(core, rim, mask.filter(ImageFilter.GaussianBlur(0.7)))
    piece.putalpha(im.getchannel("A"))
    out = Image.new("RGBA", (120, 120), (0, 0, 0, 0))
    out.paste(piece, (14, 14))
    red = Image.new("RGBA", (120, 120), (0, 0, 0, 0))
    red.paste(im, (14, 14))
    source = lambda n: Image.open(os.path.join(SOURCES, n + ".png")).convert("RGBA")
    source("quality_add6").save(os.path.join(UI, "prim_mythic_badge.png"), optimize=True)
    tiles = Image.new("RGBA", (840, 120), (0, 0, 0, 0))
    for k, (left, top) in enumerate(((14, 14), (13, 14), (14, 14), (14, 14), (14, 8))):
        tiles.paste(source("quality_%d" % (k + 1)), (k * 120 + left, top))
    tiles.paste(red, (600, 0))
    tiles.paste(out, (720, 0))
    tiles.save(os.path.join(UI, "prim_tiles.png"), optimize=True)
    badges = Image.new("RGBA", (114, 32), (0, 0, 0, 0))
    for k in range(3):
        badges.paste(source("quality_add%d" % (k + 4)), (k * 38, 0))
    badges.save(os.path.join(UI, "prim_badges.png"), optimize=True)
    source("equip_part1").save(os.path.join(UI, "prim_part.png"), optimize=True)
    source("tips_1").save(os.path.join(UI, "prim_info.png"), optimize=True)
    print("inside", len(inside), "light", round(low), round(high))


for weapon, icon in ICON.items():
    im = Image.open(os.path.join(UI, f"eq_{icon}.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = max(im.size)
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    sq = sq.resize((160, 160), Image.LANCZOS)
    sq.save(os.path.join(UI, f"prim_weapon_{weapon}.png"), optimize=True)
piece_art()
frame()
Image.new("RGBA", (8, 8), (255, 255, 255, 255)).save(os.path.join(UI, "prim_white.png"))
