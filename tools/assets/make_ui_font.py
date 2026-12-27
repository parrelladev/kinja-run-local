"""Give the accented letters of the page font (offline/assets/ui/kinja_ui.woff2) the same heavy shape as the others.

In the font of the game only A-Z, a-z and the digits have the display shape; the accented letters, i without a dot and
the "fl" ligature are plain and smaller. Here each accented letter becomes the heavy letter plus the accent of the
font, for the languages of the game in Latin letters, Vietnamese included. Running it again changes nothing.
Usage: python tools/assets/make_ui_font.py [--source <woff2>] [--out <woff2>]
"""
import argparse, pathlib, sys, unicodedata

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(1, str(REPO / 'tools' / 'bundles' / 'python-libs'))  # brotli
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

FONT = REPO / 'offline' / 'assets' / 'ui' / 'kinja_ui.woff2'
# Where each accent is taken from: letter of the font, and which of its contours (above or below this height).
MARKS = {'\u0301': ('ó', 580), '\u0300': ('ò', 580), '\u0302': ('ô', 580), '\u0303': ('õ', 580), '\u0308': ('ö', 580), '\u0304': ('ō', 580),
         '\u0306': ('ŏ', 580), '\u030b': ('ő', 580), '\u030c': ('ě', 580), '\u0307': ('ċ', 580), '\u030a': ('ů', 580),
         '\u0327': ('¸', None), '\u0326': ('ș', -1), '\u0323': ('.', None), '\u0309': ('?', 150), '\u031b': (',', None)}
BELOW = '\u0327\u0326\u0323'
SIZE = {'\u0309': 0.42, '\u0323': 0.9, '\u0327': 1.1, '\u0326': 1.1, '\u031b': 1.0}
VIETNAMESE = 'aăâeêioôơuưyAĂÂEÊIOÔƠUƯY'
DONE = 'Accents by make_ui_font.py'  # written in the font: a second run would redraw the new accents
KEEP = 'ďťľĽģĵ'  # drawn in another way: an apostrophe, or a letter without its dot


def contours(glyphs, name):
    pen = DecomposingRecordingPen(glyphs)
    glyphs[name].draw(pen)
    out = []
    for step in pen.value:
        if step[0] == 'moveTo':
            out.append([])
        out[-1].append(step)
    return out


