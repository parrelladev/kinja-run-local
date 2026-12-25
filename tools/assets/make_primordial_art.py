"""Art of the Primordial specials, written to offline/assets/ui.

- prim_weapon_<id>.png: the game's own weapon icon (eq_*.webp) as PNG, because
  Unity's ImageConversion.LoadImage does not read WebP.
- prim_fx_<id>.png: white-to-colour particle of each special, drawn here.
- prim_white.png: flat texture of the screen tint.
- prim_ring_1001.png: wind ring of the Iron Cyclone.
- prim_frame.png: background of Primordial weapons, the game's own quality_6 sprite
  (fusion_sources/quality_6.png, atlas Common_N) recoloured to black and gold.
- prim_mythic.png, prim_mythic_badge.png: the original quality_6 and quality_add6 (circle of
  the "+4"), unchanged, for the fusion window.
- prim_tiles.png: strip of 120x120 tiles for the fusion levels: quality_1..6 with their atlas
  padding and the Primordial one; prim_badges.png: circles of the epic, legendary and mythic "+N";
  prim_part.png: the "any weapon" glyph; prim_info.png: the game's own "i" button.
"""
import math, os, random
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter, ImageOps

UI = os.path.join(os.path.dirname(__file__), "..", "..", "offline", "assets", "ui")
ICON = {1001: 1001, 1002: 1003, 1003: 1002, 1004: 1004, 1005: 1005, 1006: 1006, 1007: 1008, 1008: 1009}
S = 512


def canvas(w=S, h=S):
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


def finish(im, colour, size, name):
    """Coloured glow behind the shape, then downscale."""
    alpha = im.split()[3]
    glow = Image.new("RGBA", im.size, colour + (0,))
    glow.putalpha(alpha.filter(ImageFilter.GaussianBlur(22)).point(lambda v: min(255, int(v * 1.3))))
    glow.alpha_composite(im)
    glow.resize(size, Image.LANCZOS).save(os.path.join(UI, name), optimize=True)


def snowflake():
    im, d = canvas()
    c = S / 2
    for k in range(6):
        a = math.radians(60 * k)
        tip = (c + 200 * math.cos(a), c + 200 * math.sin(a))
        d.line([(c, c), tip], fill=(235, 250, 255, 255), width=26)
        for r in (95, 150):
            base = (c + r * math.cos(a), c + r * math.sin(a))
            for s in (-1, 1):
                b = a + s * math.radians(50)
                d.line([base, (base[0] + 62 * math.cos(b), base[1] + 62 * math.sin(b))], fill=(235, 250, 255, 255), width=20)
    finish(im, (60, 170, 255), (128, 128), "prim_fx_1002.png")


