"""Pre-render the in-run Pacts bonus ("+145%") in the coin counter's own number style.

The coin counter digits are not text: NumberRenderer draws the sprites InGameNumbers_0..9
(clienttextures62.ht): white body, ~5 px black outline, 1 px heavier at the bottom, 84 px tall.
Those sprites only cover 0-9, so "+" and "%" come from the supercell_num bitmap font (atlas
Common_N, plain white glyphs) scaled to the digits' body height and given the same outline and
bottom shadow. One PNG per reachable bonus (sums of the 5 Pacts) goes to offline/assets/ui as
pacts_pct_<N>.png; the bridge shows the one that matches the run (pacts_home.h).

It also writes the badge background ui/pacts_hud_bg.png: the game's tips_bg3 sprite (the coin
counter's background) 9-sliced to BG_WIDTH x 53 units at 2x, so the widest bonus ("+145%")
fits inside it with the same margin the coin digits have (user request after v2.4.11: the "+"
stuck out of the 163-unit coin-sized background).

Sources (extracted from the 1.9.1 APK): docs/development/source-art/in-game-numbers/ and
docs/development/source-art/tips_bg3_source.png.
Usage: python tools/assets/make_pacts_hud_numbers.py
"""
import itertools, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/bundles/python-libs'))
from PIL import Image, ImageFilter, ImageChops  # noqa: E402

SRC = ROOT / 'docs/development/source-art/in-game-numbers'
OUT = ROOT / 'offline/assets/ui'
# Bonus per Pact, read from the PactDef table in offline/native/pacts.h so the images never drift.
_PACTS_H = (ROOT / 'offline/native/pacts.h').read_text(encoding='utf-8')
PACT_BONUS = [int(v) for v in __import__('re').findall(r'\{"[a-z_]+",\s*(\d+),\s*\d+\}', _PACTS_H)]
assert len(PACT_BONUS) == 5, PACT_BONUS
HEIGHT = 85                                 # tallest digit sprite (6 is 85, others 84)
BODY_TOP, BODY_H = 5, 73                    # white body of the digit sprites
FONT_LINE_TOP, FONT_DIGIT_H = 10, 42        # supercell_num: digits start 10 px down, 42 px tall
OUTLINE = 6                                 # px; matches the sprites after blur rounding
OVERLAP = 7                                 # outlines touch, like the coin counter digits
# supercell_num glyph rects (BMFont, origin top-left): x, y, w, h, offsetY
GLYPHS = {'+': (98, 10, 28, 28, 18), '%': (0, 86, 60, 42, 10)}


def outlined(mask, scale_box):
    """White glyph (alpha mask) -> RGBA with black rounded outline and 1 px bottom shadow."""
    w, h = mask.size
    pad = OUTLINE + 2
    big = Image.new('L', (w + 2 * pad, h + 2 * pad))
    big.paste(mask, (pad, pad))
    grown = big.filter(ImageFilter.GaussianBlur(OUTLINE * 0.6)).point(lambda v: 255 if v > 18 else 0)
    grown = grown.filter(ImageFilter.MaxFilter(3))
    shadow = ImageChops.offset(grown, 0, 1)
    edge = ImageChops.lighter(grown, shadow)
    out = Image.new('RGBA', big.size, (0, 0, 0, 0))
    out.paste((0, 0, 0, 255), (0, 0), edge)
    out.paste((255, 255, 255, 255), (0, 0), big)
    return out, pad


def symbol(ch, font):
    x, y, w, h, off = GLYPHS[ch]
    glyph = font.crop((x, y, x + w, y + h)).split()[3]
    s = BODY_H / FONT_DIGIT_H
    glyph = glyph.resize((round(w * s), round(h * s)), Image.LANCZOS)
    img, pad = outlined(glyph, None)
    canvas = Image.new('RGBA', (img.width, HEIGHT), (0, 0, 0, 0))
    top = BODY_TOP + round((off - FONT_LINE_TOP) * s) - pad
    canvas.alpha_composite(img, (0, max(0, top)))
    return canvas


def render(text, digits, symbols):
    parts = [digits[c] if c.isdigit() else symbols[c] for c in text]
    width = sum(p.width for p in parts) - OVERLAP * (len(parts) - 1)
    out = Image.new('RGBA', (width, HEIGHT), (0, 0, 0, 0))
    x = 0
    for p in parts:  # left to right: each glyph's outline covers the previous one's edge
        out.alpha_composite(p, (x, 0))
        x += p.width - OVERLAP
    return out


BG_WIDTH, BG_HEIGHT = 195, 53                # units; pacts_home.h kFightBgWidth/kFightBgHeight
BG_SCALE = 2                                 # PNG pixels per unit


def background():
    src = Image.open(ROOT / 'docs/development/source-art/tips_bg3_source.png').convert('RGBA')
    w, h = BG_WIDTH * BG_SCALE, BG_HEIGHT * BG_SCALE
    f = h / src.height
    l, r = 18, 19                            # sprite 9-slice border (left, right); no vertical border
    L, R = round(l * f), round(r * f)
    out = Image.new('RGBA', (w, h))
    out.paste(src.crop((0, 0, l, src.height)).resize((L, h), Image.LANCZOS), (0, 0))
    out.paste(src.crop((l, 0, src.width - r, src.height)).resize((w - L - R, h), Image.LANCZOS), (L, 0))
    out.paste(src.crop((src.width - r, 0, src.width, src.height)).resize((R, h), Image.LANCZOS), (w - R, 0))
    out.save(OUT / 'pacts_hud_bg.png', optimize=True)


def main():
    background()
    digits = {}
    for d in range(10):
        img = Image.open(SRC / ('InGameNumbers_%d.png' % d)).convert('RGBA')
        canvas = Image.new('RGBA', (img.width, HEIGHT), (0, 0, 0, 0))
        canvas.alpha_composite(img, (0, 0))
        digits[str(d)] = canvas
    font = Image.open(SRC / 'supercell_num.png').convert('RGBA')
    symbols = {ch: symbol(ch, font) for ch in GLYPHS}
    totals = sorted({sum(c) for n in range(1, 6) for c in itertools.combinations(PACT_BONUS, n)})
    for old in OUT.glob('pacts_pct_*.png'):
        old.unlink()
    for total in totals:
        img = render('+%d%%' % total, digits, symbols)
        img.save(OUT / ('pacts_pct_%d.png' % total), optimize=True)
    print('%d images: %s' % (len(totals), totals))


if __name__ == '__main__':
    main()
