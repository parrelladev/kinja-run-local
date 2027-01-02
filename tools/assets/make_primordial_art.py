"""Art of the Primordial tier, written to offline/assets/ui. The effects of the specials are in
make_primordial_fx.py.

- prim_weapon_<id>.png: the game's own weapon icon (eq_*.webp) as PNG, because
  Unity's ImageConversion.LoadImage does not read WebP.
- prim_white.png: flat texture of the screen tint.
- prim_ring.png: white ring around the button of the special; the game colours and fills it.
- prim_frame.png: background of Primordial weapons, from the user's crystal art
  (fusion_sources/prim_piece_art.png), 240x240 with the atlas padding of quality_6.
- prim_mythic.png, prim_mythic_badge.png: the original red quality_6 and quality_add6 (circle of
  the "+4"), unchanged, for the fusion window.
- prim_tiles.png: strip of 120x120 tiles for the fusion levels: quality_1..6 with their atlas
  padding and the Primordial one; prim_badges.png: circles of the epic, legendary and mythic "+N";
  prim_part.png: the "any weapon" glyph; prim_info.png: the game's own "i" button.
- prim_plaque.png: the Celestial crystal behind the level name of the details window (own drawing).
"""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

UI = os.path.join(os.path.dirname(__file__), "..", "..", "offline", "assets", "ui")
ICON = {1001: 1001, 1002: 1003, 1003: 1002, 1004: 1004, 1005: 1005, 1006: 1006, 1007: 1008, 1008: 1009}


SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fusion_sources")


def piece_art():
    """The user's art on the 120x120 grid of quality_6 (padding 14, 14, 15, 7) at twice the size,
    so it covers the same pixels as the original background."""
    im = Image.open(os.path.join(SOURCES, "prim_piece_art.png")).convert("RGBA")
    im = im.crop(im.getchannel("A").point(lambda a: 255 if a > 24 else 0).getbbox())
    # premultiplied: the grey left under transparent pixels must not reach the edge
    small = im.convert("RGBa").resize((182, 198), Image.LANCZOS).convert("RGBA")
    out = Image.new("RGBA", (240, 240), (0, 0, 0, 0))
    out.paste(small, (28, 28))
    out.save(os.path.join(UI, "prim_frame.png"), optimize=True)
    return out


def frame(crystal):
    """The original Mythic piece, and the strips of the fusion levels."""
    im = Image.open(os.path.join(SOURCES, "quality_6.png")).convert("RGBA")
    red = Image.new("RGBA", (120, 120), (0, 0, 0, 0))
    red.paste(im, (14, 14))
    red.save(os.path.join(UI, "prim_mythic.png"), optimize=True)
    source = lambda n: Image.open(os.path.join(SOURCES, n + ".png")).convert("RGBA")
    source("quality_add6").save(os.path.join(UI, "prim_mythic_badge.png"), optimize=True)
    tiles = Image.new("RGBA", (840, 120), (0, 0, 0, 0))
    for k, (left, top) in enumerate(((14, 14), (13, 14), (14, 14), (14, 14), (14, 8))):
        tiles.paste(source("quality_%d" % (k + 1)), (k * 120 + left, top))
    tiles.paste(red, (600, 0))
    tiles.paste(crystal.convert("RGBa").resize((120, 120), Image.LANCZOS).convert("RGBA"), (720, 0))
    tiles.save(os.path.join(UI, "prim_tiles.png"), optimize=True)
    badges = Image.new("RGBA", (114, 32), (0, 0, 0, 0))
    for k in range(3):
        badges.paste(source("quality_add%d" % (k + 4)), (k * 38, 0))
    badges.save(os.path.join(UI, "prim_badges.png"), optimize=True)
    source("equip_part1").save(os.path.join(UI, "prim_part.png"), optimize=True)
    source("tips_1").save(os.path.join(UI, "prim_info.png"), optimize=True)


def plaque():
    """Crystal behind the level name in the details window: outline and facets of equip_duanwei_1..4
    and equip_cheng (212x61 inside 220x80) in the pearl colours of the crystal piece."""
    k = 8  # supersampling
    W, H = 220*k, 80*k
    P = lambda *v: [(x*k, y*k) for x, y in v]
    out = P((5.5,41),(30,11),(190,11),(214.5,41),(190,71),(30,71))
    im = Image.new('RGB', (W, H), (150,170,235))
    d = ImageDraw.Draw(im)
    a,b,c,e = (56,41),(164,41),(44,24),(176,24)
    for poly, col in ((((5.5,41),(30,11),(56,41)),(203,190,255)),(((190,11),(214.5,41),(164,41)),(158,226,255)),
                      (((30,11),(190,11),(176,22),(41,22)),(255,255,255)),(((30,11),(41,22),(56,41)),(236,226,255)),(((190,11),(176,22),(164,41)),(206,240,255)),
                      (((41,22),(176,22),(164,41),(56,41)),(214,226,255)),
                      (((5.5,41),(56,41),(30,71)),(150,140,232)),(((214.5,41),(164,41),(190,71)),(112,176,246)),
                      (((56,41),(164,41),(178,61),(42,61)),(120,132,214)),(((42,61),(178,61),(190,71),(30,71)),(236,190,238)),
                      (((56,41),(42,61),(30,71)),(166,140,228)),(((164,41),(178,61),(190,71)),(126,200,250))):
        d.polygon(P(*poly), fill=col)
    x = np.linspace(0,1,W)[None,:,None]; y = np.linspace(0,1,H)[:,None,None]
    A = np.asarray(im).astype(float)
    hue = np.stack([0.5+0.5*np.cos(2*np.pi*(x[...,0]*1.1+y[...,0]*.35+t)) for t in (0,.33,.62)],-1)
    A = A*(.90+.17*hue)
    im = Image.fromarray(np.clip(A,0,255).astype('uint8'))
    im = im.filter(ImageFilter.GaussianBlur(k*.35)); d = ImageDraw.Draw(im,'RGBA')
    d.polygon(P((62,13.5),(92,13.5),(70,39),(58,39)), fill=(255,255,255,110)); d.polygon(P((98,13.5),(106,13.5),(82,39),(75,39)), fill=(255,255,255,80))
    d.line(P((14,41),(206,41)), fill=(255,255,255,120), width=int(k*.7))
    m = Image.new('L',(W,H),0); ImageDraw.Draw(m).polygon(out, fill=255)
    o = Image.new('RGBA',(W,H),(0,0,0,0)); o.paste(im,(0,0),m)
    ImageDraw.Draw(o).line(out+out[:2], fill=(58,54,128,255), width=int(k*1.6), joint='curve')
    o = o.convert('RGBa').resize((440, 160), Image.LANCZOS).convert('RGBA')
    o.save(os.path.join(UI, 'prim_plaque.png'), optimize=True)


for weapon, icon in ICON.items():
    im = Image.open(os.path.join(UI, f"eq_{icon}.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = max(im.size)
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    sq = sq.resize((160, 160), Image.LANCZOS)
    sq.save(os.path.join(UI, f"prim_weapon_{weapon}.png"), optimize=True)
frame(piece_art())
plaque()
Image.new("RGBA", (8, 8), (255, 255, 255, 255)).save(os.path.join(UI, "prim_white.png"))
ring = Image.new("L", (1248, 1248), 0)
ImageDraw.Draw(ring).ellipse((24, 24, 1223, 1223), outline=255, width=88)
ring = ring.resize((312, 312), Image.LANCZOS)
Image.merge("RGBA", (Image.new("L", ring.size, 255),) * 3 + (ring,)).save(os.path.join(UI, "prim_ring.png"), optimize=True)
