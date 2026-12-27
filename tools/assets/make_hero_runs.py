"""Turn the frames of record_heroes.py into one looping picture per hero: offline/assets/ui/run_<id>.webp.

Finds where the run repeats, crops the five heroes the same way and keeps the transparent background.
Usage: python tools/assets/make_hero_runs.py <folder of record_heroes.py>
"""
import pathlib, sys

import numpy as np
from PIL import Image

UI = pathlib.Path(__file__).resolve().parents[2] / 'offline/assets/ui'
RATE, SIZE, LEAST = 30, 460, 12  # frames per second, side of the picture, shortest loop in frames


def loop(frames):
    """(first, length) of the stretch whose end is most like its start."""
    small = [np.asarray(f.convert('RGBa').resize((108, 108))).astype(float) for f in frames]
    best = min(((np.abs(small[i] - small[i + n]).mean() + np.abs(small[i + 1] - small[i + n + 1]).mean(), n, i)
                for n in range(LEAST, len(small) - 2) for i in range(len(small) - n - 1)), key=lambda x: x[0] * (1 + x[1] / 400))
    step = np.mean([np.abs(a - b).mean() for a, b in zip(small, small[1:])])
    return best[2], best[1], best[0] / 2 / step  # last: 1 = the jump is as small as an ordinary step


def main(source):
    for folder in sorted(pathlib.Path(source).glob('hero_*')):
        frames = [Image.open(p).convert('RGBA') for p in sorted(folder.glob('hero_*.png'))]
        first, length, jump = loop(frames)
        frames = frames[first:first + length]
        boxes = np.array([f.getchannel('A').point(lambda v: 255 if v > 16 else 0).getbbox() for f in frames])
        left, top, right, bottom = boxes[:, 0].min(), boxes[:, 1].min(), boxes[:, 2].max(), boxes[:, 3].max()
        side = int(max(right - left, bottom - top) * 1.04)
        x, y = (left + right - side) // 2, bottom + side // 50 - side  # feet on the same line in every picture
        frames = [f.convert('RGBa').crop((x, y, x + side, y + side)).resize((SIZE, SIZE), Image.LANCZOS).convert('RGBA') for f in frames]
        out = UI / ('run_%s.webp' % folder.name.split('_')[1])
        frames[0].save(out, save_all=True, append_images=frames[1:], duration=round(1000 / RATE), loop=0, quality=78, alpha_quality=85, method=4)
        print('%s: %d frames from %d, jump %.2f, %d KB' % (out.name, length, first, jump, out.stat().st_size // 1024))


if __name__ == '__main__':
    main(sys.argv[1])
