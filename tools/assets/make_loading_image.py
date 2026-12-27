"""Put a picture in the place of the one of the loading screen: a new clienttexturesf2.ht for the package.

The original is the texture `loading` (assets/res/textures/ui/loading.jpg), alone in that bundle of the APK. The new
one has the same name, size, format and place, and the two lists of the game (md5.bytes, version.bytes) learn its
signature and length, so the game shows it by itself: nothing is drawn over the screen.
Give it a picture of 1080x2400. The game squeezes the file to 8:21, so it is stretched here to look right there; what is
missing above and below is filled with a blurred reflection, seen only on screens longer than 20:9.
Usage: python tools/assets/make_loading_image.py --picture <file> --out <folder>
"""
import argparse, hashlib, json, pathlib, struct, zipfile

import make_robin_model as base
import astc_encoder
import lz4.block
import UnityPy
from PIL import Image, ImageChops, ImageFilter, ImageOps, ImageStat
from UnityPy.enums import TextureFormat

MEMBER = 'assets/AssetBundles/Android/clienttexturesf2.ht'
SIZE = (1024, 2048)
SHAPE = (1080, 2835)  # what those 1024x2048 look like on the screen


def swap(bundle, name, content):
    """The same UnityFS file with other bytes in one of its parts. The rest of the file stays as it was: the game showed
    a black screen with the bundle that UnityPy writes."""
    at = bundle.index(b'\0') + 5
    for _ in range(2):  # the two version texts
        at = bundle.index(b'\0', at) + 1
    fields = at
    _, packed, plain, flags = struct.unpack_from('>qIII', bundle, at)
    if flags & 0x3f not in (2, 3) or flags & 0x80 or struct.unpack_from('>I', bundle, 8)[0] != 7:
        raise SystemExit('unexpected bundle layout')
    start = at + 20 + 15 & ~15
    info = bytearray(lz4.block.decompress(bundle[start:start + packed], uncompressed_size=plain))
    here = start + packed
    if flags & 0x200:
        here = here + 15 & ~15
    blocks, at = [], 20
    for _ in range(struct.unpack_from('>i', info, 16)[0]):
        blocks.append(struct.unpack_from('>IIH', info, at))
        at += 10
    data = bytearray()
    for full, size, kind in blocks:
        piece = bundle[here:here + size]
        data += lz4.block.decompress(piece, uncompressed_size=full) if kind & 0x3f else piece
        here += size
    if here != len(bundle):
        raise SystemExit('unexpected bundle length')
    count, at = struct.unpack_from('>i', info, at)[0], at + 4
    for _ in range(count):
        offset, size, _ = struct.unpack_from('>qqI', info, at)
        end = info.index(b'\0', at + 20)
        if info[at + 20:end] == name.encode():
            if size != len(content):
                raise SystemExit('the part has another length')
            data[offset:offset + size] = content
            break
        at = end + 1
    else:
        raise SystemExit('part not found')
    out, done, at = b'', 0, 20
    for full, _, kind in blocks:
        piece = bytes(data[done:done + full])
        small = lz4.block.compress(piece, mode='high_compression', compression=12, store_size=False)
        if len(small) >= full:
            small, kind = piece, kind & ~0x3f
        elif not kind & 0x3f:
            kind |= 3
        struct.pack_into('>IIH', info, at, full, len(small), kind)
        out, done, at = out + small, done + full, at + 10
    info = lz4.block.compress(bytes(info), mode='high_compression', compression=12, store_size=False)
    head = bundle[:start] + info
    if flags & 0x200:
        head += bytes(-len(head) % 16)
    head = bytearray(head)
    struct.pack_into('>qII', head, fields, len(head) + len(out), len(info), plain)
    return bytes(head) + out


def shape(picture):
    wide, tall = SHAPE
    high = round(picture.height * wide / picture.width)
    if high < 2390:
        print('WARNING: shorter than 20:9 (1080x2400); long phones will show the blurred filling')
    picture = picture.resize((wide, high), Image.LANCZOS)
    if high >= tall:
        return picture.crop((0, (high - tall) // 2, wide, (high - tall) // 2 + tall))
    top, out = (tall - high) // 2, Image.new('RGB', SHAPE)
    turned = ImageOps.flip(picture)
    out.paste(turned, (0, top - high))
    out.paste(turned, (0, top + high))
    out = out.filter(ImageFilter.GaussianBlur(24))
    out.paste(picture, (0, top))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--picture', type=pathlib.Path, required=True)
    p.add_argument('--out', type=pathlib.Path, required=True)
    a = p.parse_args()
    apk = zipfile.ZipFile(base.REPO / json.loads((base.REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk'])
    env = UnityPy.load(apk.read(MEMBER))
    textures = [o for o in env.objects if o.type.name == 'Texture2D']
    if [o.peek_name() for o in textures] != ['loading']:
        raise SystemExit('unexpected bundle')
    texture = textures[0].read()
    if (texture.m_Width, texture.m_Height) != SIZE:
        raise SystemExit('unexpected size')
    picture = shape(ImageOps.exif_transpose(Image.open(a.picture)).convert('RGB')).resize(SIZE, Image.LANCZOS)
    # Only the pixels change. All twelve sizes are needed, and blocks of plain colour only: the ones that UnityPy
    # makes carry an alpha channel, and BlueStacks then showed nothing at all.
    if texture.m_TextureFormat != TextureFormat.ASTC_RGB_4x4:
        raise SystemExit('unexpected format')
    maker = astc_encoder.ASTCContext(astc_encoder.ASTCConfig(astc_encoder.ASTCProfile.LDR, 4, 4, 1, 60))
    pixels = b''
    for k in range(texture.m_MipCount):
        size = max(1, SIZE[0] >> k), max(1, SIZE[1] >> k)
        small = picture.resize(size, Image.LANCZOS).convert('RGBA').transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        pixels += maker.compress(astc_encoder.ASTCImage(astc_encoder.ASTCType.U8, *size, 1, small.tobytes()), astc_encoder.ASTCSwizzle.from_str('RGB1'))
    if len(pixels) != texture.m_StreamData.size:
        raise SystemExit('%d bytes, the original has %d' % (len(pixels), texture.m_StreamData.size))
    before = apk.read(MEMBER)
    after = swap(before, texture.m_StreamData.path.split('/')[-1], pixels)
    a.out.mkdir(parents=True, exist_ok=True)
    (a.out / 'clienttexturesf2.ht').write_bytes(after)
    old_sign, new_sign = (hashlib.md5(b).hexdigest().encode() for b in (before, after))
    for name, with_length in (('md5.bytes', False), ('version.bytes', True)):
        data = apk.read('assets/' + name)
        old_mark = old_sign + (struct.pack('<q', len(before)) if with_length else b'')
        if data.count(old_mark) != 1:
            raise SystemExit('the signature of the original is not in ' + name)
        (a.out / name).write_bytes(data.replace(old_mark, new_sign + (struct.pack('<q', len(after)) if with_length else b'')))
    back = next(o for o in UnityPy.load(after).objects if o.type.name == 'Texture2D').read()
    apart = ImageStat.Stat(ImageChops.difference(back.image.convert('RGB'), picture)).mean
    if (back.m_Name, back.m_Width, back.m_Height, back.m_MipCount) != ('loading', *SIZE, texture.m_MipCount) or max(apart) > 4:
        raise SystemExit('the new bundle reads differently: %s' % apart)
    print('%s: %d KB, format %s, %d mips' % (MEMBER.split('/')[-1], len(after) // 1024, back.m_TextureFormat, back.m_MipCount))


if __name__ == '__main__':
    main()
