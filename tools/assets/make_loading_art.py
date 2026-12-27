"""Put the logo on the art of the loading screen: offline/assets/loading.jpg, from docs/development/source-art/loading.

The game centres the picture and cuts it above and below, so the logo starts just under what a 16:9 screen cuts and is
whole on every phone. --height: how tall the logo is, in pixels of 1080x2400.
Usage: python tools/assets/make_loading_art.py [--height 415] [--top 268] [--out <jpg>]
"""
import argparse, pathlib

from PIL import Image

REPO = pathlib.Path(__file__).resolve().parents[2]
ART = REPO / 'docs' / 'development' / 'source-art' / 'loading'
SIZE = (1080, 2400)
FLOOR = 2310, 190  # the bare floor under the heroes starts here, and grows to this height for the longest phones


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--height', type=int, default=415)
    p.add_argument('--top', type=int, default=268)  # 255 is where a 16:9 screen begins
    p.add_argument('--out', type=pathlib.Path, default=REPO / 'offline' / 'assets' / 'loading.jpg')
    a = p.parse_args()
    picture = Image.open(ART / 'background.jpg').convert('RGB').resize(SIZE, Image.LANCZOS)
    longer = Image.new('RGB', (SIZE[0], sum(FLOOR)))
    longer.paste(picture, (0, 0))
    longer.paste(picture.crop((0, FLOOR[0], *SIZE)).resize((SIZE[0], FLOOR[1]), Image.LANCZOS), (0, FLOOR[0]))
    picture = longer
    logo = Image.open(ART / 'logo.webp').convert('RGBA')
    # Measured without the soft shadow, which is pasted too.
    left, top, right, bottom = logo.getchannel('A').point(lambda v: 255 if v > 100 else 0).getbbox()
    k = a.height / (bottom - top)
    logo = logo.resize((round(logo.width * k), round(logo.height * k)), Image.LANCZOS)
    picture.paste(logo, (round(SIZE[0] / 2 - (left + right) / 2 * k), round(a.top - top * k)), logo)
    picture.save(a.out, quality=95, subsampling=0)
    print('%s: logo from %d to %d' % (a.out.name, a.top, a.top + a.height))


if __name__ == '__main__':
    main()
