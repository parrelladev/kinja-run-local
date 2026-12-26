"""Build the model of the fourth hero (Robin, the archer cut from the original game).

The 1.9.1 APK still carries the mesh and textures of `cat_robin`, but not its prefabs, and the
game binary has no SkinnedMeshRenderer.set_bones / Mesh.set_boneWeights (stripped). So the mesh
is rewritten here to use, in the same order, the 49 bones of `kinjia` (prefabs hero_cat01 and
display_cat01): the bridge only has to swap sharedMesh and the main texture.

- The 36 body bones the two skeletons share keep Robin's own bind poses, so the animations move
  him around his own proportions.
- Robin's tail and ears follow the tail and ear bones of kinjia (same role, other names).
- Hat, feather, bandana knot and shoulder pieces have no counterpart: they follow the body bone they hang from.

Output (offline/assets/ui): robin_model.bundle (one Mesh, `robin_mesh`), robin_color.png and robin_light.png.
Read-only on the APK. Usage: python tools/assets/make_robin_model.py [--out <dir>] [--preview <png>]
"""
import argparse, hashlib, io, json, math, pathlib, struct, sys, zipfile

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / 'tools' / 'bundles' / 'python-libs'))
import numpy as np  # noqa: E402
import UnityPy  # noqa: E402

APK_SHA256 = '7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e'
BUNDLES = 'assets/AssetBundles/Android/'
ROBIN = ('clientgameobjectscharacters6.ht', 6505923600925294357)
HOST = ('clientgameobjectscharactersc.ht', -2638640033542934261)
COLOR = ('clienttextures3.ht', -4638133736005206698)
LIGHT = ('clienttextures0.ht', -6877810318351860419)
HOST_PREFAB = ('clientgameobjects4.ht', 'hero_cat01')

ROOT = 'root/Bip001'
PELVIS = ROOT + '/Bip001 Pelvis'
SPINE1 = PELVIS + '/Bip001 Spine/Bip001 Spine1'
HEAD = SPINE1 + '/Bip001 Neck/Bip001 Head'
WEIBA = [PELVIS + '/weiba00']
for n in range(1, 5):
    WEIBA.append(WEIBA[-1] + '/weiba0%d' % n)
# Robin's own bones (CRC32 of a path that no longer exists) -> bone of the host they follow.
# Identified by their bind position: see the comment of each group.
FOLLOW = {
    318729067: WEIBA[0], 790562308: WEIBA[0], 3383206778: WEIBA[1], 114823762: WEIBA[2],   # tail, x = 0
    1283448621: WEIBA[3], 462852702: WEIBA[4],
    829344256: HEAD + '/er01L', 2934370355: HEAD + '/er01L',                              # ears, x = +-0.045..0.081
    1426198276: HEAD + '/er01R', 3277952333: HEAD + '/er01R',
    1014221514: HEAD, 3779796958: HEAD,                                                    # bandana knot
    2413812177: SPINE1, 1521840519: SPINE1, 3574624255: SPINE1, 2066924385: SPINE1,        # quiver, collar, shoulder
}


def crc(path):
    import zlib
    return zlib.crc32(path.encode())


def mat(b):
    return np.array([[b['e%d%d' % (r, c)] for c in range(4)] for r in range(4)])


def unmat(m):
    return {'e%d%d' % (r, c): float(m[r, c]) for r in range(4) for c in range(4)}


def load(apk, where):
    env = UnityPy.load(apk.read(BUNDLES + where[0]))
    return env, next(o for o in env.objects if o.path_id == where[1])


