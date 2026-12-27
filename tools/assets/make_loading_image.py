"""Put a picture in the place of the one of the loading screen: a new clienttexturesf2.ht for the package.

The original is the texture `loading` (assets/res/textures/ui/loading.jpg), alone in that bundle of the APK. The new
one has the same name, size, format and place, and the two lists of the game (md5.bytes, version.bytes) learn its
signature and length, so the game shows it by itself: nothing is drawn over the screen.
The scene of the loading screen changes too: instead of staying in the middle, the picture goes up on long screens, so
that a logo near the top is not cut on short ones (HANG).
Give it a picture of 1080x2400 or a little longer. The game squeezes the file to 8:21, so it is stretched here to look right there; what is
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
SCENE = 'assets/AssetBundles/Android/clientloading49e518c911cdecef4a11f9aa8193d922.ht'
# Top of the picture = HANG[0] of the height of the screen + HANG[1], from the bottom; the screen is 720 wide.
HANG = (0.74, 621)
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


def hang(bundle):
    """The scene with the picture (LoadingUI/imgLogin, a UITexture) tied to the screen by its top and bottom."""
    for file in UnityPy.load(bundle).assets:
        for o in file.objects.values():
            if o.type.name != 'MonoBehaviour':
                continue
            t = o.read_typetree()
            if t.get('mTexture', {}).get('m_PathID') != -2161527721245488842:
                continue
            if (t['mWidth'], t['mHeight'], t['mPivot']) != (722, 1925, 4) or any(t[k]['target']['m_PathID'] for k in ('leftAnchor', 'rightAnchor', 'bottomAnchor', 'topAnchor')):
                raise SystemExit('unexpected loading scene')
            here = file.objects[t['m_GameObject']['m_PathID']].read_typetree()['m_Component'][0]['component']['m_PathID']
            root = file.objects[here].read_typetree()['m_Father']['m_PathID']
            old = bytes(o.get_raw_data())
            at = old.index(struct.pack('<iqfi', 0, 0, 0.0, -1) + struct.pack('<iqfi', 0, 0, 1.0, 1))  # bottom, top
            new = old[:at] + struct.pack('<iqfi', 0, root, HANG[0], HANG[1] - 1925) + struct.pack('<iqfi', 0, root, *HANG) + old[at + 40:]
            data = bytes(file.reader.bytes)
            if data.count(old) != 1:
                raise SystemExit('the picture of the scene was not found once')
            return swap(bundle, file.name, data.replace(old, new))
    raise SystemExit('the loading scene has no picture')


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
    p.add_argument('--middle', action='store_true', help='leave the picture in the middle, as in the original')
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
    changes = {MEMBER: (before, after)}
    if not a.middle:
        scene = apk.read(SCENE)
        changes[SCENE] = (scene, hang(scene))
    lists = {name: apk.read('assets/' + name) for name in ('md5.bytes', 'version.bytes')}
    for member, (old, new) in changes.items():
        (a.out / member.split('/')[-1]).write_bytes(new)
        for name in lists:
            mark = lambda b: hashlib.md5(b).hexdigest().encode() + (struct.pack('<q', len(b)) if name == 'version.bytes' else b'')
            if lists[name].count(mark(old)) != 1:
                raise SystemExit('the signature of %s is not in %s' % (member, name))
            lists[name] = lists[name].replace(mark(old), mark(new))
    for name, data in lists.items():
        (a.out / name).write_bytes(data)
    back = next(o for o in UnityPy.load(after).objects if o.type.name == 'Texture2D').read()
    apart = ImageStat.Stat(ImageChops.difference(back.image.convert('RGB'), picture)).mean
    if (back.m_Name, back.m_Width, back.m_Height, back.m_MipCount) != ('loading', *SIZE, texture.m_MipCount) or max(apart) > 4:
        raise SystemExit('the new bundle reads differently: %s' % apart)
    print('%s: %d KB, format %s, %d mips' % (MEMBER.split('/')[-1], len(after) // 1024, back.m_TextureFormat, back.m_MipCount))


if __name__ == '__main__':
    main()
