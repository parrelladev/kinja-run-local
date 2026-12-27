"""Still pictures of the 3D heroes for devices that cannot draw them: offline/assets/ui/stand_<id>.webp.

Run it after make_hero_3d.py. It opens hero3d.js in Microsoft Edge without a window and photographs each hero.
Usage: python tools/assets/make_hero_stills.py [--heroes 1001,4005] [--edge <msedge.exe>]
"""
import argparse, http.server, pathlib, subprocess, tempfile, threading

from PIL import Image

UI = pathlib.Path(__file__).resolve().parents[2] / 'offline' / 'assets' / 'ui'
SIDE = 700
PAGE = """<!DOCTYPE html><body style="margin:0"><canvas id="c" style="width:100vw;height:100vh;display:block"></canvas>
<script>window.matchMedia = function () { return { matches: true }; };</script><script src="hero3d.js"></script>
<script>Hero3D.start(document.getElementById('c'), {}); Hero3D.show(%d);</script>"""


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a):
        super().__init__(*a, directory=str(UI))

    def do_GET(self):
        if not self.path.startswith('/still/'):
            return super().do_GET()
        body = (PAGE % int(self.path.rsplit('/', 1)[1])).replace('src="', 'src="/').replace("'hero3d_'", "'/hero3d_'").encode()
        body = body.replace(b'<body', b'<base href="/"><body', 1)
        self.send_response(200)
        self.send_header('Content-Type', 'text/html')
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *a):
        pass


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--heroes', default='1001,4002,4003,4004,4005')
    p.add_argument('--edge', default=r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
    a = p.parse_args()
    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    for hero in map(int, a.heroes.split(',')):
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
            shot = pathlib.Path(folder) / 'shot.png'
            subprocess.run([a.edge, '--headless=new', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--hide-scrollbars',
                            '--default-background-color=00000000', '--window-size=%d,%d' % (SIDE, SIDE), '--virtual-time-budget=4000',
                            '--user-data-dir=' + folder + '/profile', '--screenshot=' + str(shot), 'http://127.0.0.1:%d/still/%d' % (server.server_port, hero)],
                           capture_output=True, timeout=60, check=True)
            image = Image.open(shot).convert('RGBA')
        if not image.getbbox():
            raise SystemExit('hero %d: empty picture' % hero)
        out = UI / ('stand_%d.webp' % hero)
        image.save(out, 'WEBP', quality=86, method=6)
        print('%s: %d KB' % (out.name, out.stat().st_size // 1024))


if __name__ == '__main__':
    main()