def host_paths(apk):
    """name path (relative to the prefab root) -> local matrix of every bone of the host prefab."""
    env = UnityPy.load(apk.read(BUNDLES + HOST_PREFAB[0]))
    by_id = {o.path_id: o for o in env.objects}
    go = next(o for k, o in env.container.items() if k.lower().endswith('/' + HOST_PREFAB[1] + '.prefab'))
    world = {}

    def walk(tid, parent, path):
        t = by_id[tid].read_typetree()
        q, p, s = t['m_LocalRotation'], t['m_LocalPosition'], t['m_LocalScale']
        x, y, z, w = q['x'], q['y'], q['z'], q['w']
        m = np.eye(4)
        m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                              [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                              [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * [s['x'], s['y'], s['z']]
        m[:3, 3] = [p['x'], p['y'], p['z']]
        name = by_id[t['m_GameObject']['m_PathID']].peek_name()
        here = parent @ m
        path = name if path == '' else path + '/' + name
        world[path] = here
        for c in t['m_Children']:
            walk(c['m_PathID'], here, path)

    root = by_id[go.path_id].read_typetree()['m_Component'][0]['component']['m_PathID']
    for c in by_id[root].read_typetree()['m_Children']:
        walk(c['m_PathID'], np.eye(4), '')
    return world


def channels(tree):
    """numpy views (vertex_count, dim) of the vertex channels this mesh uses, keyed by channel index."""
    vd = tree['m_VertexData']
    raw = bytearray(bytes(vd['m_DataSize']))
    count = vd['m_VertexCount']
    size = {0: 4, 1: 2, 2: 1, 3: 1, 4: 2, 5: 2, 6: 1, 7: 1, 8: 2, 9: 2, 10: 4, 11: 4}
    kind = {0: 'f4', 1: 'f2', 2: 'u1', 6: 'u1', 7: 'i1', 8: 'u2', 9: 'i2', 10: 'u4', 11: 'i4'}
    stride = {}
    for c in vd['m_Channels']:
        d = c['dimension'] & 15
        if d:
            stride[c['stream']] = max(stride.get(c['stream'], 0), c['offset'] + d * size[c['format']])
    start, at = {}, 0
    for s in sorted(stride):
        stride[s] = (stride[s] + 3) & ~3
        start[s] = at
        at = (at + stride[s] * count + 15) & ~15
    views = {}
    for i, c in enumerate(vd['m_Channels']):
        d = c['dimension'] & 15
        if d:
            views[i] = np.ndarray((count, d), np.dtype('<' + kind[c['format']]), raw, start[c['stream']] + c['offset'],
                                  (stride[c['stream']], size[c['format']]))
    return raw, views


def retarget(apk):
    env, robin_obj = load(apk, ROBIN)
    robin = robin_obj.read_typetree()
    host = load(apk, HOST)[1].read_typetree()
    host_hash = host['m_BoneNameHashes']
    host_bind = {h: mat(b) for h, b in zip(host_hash, host['m_BindPose'])}
    robin_bind = {h: mat(b) for h, b in zip(robin['m_BoneNameHashes'], robin['m_BindPose'])}
    parent_of = {}
    for path in WEIBA:
        parent_of[crc(path)] = crc(PELVIS)
    for side in 'LR':
        parent_of[crc(HEAD + '/er01' + side)] = crc(HEAD)
    shared = set(host_hash) & set(robin_bind)
    if len(shared) != 36 or len(host_hash) != 49:
        raise SystemExit('unexpected skeleton: %d shared bones of %d' % (len(shared), len(host_hash)))
    binds = []
    for h in host_hash:
        if h in shared:
            binds.append(robin_bind[h])
        elif h in parent_of:
            # Same place relative to the parent bone as in the host's own rest pose.
            p = parent_of[h]
            world = np.linalg.inv(robin_bind[p]) @ host_bind[p] @ np.linalg.inv(host_bind[h])
            binds.append(np.linalg.inv(world))
        else:
            binds.append(host_bind[h])  # scarf bones: no vertex of Robin uses them
    index = {h: n for n, h in enumerate(host_hash)}
    remap = []
    for h in robin['m_BoneNameHashes']:
        target = h if h in shared else crc(FOLLOW[h])
        remap.append(index[target])
    raw, views = channels(robin)
    weights, joints = views[12], views[13]
    if joints.max() >= len(remap):
        raise SystemExit('bone index out of range')
    joints[:] = np.array(remap, joints.dtype)[joints]
    robin['m_VertexData']['m_DataSize'] = bytes(raw)
    robin['m_BindPose'] = [unmat(b) for b in binds]
    robin['m_BoneNameHashes'] = list(host_hash)
    # Per-bone bounds (used for culling): recomputed for the new list; Unity marks unused bones with inverted boxes.
    pos = views[0].astype(float)
    boxes = []
    for n, b in enumerate(binds):
        used = ((joints == n) & (weights > 0)).any(axis=1)
        if used.any():
            local = (np.c_[pos[used], np.ones(used.sum())] @ b.T)[:, :3]
            lo, hi = local.min(0), local.max(0)
        else:
            lo, hi = np.full(3, np.inf), np.full(3, -np.inf)
        boxes.append({'m_Min': dict(zip('xyz', map(float, lo))), 'm_Max': dict(zip('xyz', map(float, hi)))})
    robin['m_BonesAABB'] = boxes
    robin['m_Name'] = 'robin_mesh'
    return env, robin_obj, robin, views, binds, host_hash


def write_bundle(env, mesh_obj, tree, path, name='robin'):
    """Keep only the mesh and the AssetBundle object of the source bundle, under new names."""
    file = env.assets[0]
    mesh_obj.save_typetree(tree)
    ab = next(o for o in env.objects if o.type.name == 'AssetBundle')
    t = ab.read_typetree()
    t.update(m_Name=name + '_model.bundle', m_AssetBundleName=name + '_model.bundle', m_Dependencies=[], m_SceneHashes=[],
             m_PreloadTable=[{'m_FileID': 0, 'm_PathID': mesh_obj.path_id}],
             m_Container=[(name + '_mesh', {'preloadIndex': 0, 'preloadSize': 1,
                                          'asset': {'m_FileID': 0, 'm_PathID': mesh_obj.path_id}})])
    ab.save_typetree(t)
    for pid in [p for p in file.objects if p not in (mesh_obj.path_id, ab.path_id)]:
        del file.objects[pid]
    file.externals.clear()
    old = file.name
    new = 'CAB-' + hashlib.md5(b'kinja-offline-%s-model' % name.encode()).hexdigest()
    bundle = env.file
    bundle.files[new] = bundle.files.pop(old)
    file.name = new
    path.write_bytes(bundle.save(packer='lz4'))


def preview(path, tex, views, binds, host_hash, tree, world, centre=None, scale=None):
    """Software render of the skinned mesh in the host prefab's rest pose, front and side."""
    from PIL import Image
    names = {crc(p): p for p in world}
    skin = [world[names[h]] @ b for h, b in zip(host_hash, binds)]
    pos = np.c_[views[0].astype(float), np.ones(len(views[0]))]
    out = np.zeros((len(pos), 3))
    for k in range(views[13].shape[1]):
        m = np.array(skin)[views[13][:, k]]
        out += np.einsum('nij,nj->ni', m, pos)[:, :3] * views[12][:, k:k + 1]
    faces = np.frombuffer(bytes(tree['m_IndexBuffer']), '<u2').reshape(-1, 3)
    uv = views[4].astype(float)
    im = np.asarray(Image.open(tex).convert('RGB'))
    sheet = Image.new('RGB', (4 * 380, 480))
    span = np.ptp(out, axis=0)
    up = int(np.argmax(span)) if span.max() > 0 else 1
    print('posed extent', span.round(3), 'min', out.min(0).round(3))
    for n, yaw in enumerate((0, math.pi / 2, math.pi, -math.pi / 2)):
        c, s = math.cos(yaw), math.sin(yaw)
        v = out - ((out.max(0) + out.min(0)) / 2 if centre is None else np.array(centre))
        v = v @ np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]).T
        k = scale or 440 / np.ptp(out[:, 1])
        X, Y, Z = 190 + v[:, 0] * k, 240 - v[:, 1] * k, v[:, 2] * k
        img, zb = np.full((480, 380, 3), 60, np.uint8), np.full((480, 380), -1e9)
        for a, b, d in faces:
            x0, x1 = int(max(0, min(X[a], X[b], X[d]))), int(min(379, max(X[a], X[b], X[d]) + 1))
            y0, y1 = int(max(0, min(Y[a], Y[b], Y[d]))), int(min(479, max(Y[a], Y[b], Y[d]) + 1))
            A = (X[b] - X[a]) * (Y[d] - Y[a]) - (X[d] - X[a]) * (Y[b] - Y[a])
            if x1 < x0 or y1 < y0 or abs(A) < 1e-6:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
            w1 = ((gx - X[a]) * (Y[d] - Y[a]) - (X[d] - X[a]) * (gy - Y[a])) / A
            w2 = ((X[b] - X[a]) * (gy - Y[a]) - (gx - X[a]) * (Y[b] - Y[a])) / A
            w0 = 1 - w1 - w2
            z = w0 * Z[a] + w1 * Z[b] + w2 * Z[d]
            ok = (w0 >= 0) & (w1 >= 0) & (w2 >= 0) & (z > zb[y0:y1 + 1, x0:x1 + 1])
            u = w0 * uv[a, 0] + w1 * uv[b, 0] + w2 * uv[d, 0]
            t = w0 * uv[a, 1] + w1 * uv[b, 1] + w2 * uv[d, 1]
            px = im[(((1 - t) % 1) * (im.shape[0] - 1)).astype(int), ((u % 1) * (im.shape[1] - 1)).astype(int)]
            img[y0:y1 + 1, x0:x1 + 1][ok] = px[ok]
            zb[y0:y1 + 1, x0:x1 + 1][ok] = z[ok]
        sheet.paste(Image.fromarray(img), (n * 380, 0))
    sheet.save(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', type=pathlib.Path, default=REPO / 'offline' / 'assets' / 'ui')
    ap.add_argument('--preview', type=pathlib.Path)
    a = ap.parse_args()
    apk_path = REPO / json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk']
    if hashlib.sha256(apk_path.read_bytes()).hexdigest() != APK_SHA256:
        raise SystemExit('unexpected APK')
    apk = zipfile.ZipFile(apk_path)
    env, obj, tree, views, binds, host_hash = retarget(apk)
    write_bundle(env, obj, tree, a.out / 'robin_model.bundle')
    for where, name in ((COLOR, 'robin_color.png'), (LIGHT, 'robin_light.png')):
        load(apk, where)[1].read().image.convert('RGB').save(a.out / name, optimize=True)
    check = UnityPy.load(str(a.out / 'robin_model.bundle'))
    back = next(iter(check.container.values())).read_typetree()
    assert len(check.objects) == 2 and back['m_BoneNameHashes'] == list(host_hash) and back['m_Name'] == 'robin_mesh'
    if a.preview:
        preview(a.preview, a.out / 'robin_color.png', views, binds, host_hash, tree, host_paths(apk))
    for f in ('robin_model.bundle', 'robin_color.png', 'robin_light.png'):
        print(f, (a.out / f).stat().st_size, 'bytes')


if __name__ == '__main__':
    main()
