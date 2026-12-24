"""Art of the Primordial specials, written to offline/assets/ui.

- prim_weapon_<id>.png: the game's own weapon icon (eq_*.webp) as PNG, because
  Unity's ImageConversion.LoadImage does not read WebP.
- prim_fx_<id>.png: white-to-colour particle of each special, drawn here.
- prim_white.png: flat texture of the screen tint.
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFilter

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


for weapon, icon in ICON.items():
    im = Image.open(os.path.join(UI, f"eq_{icon}.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = max(im.size)
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    sq = sq.resize((160, 160), Image.LANCZOS)
    sq.save(os.path.join(UI, f"prim_weapon_{weapon}.png"), optimize=True)
    if weapon == 1001:
        sq.save(os.path.join(UI, "prim_fx_1001.png"), optimize=True)
for draw in (snowflake, fire_arrow, bolt, slash, bat, shard, ember):
    draw()
Image.new("RGBA", (8, 8), (255, 255, 255, 255)).save(os.path.join(UI, "prim_white.png"))
