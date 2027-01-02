"""Ring of the Celestial special button: offline/assets/ui/prim_ring_track.png, prim_ring.png and prim_ring_star.png.

The drawing is the user's own prototype (02/01/2027), same geometry and colours, split in the three pieces the game
needs: the empty crystal track, the full prismatic bar, which the game fills, and the star that follows its end.
Rendered by a headless Edge or Chrome with a transparent background. Usage: python tools/assets/make_primordial_ring.py
"""
import math
import pathlib
import shutil
import subprocess
import tempfile

from PIL import Image

UI = pathlib.Path(__file__).resolve().parents[2] / 'offline/assets/ui'
BROWSERS = (r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe', r'C:\Program Files\Microsoft\Edge\Application\msedge.exe',
            r'C:\Program Files\Google\Chrome\Application\chrome.exe')
C, R = 130, 110


def at(radius, part):  # part of the turn, clockwise from 12 o'clock
    a = (part * 360 - 90) * math.pi / 180
    return C + radius * math.cos(a), C + radius * math.sin(a)


def circle(radius, colour, width):
    return f'<circle cx="{C}" cy="{C}" r="{radius}" fill="none" stroke="{colour}" stroke-width="{width}"/>'


def track():
    out = circle(R, 'rgba(215,232,248,.42)', 14) + circle(R, 'rgba(255,255,255,.55)', 8)
    for i in range(24):
        big = i % 2 == 0
        (x1, y1), (x2, y2) = at(104.5 if big else 107.5, i / 24), at(115.5 if big else 112.5, i / 24)
        out += (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#8aa6c4" stroke-opacity="{.55 if big else .35}" '
                f'stroke-width="{1.4 if big else 1}" stroke-linecap="round"/>')
    return out + circle(117, 'rgba(138,166,196,.75)', 1.3) + circle(103, 'rgba(138,166,196,.75)', 1.3)


def bar():
    colours = ('#4ef2e6', '#6ab7ff', '#a874ff', '#ff7cc4', '#4ef2e6')
    ways = ((0, 0, 1, 1), (1, 0, 0, 1), (1, 1, 0, 0), (0, 1, 1, 0))
    points = ('130 20', '240 130', '130 240', '20 130', '130 20')
    defs = ('<filter id="glow" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="2.2" result="b"/>'
            '<feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>')
    out = ''
    for i, (x1, y1, x2, y2) in enumerate(ways):
        defs += (f'<linearGradient id="q{i}" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}"><stop offset="0" stop-color="{colours[i]}"/>'
                 f'<stop offset="1" stop-color="{colours[i + 1]}"/></linearGradient>')
        out += f'<path d="M {points[i]} A 110 110 0 0 1 {points[i + 1]}" fill="none" stroke="url(#q{i})" stroke-width="14"/>'
    for i in range(24):
        p = lambda r, k: '%.2f,%.2f' % at(r, (i + k) / 24)
        even = i % 2 == 0
        for r, fill, line in ((116.5, .34 if even else .14, .28), (103.5, .10 if even else .26, .22)):
            out += (f'<polygon points="{p(R, 0)} {p(r, .5)} {p(R, 1)}" fill="rgba(255,255,255,{fill})" '
                    f'stroke="rgba(255,255,255,{line})" stroke-width=".5"/>')
        if i % 3 == 1:
            x, y = at(R, (i + .5) / 24)
            out += (f'<path transform="translate({x} {y})" d="M 0 -4.2 L 1 -1 L 4.2 0 L 1 1 L 0 4.2 L -1 1 L -4.2 0 L -1 -1 Z" '
                    'fill="#fff" opacity=".85"/>')
    out += circle(116.4, 'rgba(255,255,255,.85)', 1.1) + circle(103.6, 'rgba(255,255,255,.75)', 1.1)
    out += circle(117, 'rgba(124,92,214,.55)', 1.2) + circle(103, 'rgba(124,92,214,.55)', 1.2)
    return f'<defs>{defs}</defs><g filter="url(#glow)">{out}</g>'


def star():
    return ('<defs><radialGradient id="g"><stop offset="0" stop-color="#fff"/><stop offset=".35" stop-color="#fef08a" stop-opacity=".85"/>'
            '<stop offset=".7" stop-color="#67e8f9" stop-opacity=".35"/><stop offset="1" stop-color="#67e8f9" stop-opacity="0"/>'
            '</radialGradient></defs><circle r="18" fill="url(#g)"/>'
            '<path d="M 0 -15 L 2.4 -2.4 L 15 0 L 2.4 2.4 L 0 15 L -2.4 2.4 L -15 0 L -2.4 -2.4 Z" fill="#fff"/>'
            '<path d="M 0 -7 L 1.2 -1.2 L 7 0 L 1.2 1.2 L 0 7 L -1.2 1.2 L -7 0 L -1.2 -1.2 Z" fill="#fef9c3" transform="rotate(45)"/>'
            '<circle r="2.8" fill="#fff"/>')


def main():
    browser = next((b for b in BROWSERS if pathlib.Path(b).exists()), None) or shutil.which('chrome')
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        tmp = pathlib.Path(tmp)
        for name, box, drawing, size in (('prim_ring_track', '0 0 260 260', track(), 416), ('prim_ring', '0 0 260 260', bar(), 416),
                                         ('prim_ring_star', '-20 -20 40 40', star(), 128)):
            page = tmp / (name + '.html')
            page.write_text(f'<style>*{{margin:0}}</style><svg xmlns="http://www.w3.org/2000/svg" viewBox="{box}" width="{size * 2}" '
                            f'height="{size * 2}" style="display:block">{drawing}</svg>', encoding='utf-8')
            shot = tmp / (name + '.png')
            subprocess.run([browser, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
                            f'--user-data-dir={tmp / "profile"}', f'--window-size={size * 2},{size * 2 + 200}', f'--screenshot={shot}',
                            page.as_uri()], check=True, capture_output=True, timeout=60)
            image = Image.open(shot).convert('RGBA').crop((0, 0, size * 2, size * 2))
            assert image.getpixel((1, 1))[3] == 0, 'the background is not transparent'
            image.resize((size, size), Image.LANCZOS).save(UI / (name + '.png'), optimize=True)
            print(name, size, (UI / (name + '.png')).stat().st_size)


main()
