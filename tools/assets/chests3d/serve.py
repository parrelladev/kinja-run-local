"""Servidor local do renderizador: python serve.py <pasta de saída> [porta]. Recebe o buffer float e grava PNG."""
import http.server, os, sys, urllib.parse
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
OUT, PORT = os.path.abspath(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 8941
os.chdir(os.path.dirname(os.path.abspath(__file__)))

def tone(a, spp, glow):
    a = a[::-1] / spp
    al = np.clip(a[..., 3:], 0, 1)
    if glow:  # brilho da luz interna, só nos quadros com a tampa aberta
        n = a.shape[0]
        hot = np.where(a[..., :3].max(-1, keepdims=True) > 5, a[..., :3], 0)
        g = sum(w * gaussian_filter(hot, (n * s, n * s, 0)) for s, w in ((.008, .10), (.025, .12), (.06, .16)))
        ga = np.clip(g.max(-1, keepdims=True) * .55, 0, 1)
        a = np.concatenate([a[..., :3] + g, a[..., 3:]], -1)
        al = al + (1 - al) * ga
    c = a[..., :3] / np.maximum(al, 1e-4)
    c = c * .92
    k = .72  # linear até k, depois ombro suave
    c = np.where(c > k, k + (1 - k) * (1 - np.exp(-(c - k) / (1 - k))), c)
    l = (c * [.3, .59, .11]).sum(-1, keepdims=True)
    c = np.clip(l + (c - l) * 1.12, 0, 1) ** (1 / 2.2)
    return Image.fromarray((np.concatenate([c, al], -1) * 255 + .5).astype('uint8'), 'RGBA')

class H(http.server.SimpleHTTPRequestHandler):
    def do_POST(self):
        u = urllib.parse.urlparse(self.path); q = urllib.parse.parse_qs(u.query); n = int(q['n'][0])
        name = os.path.basename(u.path)
        if not name.replace('_', '').isalnum():
            return self.send_error(400)
        a = np.frombuffer(self.rfile.read(int(self.headers['Content-Length'])), 'f4').reshape(n, n, 4)
        tone(a, int(q['s'][0]), q.get('g', ['0'])[0] == '1').save(os.path.join(OUT, name + '.png'))
        self.send_response(200); self.end_headers()
    def log_message(self, *a): pass

http.server.ThreadingHTTPServer(('127.0.0.1', PORT), H).serve_forever()
