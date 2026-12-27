"""The picture on top of the README: the logo and the five heroes turning, from the 3D models of the pages.

GitHub shows no 3D and runs no script, but it plays an animated WebP. Microsoft Edge without a window draws each hero
with hero3d.js, turn by turn. Run it again after make_hero_3d.py or when the logo changes.
Usage: python tools/assets/make_readme_heroes.py [--out docs/images/readme/heroes.webp] [--edge <msedge.exe>]
"""
import argparse, base64, http.server, io, json, pathlib, subprocess, sys, tempfile, threading

from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageFont

REPO = pathlib.Path(__file__).resolve().parents[2]
UI, ART = REPO / 'offline/assets/ui', REPO / 'docs/development/source-art/loading'
HEROES = [(4004, 'Greenwood\nArcher'), (4002, 'Forgestar\nKnight'), (1001, 'Blade of\nVengeance'), (4003, 'Chillmoon\nBladesoul'), (4005, 'Shadow\nMage')]
WIDE, TALL, FRAMES, SECONDS = 1200, 640, 40, 4.0
BOX = 420, 270  # each hero; wide, for the tails and swords as they turn
SHOOT = """shoot: function (angle, time) { cancelAnimationFrame(frame); finger = 1; turn = angle; draw(time * 1000); cancelAnimationFrame(frame); return canvas.toDataURL('image/png'); },
    stop: function () {"""
PAGE = """<!DOCTYPE html><canvas id="c" style="width:%dpx;height:%dpx"></canvas><script src="/hero3d.js"></script><script>
(async function () {
  const pause = ms => new Promise(r => setTimeout(r, ms));
  Hero3D.start(document.getElementById('c'), {});
  for (const id of %s) {
    Hero3D.show(id);
    while (!Hero3D.heroes[id]) await pause(50);
    await pause(1500);  // the paint
    const seconds = Hero3D.heroes[id].seconds, loops = Math.max(1, Math.round(%f / seconds)), out = [];
    for (let i = 0; i < %d; i++) out.push(Hero3D.shoot(i / %d * 2 * Math.PI, i / %d * loops * seconds));
    await fetch('/hero/' + id, { method: 'POST', body: JSON.stringify(out) });
  }
})();</script>"""


def shoot(edge):
    """{hero: [picture of each frame]}"""
    got, done = {}, threading.Event()

    class Handler(http.server.SimpleHTTPRequestHandler):
        def __init__(self, *a):
            super().__init__(*a, directory=str(UI))

        def answer(self, body, kind):
            self.send_response(200)
            self.send_header('Content-Type', kind)
            self.end_headers()
            self.wfile.write(body.encode())

        def do_GET(self):
            if self.path == '/shoot':
                return self.answer(PAGE % (*BOX, json.dumps([h for h, _ in HEROES]), SECONDS, FRAMES, FRAMES, FRAMES), 'text/html')
            if self.path == '/hero3d.js':
                text = (UI / 'hero3d.js').read_text(encoding='utf-8')
                assert text.count('stop: function () {') == 1
                return self.answer(text.replace('stop: function () {', SHOOT), 'text/javascript')
            super().do_GET()

        def do_POST(self):
            data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
            got[int(self.path.rsplit('/', 1)[1])] = [Image.open(io.BytesIO(base64.b64decode(d.split(',')[1]))).convert('RGBA') for d in data]
            self.answer('', 'text/plain')
            if len(got) == len(HEROES):
                done.set()

        def log_message(self, *a):
            pass

    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        browser = subprocess.Popen([edge, '--headless=new', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--force-device-scale-factor=2',
                                    '--user-data-dir=' + folder, 'http://127.0.0.1:%d/shoot' % server.server_port], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        ok = done.wait(100)
        browser.terminate()
        browser.wait(10)
    if not ok:
        raise SystemExit('only %d of %d heroes were drawn' % (len(got), len(HEROES)))
    return got


def font(size):
    sys.path.append(str(REPO / 'tools/bundles/python-libs'))  # brotli
    from fontTools.ttLib import TTFont
    f, raw = TTFont(UI / 'kinja_ui.woff2'), io.BytesIO()
    f.flavor = None
    f.save(raw)
    raw.seek(0)
    return ImageFont.truetype(raw, size)


def stage():
    """What does not move: the sky of the loading picture, the logo, a light and the name of each hero."""
    sky = Image.open(ART / 'background.jpg').convert('RGB').crop((0, 0, 900, 480)).resize((WIDE, TALL), Image.LANCZOS)
    base = ImageEnhance.Brightness(sky.filter(ImageFilter.GaussianBlur(3))).enhance(0.62).convert('RGBA')
    shade = Image.new('RGBA', base.size)
    d = ImageDraw.Draw(shade)
    for y in range(300, TALL):
        d.line([(0, y), (WIDE, y)], fill=(16, 12, 34, int(200 * (y - 300) / (TALL - 300))))
    base.alpha_composite(shade)
    logo = Image.open(ART / 'logo.webp').convert('RGBA')
    logo = logo.crop(logo.getbbox())
    logo.thumbnail((430, 280), Image.LANCZOS)
    base.alpha_composite(logo, ((WIDE - logo.width) // 2, 8))
    glow, names, letters = Image.new('RGBA', base.size), ImageDraw.Draw(base), font(25)
    for i, (_, name) in enumerate(HEROES):
        x = centre(i)
        ImageDraw.Draw(glow).ellipse([x - 88, 526, x + 88, 562], fill=(255, 196, 92, 150))
        names.multiline_text((x, 602), name, font=letters, fill='white', stroke_width=3, stroke_fill=(26, 22, 38), anchor='mm', align='center', spacing=2)
    base.alpha_composite(glow.filter(ImageFilter.GaussianBlur(9)))
    return base


def centre(i):
    return WIDE * (2 * i + 1) // (2 * len(HEROES))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--out', type=pathlib.Path, default=REPO / 'docs/images/readme/heroes.webp')
    p.add_argument('--edge', default=r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
    a = p.parse_args()
    shots, back, frames = shoot(a.edge), stage(), []
    for n in range(FRAMES):
        page = back.copy()
        for i, (hero, _) in enumerate(HEROES):
            one = shots[hero][n].resize(BOX, Image.LANCZOS)
            if not one.getbbox():
                raise SystemExit('hero %d: empty picture' % hero)
            page.paste(one, (centre(i) - BOX[0] // 2, 562 - BOX[1] + 6), one)
        frames.append(page.convert('RGB'))
    frames[0].save(a.out, save_all=True, append_images=frames[1:], duration=int(SECONDS * 1000 / FRAMES), loop=0, quality=72, method=4)
    print('%s: %d frames, %d KB' % (a.out.name, len(frames), a.out.stat().st_size // 1024))


if __name__ == '__main__':
    main()
