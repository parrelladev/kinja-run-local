"""python export.py <pasta dos renders d_*.png> <pasta de destino>: grava PNG 1280 e WebP 640 dos 9 quadros."""
import os, sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image

src, dst = sys.argv[1:3]

def one(name):
    im = Image.open(os.path.join(src, f'd_{name}.png')).convert('RGBA')
    if im.size != (1280, 1280):
        raise SystemExit(f'{name}: esperado 1280x1280, veio {im.size} (render ainda em curso?)')
    im.save(os.path.join(dst, f'bau_{name}.png'), optimize=True)
    w = im.convert('RGBa').resize((640, 640), Image.LANCZOS).convert('RGBA')
    w.save(os.path.join(dst, f'bau_{name}.webp'), quality=90, method=6)

with ThreadPoolExecutor(5) as pool:
    list(pool.map(one, [f'{n}_{k}' for n in ('simples', 'armas', 'equipamentos') for k in (1, 2, 3)]))