def box(steps):
    pen = BoundsPen(None)
    for name, points in steps:
        getattr(pen, name)(*points)
    return pen.bounds


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--source', type=pathlib.Path, default=FONT)
    p.add_argument('--out', type=pathlib.Path, default=FONT)
    a = p.parse_args()
    font = TTFont(a.source, recalcTimestamp=False)
    order, glyf, glyphs, cmap = font.getGlyphOrder(), font['glyf'], font.getGlyphSet(), font.getBestCmap()
    if str(font['name'].getDebugName(10)) == DONE:
        print('this font already has the heavy accents')
        return
    marks = {}
    for mark, (letter, height) in MARKS.items():
        all_ = contours(glyphs, cmap[ord(letter)])
        marks[mark] = [c for c in all_ if height is None or (box(c)[1] > height if height > 0 else box(c)[3] < 0)]
        if not marks[mark]:
            raise SystemExit('no accent found in ' + ascii(letter))

    def add(char, parts):
        """parts: (contours, scale x, scale y, move x, move y); the first is the letter."""
        base = letters[parts[0]]
        pen = TTGlyphPen(None)
        for shapes, sx, sy, dx, dy in [(base, 1, 1, 0, 0)] + parts[1:]:
            to = TransformPen(pen, (sx, 0, 0, sy, dx, dy))
            for c in shapes:
                for name, points in c:
                    getattr(to, name)(*points)
        name = cmap.get(ord(char)) or 'uni%04X' % ord(char)
        glyph = pen.glyph()
        new[char] = (name, glyph, font['hmtx'][cmap[ord({'ı': 'i'}.get(parts[0], parts[0]))]][0])

    letters = {c: contours(glyphs, cmap[ord(c)]) for c in map(chr, list(range(65, 91)) + list(range(97, 123)))}
    letters['ı'] = [c for c in letters['i'] if box(c)[1] < 100]
    new = {}
    add('ı', ['ı'])
    chars = [chr(c) for c in cmap if len(unicodedata.normalize('NFD', chr(c))) > 1]
    for b in VIETNAMESE:
        chars += [unicodedata.normalize('NFC', b + m) for m in ('', '\u0301', '\u0300', '\u0309', '\u0303', '\u0323')]
    for char in sorted(set(chars)):
        base, *found = unicodedata.normalize('NFD', char)
        if char in KEEP or not found or base not in letters or any(m not in marks for m in found):
            continue
        upper = base.isupper()
        above = [m for m in found if m not in BELOW and m != '\u031b']
        letter = {'i': 'ı'}.get(base, base) if above else base
        left, low, right, top = box([s for c in letters[letter] for s in c])
        parts, raised, side = [letter], top + (22 if upper else 40), (left + right) / 2
        for m in found:
            shape = marks[m]
            x0, y0, x1, y1 = box([s for c in shape for s in c])
            size = SIZE.get(m, 1.2)
            sx = min(size, (right - left + 90) / (x1 - x0))
            sy = size * (0.85 if upper else 1) if m in above else size
            if m == '\u031b':
                parts.append((shape, sx, sy, right - 115 - x0 * sx, top - 175 - y0 * sy))
            elif m in BELOW:
                gap = low + 30 if m == '\u0327' else low - 45
                parts.append((shape, sx, sy, side - (x0 + x1) / 2 * sx, gap - y1 * sy))
            elif m == above[0]:
                if len(above) > 1:
                    sx, sy = sx * 0.9, sy * 0.85
                first = side + (x1 - x0) * sx / 2, raised + (y1 - y0) * sy
                parts.append((shape, sx, sy, side - (x0 + x1) / 2 * sx, raised - y0 * sy))
            else:  # a tone over a hat: beside it for the slanted ones, above it for the others
                sx, sy = sx * 0.8, sy * 0.8
                if m in '\u0301\u0300\u0309':
                    parts.append((shape, sx, sy, first[0] - 40 - x0 * sx, raised + 45 - y0 * sy))
                else:
                    parts.append((shape, sx, sy, side - (x0 + x1) / 2 * sx, first[1] + 12 - y0 * sy))
        add(char, parts)
    # Letters made of two, or with a bar.
    bar = lambda x0, x1, y0, y1: [[('moveTo', ((x0, y0),)), ('lineTo', ((x0, y1),)), ('lineTo', ((x1, y1),)), ('lineTo', ((x1, y0),)), ('closePath', ())]]
    add('đ', ['d', (bar(380, 790, 690, 775), 1, 1, 0, 0)])
    add('Đ', ['D', (bar(5, 430, 355, 460), 1, 1, 0, 0)])
    for char, one, two, back in (('œ', 'o', 'e', 125), ('Œ', 'O', 'E', 150)):
        wide = font['hmtx'][cmap[ord(one)]][0] - back
        add(char, [one, (letters[two], 1, 1, wide, 0)])
        name, glyph, _ = new[char]
        new[char] = (name, glyph, wide + font['hmtx'][cmap[ord(two)]][0])

    tables = [t for t in font['cmap'].tables if t.isUnicode()]
    for char, (name, glyph, width) in new.items():
        if name not in glyf.glyphs:
            order.append(name)
            font['vmtx'][name] = font['vmtx'][cmap[ord('o')]]
        glyf[name] = glyph
        glyph.recalcBounds(glyf)
        font['hmtx'][name] = (width, glyph.xMin)
        for t in tables:
            t.cmap[ord(char)] = name
    font['name'].setName(DONE, 10, 3, 1, 0x409)
    font.setGlyphOrder(order)
    glyf.glyphOrder = order
    font['maxp'].numGlyphs = len(order)
    # "fl" and "fi" are drawn with the plain letters.
    records = font['GSUB'].table.FeatureList.FeatureRecord
    for r in records:
        if r.FeatureTag == 'liga':
            r.Feature.LookupListIndex, r.Feature.LookupCount = [], 0
    font.flavor = 'woff2'
    font.save(a.out)
    print('%s: %d letters redrawn, %d KB' % (a.out.name, len(new), a.out.stat().st_size // 1024))


if __name__ == '__main__':
    main()
