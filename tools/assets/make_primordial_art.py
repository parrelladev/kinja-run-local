"""Art of the Primordial tier, written to offline/assets/ui. The effects of the specials are in
make_primordial_fx.py.

- prim_weapon_<id>.png: the game's own weapon icon (eq_*.webp) as PNG, because
  Unity's ImageConversion.LoadImage does not read WebP.
- prim_white.png: flat texture of the screen tint.
- prim_frame.png: background of Primordial weapons, from the user's crystal art
  (fusion_sources/prim_piece_art.png), 240x240 with the atlas padding of quality_6.
- prim_mythic.png, prim_mythic_badge.png: the original red quality_6 and quality_add6 (circle of
  the "+4"), unchanged, for the fusion window.
- prim_tiles.png: strip of 120x120 tiles for the fusion levels: quality_1..6 with their atlas
  padding and the Primordial one; prim_badges.png: circles of the epic, legendary and mythic "+N";
  prim_part.png: the "any weapon" glyph; prim_info.png: the game's own "i" button.
"""
import os
from PIL import Image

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


for weapon, icon in ICON.items():
    im = Image.open(os.path.join(UI, f"eq_{icon}.webp")).convert("RGBA")
    im = im.crop(im.getbbox())
    side = max(im.size)
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    sq = sq.resize((160, 160), Image.LANCZOS)
    sq.save(os.path.join(UI, f"prim_weapon_{weapon}.png"), optimize=True)
frame(piece_art())
Image.new("RGBA", (8, 8), (255, 255, 255, 255)).save(os.path.join(UI, "prim_white.png"))