def fire_arrow():
    im, d = canvas()
    d.polygon([(256, 500), (196, 380), (316, 380)], fill=(255, 250, 220, 255))
    d.rectangle([244, 170, 268, 390], fill=(255, 240, 190, 255))
    for w, top, col in ((120, 20, (255, 90, 20, 200)), (80, 80, (255, 160, 30, 230)), (42, 150, (255, 230, 120, 255))):
        d.polygon([(256 - w, 330), (256 - w // 2, 200), (256 - w // 3, 240), (256, top), (256 + w // 3, 240), (256 + w // 2, 200), (256 + w, 330), (256, 420)], fill=col)
    finish(im, (255, 80, 0), (128, 128), "prim_fx_1003.png")


def bolt():
    random.seed(4)
    im, d = canvas(256, 1024)
    pts = [(128, 0)]
    for y in range(110, 1000, 110):
        pts.append((128 + random.randint(-75, 75), y))
    pts.append((128, 1023))
    d.line(pts, fill=(255, 235, 130, 255), width=40, joint="curve")
    d.line(pts, fill=(255, 255, 255, 255), width=17, joint="curve")
    for k in (2, 5):
        x, y = pts[k]
        d.line([(x, y), (x + 70, y + 70), (x + 50, y + 130)], fill=(255, 245, 180, 255), width=13)
    finish(im, (255, 200, 40), (128, 512), "prim_fx_1004.png")


def slash():
    im, _ = canvas(1024, 512)
    a = Image.new("L", im.size, 0)
    ImageDraw.Draw(a).ellipse([20, 40, 1004, 900], fill=255)
    ImageDraw.Draw(a).ellipse([-10, 120, 1034, 1010], fill=0)
    im.paste((225, 255, 235, 255), (0, 0), a)
    finish(im, (40, 220, 130), (512, 256), "prim_fx_1005.png")


def bat():
    im, d = canvas()
    ink = (45, 12, 66, 255)
    d.polygon([(256, 250), (190, 170), (110, 130), (10, 170), (60, 215), (70, 290), (120, 262), (160, 330), (200, 296), (256, 390),
               (312, 296), (352, 330), (392, 262), (442, 290), (452, 215), (502, 170), (402, 130), (322, 170)], fill=ink)
    d.ellipse([212, 190, 300, 290], fill=ink)
    d.polygon([(218, 215), (212, 140), (250, 195)], fill=ink)
    d.polygon([(294, 215), (300, 140), (262, 195)], fill=ink)
    for x in (238, 274):
        d.ellipse([x - 9, 226, x + 9, 246], fill=(255, 60, 90, 255))
    finish(im, (190, 70, 255), (128, 128), "prim_fx_1006.png")


def shard():
    im, d = canvas(256, 512)
    d.polygon([(128, 20), (196, 200), (150, 490), (106, 490), (60, 200)], fill=(160, 225, 255, 255))
    d.polygon([(128, 20), (150, 200), (128, 490), (106, 490), (60, 200)], fill=(240, 252, 255, 255))
    finish(im, (70, 160, 255), (64, 128), "prim_fx_1007.png")


def ember():
    im, d = canvas()
    d.polygon([(256, 60), (330, 230), (440, 270), (320, 330), (270, 460), (210, 330), (80, 290), (200, 220)], fill=(255, 130, 60, 255))
    d.polygon([(256, 150), (296, 250), (360, 275), (292, 305), (262, 380), (232, 305), (160, 285), (225, 245)], fill=(255, 235, 190, 255))
    finish(im, (190, 20, 10), (96, 96), "prim_fx_1008.png")


def blade():
    """Boomerang of Iron as a spinning steel blade: cold tint, rotation blur and white edge."""
    im = Image.open(os.path.join(UI, "eq_1001.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = int(math.hypot(*im.size)) + 60
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    a = sq.split()[3].point(lambda v: 255 if v > 200 else 0)
    grey = ImageOps.autocontrast(sq.convert("L"), cutoff=3, mask=a)
    steel = ImageOps.colorize(grey, (24, 74, 122), (240, 253, 255), (104, 190, 235)).convert("RGBA")
    steel.putalpha(a)
    blur = Image.new("RGBA", sq.size, (150, 225, 255, 0))
    layers = [a.rotate(-k * 5, Image.BICUBIC) for k in range(1, 13)]
    trail = Image.new("L", sq.size, 0)
    for k, layer in enumerate(layers):
        trail = ImageChops.lighter(trail, layer.point(lambda v, f=0.55 * (1 - k / 12): int(v * f)))
    blur.putalpha(trail)
    blur.alpha_composite(steel)
    finish(blur.resize((S, S), Image.LANCZOS), (40, 170, 255), (144, 144), "prim_fx_1001.png")


def ring():
    im, d = canvas(1024, 440)
    for start, sweep, inset in ((8, 120, 26), (150, 85, 40), (245, 95, 30), (60, 90, 58), (200, 110, 66)):
        for k in range(sweep * 4):           # tapered stroke: thin and clear at both ends
            t = k / (sweep * 4)
            f = math.sin(math.pi * t) ** 1.3
            a = math.radians(start + sweep * t)
            x, y = 512 + (512 - inset) * math.cos(a), 220 + (220 - inset) * math.sin(a)
            r = 1 + 8 * f
            d.ellipse([x - r, y - r, x + r, y + r], fill=(215, 246, 255, int(235 * f)))
    im = im.filter(ImageFilter.GaussianBlur(2))
    finish(im, (60, 180, 255), (512, 220), "prim_ring_1001.png")


SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fusion_sources")


def ramp(stops, t):
    t = max(0.0, min(1.0, t))
    for (a, ca), (b, cb) in zip(stops, stops[1:]):
        if t <= b:
            k = (t - a) / (b - a)
            return tuple(round(x + (y - x) * k) for x, y in zip(ca, cb))
    return stops[-1][1]


def frame():
    """quality_6 of the game (91x99) in black and gold: same shape, light, volume and shadow.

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
    out.save(os.path.join(UI, "prim_frame.png"), optimize=True)
    red = Image.new("RGBA", (120, 120), (0, 0, 0, 0))
    red.paste(im, (14, 14))
    red.save(os.path.join(UI, "prim_mythic.png"), optimize=True)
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
for draw in (blade, ring, frame, snowflake, fire_arrow, bolt, slash, bat, shard, ember):
    draw()
Image.new("RGBA", (8, 8), (255, 255, 255, 255)).save(os.path.join(UI, "prim_white.png"))
