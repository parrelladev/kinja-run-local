"""Build the model of the fifth hero (the mage) from the user's turnaround picture.

The first picture (docs/development/source-art/mage/reference_turnaround.jpg) was drawn over the four views of
Robin's body, so the two match to a few pixels. The body, with its weights, comes from Robin (see
make_robin_model.py); hat, scarf, capelet, tunic and small pieces are modelled here, in the pixels of the
picture; and the picture itself, seen from each side, is the texture.

Space of the new parts: "picture space" (px, Y, pz) = pixels right of the middle of the front view, down from
the top of the picture, and right of the middle of the second view. place() turns it into the posed model.

Output (offline/assets/ui): mage_model.bundle (one Mesh, `mage_mesh`), mage_color.jpg and mage_light.png.
Read-only on the APK. Usage: python tools/assets/make_mage_model.py [--out <dir>] [--preview <png>]
"""
import argparse, hashlib, json, math, pathlib, zipfile

import make_robin_model as base
import numpy as np
import UnityPy
from PIL import Image
from scipy import ndimage, sparse
from scipy.sparse import csgraph
from scipy.spatial import cKDTree

REPO = base.REPO
PICTURE = REPO / 'docs/development/source-art/mage/art/turnaround_hd.jpg'  # the four views redrawn larger, laid over the first picture
ZOOM = 3  # pixels of that file for each pixel of the first picture, which is what every number here is measured in
SCALE, MID_Y, MID_YW, MID_ZW = 973.0, 316.0, 0.2935, -0.1075  # pixels per unit; picture middle in the model
VIEWS = [250, 750, 1250, 1750]                                # middle column of each view
DIRS = np.array([[0, 0, 1], [-1, 0, 0], [0, 0, -1], [1, 0, 0]], float)  # where the camera of each view stands
KEEP = {0, 2, 4, 22, 25, 26}  # parts of Robin: arms, body with legs and tail, head, bracers, hands
ATLAS = 2048
FUR, LEATHER, CLAW = (40, 35, 50), (92, 68, 66), (222, 200, 200)
PURPLE, PURPLE_DARK, NAVY, PINK, SILVER, TEAL = (88, 52, 128), (52, 30, 82), (44, 36, 88), (132, 44, 98), (176, 172, 196), (32, 92, 100)
SWATCHES = [FUR, LEATHER, CLAW, PURPLE, PURPLE_DARK, NAVY, PINK, SILVER, TEAL, (70, 200, 90), (120, 60, 200), (150, 210, 235), (180, 90, 50), (110, 60, 235), (38, 26, 44)]
NECK = len(SWATCHES) - 1


def place(p):
    p = np.asarray(p, float)
    return np.stack([p[..., 0] / SCALE, MID_YW - (p[..., 1] - MID_Y) / SCALE, p[..., 2] / SCALE + MID_ZW], -1)


def project(v, view):
    """Model points -> pixel of the picture (x, y) and depth towards the camera of that view."""
    side = [v[:, 0], v[:, 2] - MID_ZW, -v[:, 0], -(v[:, 2] - MID_ZW)][view]
    return VIEWS[view] + side * SCALE, MID_Y - (v[:, 1] - MID_YW) * SCALE, v @ DIRS[view]


# ---- new parts ----------------------------------------------------------------------------------------

class Part:
    """Triangles in picture space. weigh(points) -> {bone: weights}. swatch: colour where no view sees it."""

    def __init__(self, name, points, faces, weigh, swatch, flat=False):
        self.name, self.p, self.f = name, np.asarray(points, float), np.asarray(faces, int)
        self.weigh, self.swatch, self.flat = weigh, swatch, flat


CLOTH = ('scarf', 'cape', 'cape inside', 'skirt', 'skirt inside', 'skirt back', 'panel')


def grid(rows, closed=True, flip=False):
    n, faces = len(rows[0]), []
    for r in range(len(rows) - 1):
        for c in range(n if closed else n - 1):
            a, b = r * n + c, r * n + (c + 1) % n
            faces += [(a, b, a + n), (b, b + n, a + n)]
    return [p for row in rows for p in row], [f[::-1] for f in faces] if flip else faces


def lining(points, faces, push):
    """The inside of a cloth: same shape, turned over and a little inwards."""
    p = np.asarray(points, float)
    middle = p.mean(0)
    d = p - middle
    d[:, 1] = 0
    return p - d / (np.linalg.norm(d, axis=1, keepdims=True) + 1e-9) * push, [f[::-1] for f in faces]


def only(**bones):
    return lambda p: {b.replace('_', ' '): np.full(len(p), w) for b, w in bones.items()}


def box(centre, half, turn):
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    points, faces = [], []
    for axis in range(3):
        for sign in (-1, 1):
            u, v = [i for i in range(3) if i != axis]
            quad = []
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                q = np.zeros(3)
                q[axis], q[u], q[v] = sign * half[axis], a * half[u], b * half[v]
                quad.append((centre[0] + q[0] * c - q[1] * s, centre[1] + q[0] * s + q[1] * c, centre[2] + q[2]))
            n = len(points)
            points += quad
            faces += [(n, n + 1, n + 2), (n, n + 2, n + 3)]
    return points, faces


def ball(c, r, rows=6, n=9, squash=1.0):
    ring = lambda t: [(c[0] + r * math.sin(t) * math.sin(a), c[1] - r * squash * math.cos(t), c[2] + r * math.sin(t) * math.cos(a))
                      for a in np.arange(n) * 2 * math.pi / n]
    return grid([ring(max(0.02, min(math.pi - 0.02, math.pi * k / rows))) for k in range(rows + 1)])


def torus(c, r, thick, axis, n=12, m=5):
    axis = np.array(axis, float) / np.linalg.norm(axis)
    u = np.cross(axis, [0.3, 1, 0.2])
    u /= np.linalg.norm(u)
    v = np.cross(axis, u)
    rows = []
    for i in range(n + 1):
        a = 2 * math.pi * i / n
        out = u * math.cos(a) + v * math.sin(a)
        rows.append([tuple(np.array(c) + out * (r + thick * math.cos(b)) + axis * thick * math.sin(b)) for b in np.arange(m) * 2 * math.pi / m])
    return grid(rows)


def rod(a, b, ra, rb, n=8):
    a, b = np.array(a, float), np.array(b, float)
    d = (b - a) / np.linalg.norm(b - a)
    u = np.cross(d, [0, 0.2, 1])
    u /= np.linalg.norm(u)
    v = np.cross(d, u)
    ring = lambda c, r: [tuple(c + r * (u * math.cos(t) + v * math.sin(t))) for t in np.arange(n) * 2 * math.pi / n]
    return grid([ring(a, 0.01), ring(a, ra), ring(b, rb), ring(b, 0.01)])


def ring(angles, rx, front, back, y):
    """Points around the body: angle 0 is the front, 90 the right of the picture."""
    out = []
    for d in angles:
        a = math.radians(d)
        out.append((rx * math.sin(a), y(d) if callable(y) else y, (front + back) / 2 + (front - back) / 2 * math.cos(a)))
    return out


def curve(*points):
    xs, ys = zip(*points)
    return lambda d: float(np.interp((d + 180) % 360 - 180, xs, ys))


def parts():
    head = only(Head=1)
    out = []
    add = lambda name, shape, weigh, swatch, **k: out.append(Part(name, shape[0], shape[1], weigh, swatch, **k))
    around = np.arange(0, 360, 15)

    # Hat. Each ring of the cone: its front and back points in the side view, and half its width in the front view.
    cone = [((166, 169), (34, 171), 58), ((158, 141), (45, 143), 50), ((147, 119), (50, 121), 43), ((126, 95), (54, 112), 38), ((104, 72), (54, 104), 33),
            ((76, 55), (54, 100), 29), ((50, 43), (50, 97), 23), ((32, 56), (32, 93), 16), ((14, 70), (13, 95), 10), ((-26, 61), (-26, 63), 1)]
    rows = []
    for (fz, fy), (bz, by), rx in cone:
        rows.append([(rx * math.sin(math.radians(d)), (fy + by) / 2 + (fy - by) / 2 * math.cos(math.radians(d)),
                      (fz + bz) / 2 + (fz - bz) / 2 * math.cos(math.radians(d))) for d in around])
    add('hat', grid(rows), head, PURPLE)
    edge = curve((-180, 208), (-130, 204), (-90, 192), (-40, 188), (0, 199), (40, 201), (90, 205), (130, 209), (180, 208))
    brim = [ring(around, 58, 166, 34, 169), ring(around, 100, 203, 0, lambda d: 170 + 0.42 * (edge(d) - 170)), ring(around, 146, 238, -36, edge)]
    top = grid(brim)
    add('brim', top, head, PURPLE)
    add('brim under', ([(x, y + 3, z) for x, y, z in top[0]], [f[::-1] for f in top[1]]), head, PURPLE_DARK)
    add('buckle', ball((-6, 147, 158), 17, 6, 10), head, (90, 60, 130))
    feather = [(64, 59), (52, 70), (43, 88), (31, 100), (38, 116), (46, 134), (53, 116), (60, 98), (65, 80)]
    for z, turn in ((112, 1), (109, -1)):
        f = [(0, i, i + 1)[::turn] for i in range(1, len(feather) - 1)]
        add('feather', ([(x, y, z) for x, y in feather], f), head, (110, 60, 235), flat=True)
    add('crystal', ball((0, 136, 14.5), 8, 4, 6, 2.5), head, (150, 210, 235), flat=True)
    add('beads', ball((0, 109, 15), 4, 4, 6, 2.0), head, SILVER)
    add('thread', rod((0, 90, 15), (0, 104, 15), 1.2, 1.2, 5), head, SILVER)
    add('hat ring', torus((0, 82, 15), 13, 2, (0, 0.15, 1), 10, 4), head, SILVER)
    add('earring L', torus((-88, 142, 110), 11, 2.2, (0.35, 0.2, 1), 12, 5), only(er01L=1), SILVER)
    add('earring R', torus((88, 148, 110), 12, 2.2, (-0.35, 0.2, 1), 12, 5), only(er01R=1), SILVER)

    # Cloth. The seams are closed; the pictures paint the openings.
    scarf = [ring(around, 46, 128, 50, curve((-180, 251), (-90, 266), (0, 279), (90, 266), (180, 251))),
             ring(around, 63, 150, 37, curve((-180, 281), (-90, 285), (0, 300), (90, 285), (180, 281))),
             ring(around, 57, 150, 34, curve((-180, 317), (-150, 311), (-90, 303), (-40, 322), (0, 338), (40, 322), (90, 303), (150, 311), (180, 317)))]
    s = grid(scarf)
    add('scarf', s, lambda p: {'Spine1': np.full(len(p), 0.8), 'Neck': np.full(len(p), 0.2)}, PINK)

    def cape_weights(p):
        arm = np.clip((np.abs(p[:, 0]) - 45) / 70, 0, 0.45)
        return {'Spine1': 1 - arm, 'L UpperArm': arm * (p[:, 0] < 0), 'R UpperArm': arm * (p[:, 0] >= 0)}
    hem = curve((-180, 346), (-140, 345), (-95, 341), (-60, 345), (-35, 356), (-24, 356), (-18, 322), (18, 322), (24, 356), (35, 356), (60, 345), (95, 338), (140, 340), (180, 346))
    fine = np.concatenate([np.arange(-180, -40, 14), [-35, -24, -18, -6, 6, 18, 24, 35], np.arange(42, 180, 14)])
    cape = [ring(fine, 56, 142, 42, 291), ring(fine, 86, 145, 36, 313), ring(fine, 111, 147, 35, hem)]
    c = grid(cape)
    add('cape', c, cape_weights, PURPLE)
    add('cape inside', lining(*c, 3), cape_weights, PURPLE_DARK)

    def skirt_weights(p):
        leg = np.clip((p[:, 1] - 425) / 70, 0, 1) * 0.55 * np.clip(np.abs(p[:, 0]) / 40, 0, 1)
        return {'Pelvis': 1 - leg, 'L Thigh': leg * (p[:, 0] < 0), 'R Thigh': leg * (p[:, 0] >= 0)}
    # Column by column from the front edge to the slit of the tail: waist, belt line and hem.
    half = [((-14, 390, 146), (-20, 425, 149), (-48, 493, 167)), ((-34, 388, 141), (-42, 425, 147), (-62, 478, 152)), ((-49, 386, 118), (-62, 425, 122), (-83, 463, 118)),
            ((-53, 386, 92), (-68, 425, 88), (-88, 462, 84)), ((-49, 386, 66), (-62, 425, 55), (-85, 461, 50)), ((-30, 385, 44), (-38, 425, 34), (-50, 484, 17)),
            ((-13, 385, 38), (-14, 425, 28), (-16, 505, 3)), ((-6, 385, 37), (-8, 412, 32), (-10, 474, 12))]
    for side in (-1, 1):
        rows = [[(-side * x, y, z) if side == 1 else (x, y, z) for x, y, z in level] for level in zip(*half)]
        g = grid(rows, closed=False, flip=side == 1)
        g = (g[0], [f[::-1] for f in g[1]])
        add('skirt', g, skirt_weights, NAVY)
        add('skirt inside', lining(*g, 3), skirt_weights, PURPLE_DARK)
    add('skirt back', grid([[(-6, 385, 37), (6, 385, 37)], [(-8, 412, 32), (8, 412, 32)]], closed=False), skirt_weights, NAVY)
    front = [[(-16, 388, 145), (0, 388, 147), (16, 388, 145)], [(-22, 425, 146), (0, 425, 149), (22, 425, 146)], [(-28, 469, 150), (0, 473, 154), (28, 469, 150)]]
    add('panel', (grid(front, closed=False)[0], [f[::-1] for f in grid(front, closed=False)[1]]), only(Pelvis=1), TEAL)

    waist = only(Spine=0.3, Pelvis=0.7)
    add('book', box((-62, 415, 129), (17, 28, 21), 20), waist, LEATHER, flat=True)
    add('pouch', box((57, 408, 122), (15, 21, 17), -20), waist, (120, 62, 44), flat=True)
    add('buckle belt', box((2, 408, 150), (16, 13, 4), -8), waist, (170, 130, 80), flat=True)
    chest = only(Spine1=1)
    for x, y, z, cx, cy, tone in ((-14, 362, 155, 1, 342, (70, 200, 90)), (14, 381, 152, 25, 362, (120, 60, 200))):
        add('potion', ball((x, y, z), 10.5), chest, tone)
        add('cork', rod(((x + cx) / 2, (y + cy) / 2, z), (cx, cy, z), 5, 5.5), chest, (150, 170, 200))
    add('tail ring', torus((0, 456, -160), 19, 2.6, (0, 0.12, 1), 14, 5), 'tail', SILVER)
    return out


# ---- assembly -----------------------------------------------------------------------------------------

def normals(v, f, flat):
    n = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
    out = np.zeros_like(v)
    for k in range(3):
        np.add.at(out, f[:, k], n)
    return out / (np.linalg.norm(out, axis=1, keepdims=True) + 1e-12)


def robin_body(views, tree, posed, robin_texture):
    """Kept parts of Robin: faces, and the colour each hidden face should get, told by his own texture."""
    faces = np.frombuffer(bytes(tree['m_IndexBuffer']), '<u2').reshape(-1, 3).astype(int)
    _, weld = np.unique(np.round(views[0], 5), axis=0, return_inverse=True)
    weld = weld.ravel()
    e = np.r_[faces[:, [0, 1]], faces[:, [1, 2]]]
    n = weld.max() + 1
    label = csgraph.connected_components(sparse.coo_matrix((np.ones(len(e)), (weld[e[:, 0]], weld[e[:, 1]])), (n, n)), False)[1][weld]
    faces = faces[np.isin(label[faces[:, 0]], list(KEEP))]
    uv = views[4][faces].astype(float).mean(1)
    h, w = robin_texture.shape[:2]
    c = robin_texture[(((1 - uv[:, 1]) % 1) * (h - 1)).astype(int), ((uv[:, 0] % 1) * (w - 1)).astype(int)].astype(int)
    swatch = np.zeros(len(faces), int)                                  # orange fur
    swatch[c.max(1) < 135] = 1                                          # brown leather
    swatch[(c.min(1) > 150)] = 2                                        # claws
    body = label[faces[:, 0]] == 2
    height = posed[faces].mean(1)[:, 1]
    swatch[body & (height > 0.17)] = SWATCHES.index(PURPLE_DARK)        # his shirt becomes the tunic
    swatch[body & (height > 0.27)] = NECK                               # inside of the scarf
    swatch[body & (height <= 0.17) & (swatch != 2)] = 0
    return faces, swatch, uv_of(views, faces), label[faces[:, 0]]


def smooth_face(v, n, faces):
    """Robin's mask is a step in the mesh that would break the mage's eyes: flatten it, in place, and renew the normals."""
    points, first, weld = np.unique(np.round(v[np.unique(faces)], 5), axis=0, return_index=True, return_inverse=True)
    index = np.zeros(len(v), int)
    index[np.unique(faces)] = weld.ravel()
    f, p = index[faces], points.copy()
    e = np.r_[f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]
    near = sparse.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (len(p),) * 2).tocsr()
    near.data[:] = 1
    near = sparse.diags(1 / np.asarray(near.sum(1)).ravel()) @ near
    # Eyes and cheeks, not the nose, the mouth nor the outline of the head.
    soft = np.clip((p[:, 1] - 0.345) / 0.02, 0, 1) * np.clip((0.44 - p[:, 1]) / 0.02, 0, 1) * np.clip((np.abs(p[:, 0]) - 0.012) / 0.012, 0, 1) \
        * np.clip((0.105 - np.abs(p[:, 0])) / 0.02, 0, 1) * (p[:, 2] > 0)
    for _ in range(14):
        p += (near @ p - p) * 0.5 * soft[:, None] * np.array([0.25, 0.25, 1])
    face_n = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    mean = np.zeros_like(p)
    for k in range(3):
        np.add.at(mean, f[:, k], face_n)
    mean /= np.linalg.norm(mean, axis=1, keepdims=True) + 1e-12
    used = np.unique(faces)
    if (mean[index[used]] * n[used]).sum() < 0:
        mean = -mean
    amount = soft[index[used]][:, None]
    v[used] += p[index[used]] - points[index[used]]
    n[used] = n[used] * (1 - amount) + mean[index[used]] * amount
    n[used] /= np.linalg.norm(n[used], axis=1, keepdims=True) + 1e-12


def uv_of(views, faces):
    return views[4][faces].astype(float)


def clean_picture():
    """The picture with the background of each view replaced by the nearest colour of the figure."""
    im = np.asarray(Image.open(PICTURE).convert('RGB'))
    out = im.copy()
    wide = im.shape[1] // 4
    for k in range(4):
        view = im[:, k * wide:(k + 1) * wide].astype(int)
        back = np.median(np.r_[view[30:90, 30:-30].reshape(-1, 3), view[-60:-20, 30:300].reshape(-1, 3)], 0)
        figure = ndimage.binary_closing(np.abs(view - back).max(2) > 14, iterations=4)
        figure[:, :12] = figure[:, -36:] = figure[:9] = False      # seams between the views
        label, n = ndimage.label(ndimage.binary_opening(figure, iterations=2))
        core = ndimage.binary_erosion(label == 1 + np.argmax(ndimage.sum(figure, label, range(1, n + 1))), iterations=5)
        near = ndimage.distance_transform_edt(~core, return_distances=False, return_indices=True)
        out[:, k * wide:(k + 1) * wide] = view[near[0], near[1]]
    return out


def seen(v, faces, view):
    """Share of the pixels of each face that no other face hides in that view."""
    x, y, z = project(v, view)
    x = x - VIEWS[view] + 250
    depth, shares = np.full((640, 500), -1e9), np.zeros(len(faces))
    cells = []
    for a, b, c in faces:
        x0, x1 = int(max(0, math.floor(min(x[a], x[b], x[c])))), int(min(499, math.ceil(max(x[a], x[b], x[c]))))
        y0, y1 = int(max(0, math.floor(min(y[a], y[b], y[c])))), int(min(639, math.ceil(max(y[a], y[b], y[c]))))
        area = (x[b] - x[a]) * (y[c] - y[a]) - (x[c] - x[a]) * (y[b] - y[a])
        if x1 < x0 or y1 < y0 or abs(area) < 1e-6:
            cells.append(None)
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        w1 = ((gx - x[a]) * (y[c] - y[a]) - (x[c] - x[a]) * (gy - y[a])) / area
        w2 = ((x[b] - x[a]) * (gy - y[a]) - (gx - x[a]) * (y[b] - y[a])) / area
        ok = (w1 >= -0.02) & (w2 >= -0.02) & (w1 + w2 <= 1.02)
        if not ok.any():  # smaller than a pixel: judge by its middle
            gx, gy = np.array([[int(round((x[a] + x[b] + x[c]) / 3))]]).clip(0, 499), np.array([[int(round((y[a] + y[b] + y[c]) / 3))]]).clip(0, 639)
            d, yy, xx = np.array([(z[a] + z[b] + z[c]) / 3]), gy[0], gx[0]
        else:
            d, yy, xx = ((1 - w1 - w2) * z[a] + w1 * z[b] + w2 * z[c])[ok], gy[ok], gx[ok]
        depth[yy, xx] = np.maximum(depth[yy, xx], d)
        cells.append((yy, xx, d))
    for n, cell in enumerate(cells):
        if cell:
            shares[n] = (cell[2] >= depth[cell[0], cell[1]] - 0.006).mean()
    return shares


def build(apk):
    env, obj, tree, views, binds, hashes = base.retarget(apk)
    world = base.host_paths(apk)
    path_of = {base.crc(p): p for p in world}
    bones = [path_of[h] for h in hashes]
    short = {p.split('/')[-1].replace('Bip001 ', ''): n for n, p in enumerate(bones)}
    skin = np.array([world[p] @ b for p, b in zip(bones, binds)])
    robin_texture = np.asarray(base.load(apk, base.COLOR)[1].read().image.convert('RGB'))
    w0, j0 = views[12].astype(float), views[13].astype(int)
    move = np.einsum('nk,nkij->nij', w0, skin[j0])
    posed = np.einsum('nij,nj->ni', move, np.c_[views[0].astype(float), np.ones(len(views[0]))])[:, :3]
    faces, swatch, robin_uv, robin_part = robin_body(views, tree, posed, robin_texture)
    posed_n = np.einsum('nij,nj->ni', move[:, :3, :3], views[1].astype(float))
    posed_n /= np.linalg.norm(posed_n, axis=1, keepdims=True) + 1e-12
    smooth_face(posed, posed_n, faces[robin_part == HEAD])

    # The body tells which order of the corners looks outwards in this game.
    cross = np.cross(posed[faces[:, 1]] - posed[faces[:, 0]], posed[faces[:, 2]] - posed[faces[:, 0]])
    sign = np.sign((cross * posed_n[faces].mean(1)).sum())
    V, N, W, J, F, S, own = [posed], [posed_n], [w0], [j0], [faces], [swatch], [np.zeros(len(faces), int)]
    at = len(posed)
    for index, part in enumerate(parts(), 1):
        f = part.f
        p = part.p
        if part.flat:
            p, f = p[f].reshape(-1, 3), np.arange(3 * len(f)).reshape(-1, 3)
        v = place(p)
        f = turn_out(part, v, f, sign)
        if part.weigh == 'tail':
            near = np.argmin(((posed[:, None, :] - v.mean(0)) ** 2).sum(-1)[:, 0])
            w, j = np.repeat(w0[near:near + 1], len(v), 0), np.repeat(j0[near:near + 1], len(v), 0)
        else:
            table = part.weigh(p)
            w, j = np.zeros((len(v), 4)), np.zeros((len(v), 4), int)
            for k, (bone, amount) in enumerate(table.items()):
                w[:, k], j[:, k] = amount, short[bone]
        V.append(v); N.append(normals(v, f, part.flat) * sign); W.append(w); J.append(j); F.append(f + at)
        S.append(np.full(len(f), SWATCHES.index(part.swatch) if part.swatch in SWATCHES else add_swatch(part.swatch)))
        own.append(np.full(len(f), index))
        at += len(v)
    V, N, W, J, F, S, own = map(np.concatenate, (V, N, W, J, F, S, own))

    facing = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]) * sign
    outward = facing / (np.linalg.norm(facing, axis=1, keepdims=True) + 1e-12)

    # Which view paints each face.
    share = np.stack([seen(V, F, k) for k in range(4)], 1)
    look = outward @ DIRS.T
    # The eyes and the mouth are drawn in the front view: keep the whole face in it.
    middle = V[F].mean(1)
    is_face = (own == 0) & (np.abs(middle[:, 0]) < 0.075) & (middle[:, 1] > 0.33) & (middle[:, 1] < 0.42) & (middle[:, 2] > 0.02)
    look[is_face & (look[:, 0] > 0.15), 0] += 1
    view = np.full(len(F), -1)
    for least_share, least_look in ((0.5, 0.1), (0.2, 0.1), (0.2, -0.3)):  # good views first
        score = np.where((share > least_share) & (look > least_look), look, -9)
        view = np.where((view < 0) & (score.max(1) > -9), score.argmax(1), view)
    view = agree(V, F, own, view, share, look)
    inside = np.isin(own, [i for i, p in enumerate(parts(), 1) if 'inside' in p.name or 'under' in p.name or p.swatch == SILVER])
    view[inside] = -1
    return dict(env=env, obj=obj, tree=tree, binds=binds, hashes=hashes, skin=skin, world=world, V=V, N=N, W=W, J=J, F=F, S=S, own=own, view=view, robin_uv=robin_uv, robin_part=robin_part, robin_texture=robin_texture, sign=sign, inside=inside, share=share)


def turn_out(part, v, f, sign):
    """Order of the corners so that each face looks away from the part (towards it, for linings)."""
    n = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]) * sign
    c = v[f].mean(1)
    if part.name in ('brim', 'brim under'):
        away = np.tile([0.0, 1.0, 0.0], (len(f), 1))
    elif part.name in CLOTH:
        away = c - place([0, 0, 92])
        away[:, 1] = 0
    else:
        away = c - v.mean(0)
    if part.name in ('brim under', 'cape inside', 'skirt inside'):
        away = -away
    dot = (n * away).sum(1)
    wrong = dot < 0 if part.flat and part.name != 'feather' else np.full(len(f), dot.sum() < 0)
    if part.name == 'feather':
        wrong = np.full(len(f), (n[:, 2].sum() > 0) != (part.p[0, 2] > 110))
    f = f.copy()
    f[wrong] = f[wrong][:, ::-1]
    return f


def agree(v, f, own, view, share, look):
    """Neighbours taking their colour from different views leave stripes: let each face follow the ones around it."""
    _, weld = np.unique(np.c_[np.round(v, 4)], axis=0, return_inverse=True)
    corners = weld.ravel()[f]
    owner, pairs = {}, []
    for n, tri in enumerate(corners):
        for k in range(3):
            edge = (min(tri[k], tri[k - 1]), max(tri[k], tri[k - 1]))
            for other in owner.setdefault(edge, []):
                if own[other] == own[n]:
                    pairs.append((n, other))
            owner[edge].append(n)
    pairs = np.array(pairs)
    allowed = (share > 0.3) & (look > 0.05)
    for _ in range(12):
        votes = np.zeros((len(f), 4))
        for a, b in ((0, 1), (1, 0)):
            ok = view[pairs[:, b]] >= 0
            np.add.at(votes, (pairs[ok, a], view[pairs[ok, b]]), 1)
        score = np.where(allowed, look + 0.45 * votes, -9)
        view = np.where(score.max(1) > -9, score.argmax(1), view)
    return view


def add_swatch(colour):
    SWATCHES.append(colour)
    return len(SWATCHES) - 1


def lift(image):
    """Lighter darks: with the game's own shading on top, black fur turned into a blot on the track."""
    c = np.asarray(image).astype(float) / 255
    light = c.max(2, keepdims=True)
    raised = 0.13 + 0.87 * light ** 0.8
    out = c * raised / np.maximum(light, 0.02)
    out += np.clip(0.25 - light, 0, 1) * np.array([0.10, 0.05, 0.28])  # the darkest parts lean to violet
    return Image.fromarray((out.clip(0, 1) * 255).astype(np.uint8))


AXES = np.array([[0, 0, 1], [-1, 0, 0], [0, 0, -1], [1, 0, 0], [0, 1, 0], [0, -1, 0]], float)  # sides a chart may be seen from
DEBUG = False
GAP = 3          # empty pixels around each chart
HEAD = 4         # part of Robin that is the head
FINE = 2         # pixels of the depth pictures for each pixel of the first picture


def charts(m):
    """Cut the surface in pieces that lie flat: {face: chart}, and the flat place of each corner in picture pixels."""
    V, F, own = m['V'], m['F'], m['own']
    n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]) * m['sign']
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
    _, weld = np.unique(np.round(V, 4), axis=0, return_inverse=True)
    corners, owner, pairs = weld.ravel()[F], {}, []
    for k, tri in enumerate(corners):
        for c in range(3):
            edge = (min(tri[c], tri[c - 1]), max(tri[c], tri[c - 1]))
            pairs += [(k, o) for o in owner.setdefault(edge, []) if own[o] == own[k]]
            owner[edge].append(k)
    pairs = np.array(pairs)
    look = n @ AXES.T
    axis = look.argmax(1)
    for _ in range(10):  # follow the neighbours: fewer and larger pieces
        votes = np.zeros((len(F), 6))
        for a, b in ((0, 1), (1, 0)):
            np.add.at(votes, (pairs[:, a], axis[pairs[:, b]]), 1)
        axis = np.where(look > 0.35, look + 0.3 * votes, -9).argmax(1)
    flat = np.zeros((len(F), 3, 2))
    for a, (u, s, w) in enumerate(((0, 1, 1), (2, 1, 1), (0, -1, 1), (2, -1, 1), (0, 1, 2), (0, 1, 2))):
        pick = axis == a
        flat[pick, :, 0] = V[F[pick]][..., u] * s * SCALE
        flat[pick, :, 1] = -V[F[pick]][..., w] * SCALE * (-1 if a == 5 else 1)
    same = axis[pairs[:, 0]] == axis[pairs[:, 1]]
    a, b = pairs[same].T
    chart = csgraph.connected_components(sparse.coo_matrix((np.ones(len(a)), (a, b)), (len(F),) * 2), False)[1]
    # Pieces that fold over themselves: the faces that share a place with another one leave the chart.
    for c in np.unique(chart):
        faces = np.flatnonzero(chart == c)
        if len(faces) < 3:
            continue
        low = flat[faces].min((0, 1))
        size = np.ceil(flat[faces].max((0, 1)) - low).astype(int) + 2
        taken = np.zeros(size[::-1], int)
        for f in faces[np.argsort(-np.abs(look[faces, axis[faces]]))]:
            yy, xx, _ = inside_pixels(flat[f] - low, taken.shape, 0.12)
            if len(yy) and (taken[yy, xx] > 0).mean() > 0.3:
                chart[f] = chart.max() + 1
            else:
                taken[yy, xx] = 1
    return np.unique(chart, return_inverse=True)[1], flat


def inside_pixels(tri, shape, margin=0.0):
    """Pixels whose middle is in a triangle, and their share of each corner. margin > 0 leaves the edges out."""
    x, y = tri[:, 0], tri[:, 1]
    x0, x1 = max(0, math.floor(x.min() - 1)), min(shape[1] - 1, math.ceil(x.max() + 1))
    y0, y1 = max(0, math.floor(y.min() - 1)), min(shape[0] - 1, math.ceil(y.max() + 1))
    area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
    none = np.zeros(0, int)
    if x1 < x0 or y1 < y0 or abs(area) < 1e-9:
        return none, none, np.zeros((0, 3))
    gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
    b = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / area
    c = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / area
    ok = (b >= margin) & (c >= margin) & (b + c <= 1 - margin)
    return gy[ok], gx[ok], np.stack([1 - b - c, b, c], -1)[ok]


def lay_out(chart, flat, worth):
    """Place the charts in the atlas, as large as they fit. worth: how much each one matters (1 is normal).
    Returns the pixel of each corner and the scale."""
    count = chart.max() + 1
    low, high = np.full((count, 2), 9e9), np.full((count, 2), -9e9)
    for k in range(3):
        np.minimum.at(low, chart, flat[:, k])
        np.maximum.at(high, chart, flat[:, k])
    size = (high - low) * worth[:, None]
    turned = size[:, 1] > size[:, 0]
    wide, tall = np.where(turned, size[:, 1], size[:, 0]), np.where(turned, size[:, 0], size[:, 1])
    order = np.argsort(-tall)

    def fit(scale):  # each piece goes where the top of the pile stays lowest
        top, place = np.zeros(ATLAS, int), np.zeros((count, 2))
        for c in order:
            w, h = math.ceil(wide[c] * scale) + 2 * GAP + 1, math.ceil(tall[c] * scale) + 2 * GAP + 1
            if w > ATLAS:
                return None
            under = ndimage.maximum_filter1d(top, w, origin=-(w // 2), mode='constant', cval=10 ** 6)[:ATLAS - w + 1]
            x = int(under.argmin())
            if under[x] + h > ATLAS:
                return None
            place[c], top[x:x + w] = (x + GAP, under[x] + GAP), under[x] + h
        return place
    least, most = 0.5, 4.0
    for _ in range(12):
        middle = (least + most) / 2
        least, most = (middle, most) if fit(middle) is not None else (least, middle)
    place = fit(least)
    p = (flat - low[chart][:, None]) * least * worth[chart][:, None, None]
    p = np.where(turned[chart][:, None, None], p[..., ::-1], p)
    return p + place[chart][:, None], least


def depths(V, F):
    """How near the closest surface is, for each pixel of each view."""
    out = []
    for k in range(4):
        x, y, z = project(V, k)
        flat = np.stack([(x - VIEWS[k] + 250) * FINE, y * FINE], -1)
        depth = np.full((640 * FINE, 500 * FINE), -9.0)
        for f in F:
            yy, xx, w = inside_pixels(flat[f], depth.shape, -0.01)
            depth[yy, xx] = np.maximum(depth[yy, xx], w @ z[f])
        out.append(depth)
    return out


def paint(m):
    """The atlas and the UV of each corner. Every pixel asks where it is on the body and mixes the views that see it,
    so nothing changes at the edge of a triangle."""
    V, F, N, own = m['V'], m['F'], m['N'], m['own']
    chart, flat = charts(m)
    # The face gets more pixels; what has one plain colour, or no view sees, gets few.
    middle = V[F].mean(1)
    head = (own == 0) & (np.r_[m['robin_part'], np.full(len(F) - len(m['robin_part']), -1)] == HEAD)
    worth = np.where(m['inside'], 0.12, np.where(m['share'].max(1) < 0.02, 0.45, np.where(head & (middle[:, 1] < 0.43) & (middle[:, 2] > 0.0), 1.45, 1.0)))
    worth = np.bincount(chart, worth) / np.bincount(chart)
    corner, scale = lay_out(chart, flat, worth)
    print('%d charts, %.2f pixels for each one of the first picture (the drawing has %d)' % (chart.max() + 1, scale, ZOOM))
    face, share = np.full((ATLAS, ATLAS), -1), np.zeros((ATLAS, ATLAS, 3))
    for f in range(len(F)):
        yy, xx, w = inside_pixels(corner[f], face.shape, -0.02)
        face[yy, xx], share[yy, xx] = f, w
    used = face >= 0
    f, w = face[used], share[used]
    point = np.einsum('nk,nkj->nj', w, V[F[f]])
    normal = np.einsum('nk,nkj->nj', w, N[F[f]])
    normal /= np.linalg.norm(normal, axis=1, keepdims=True) + 1e-12

    SKIRT = [i for i, p in enumerate(parts(), 1) if p.name.startswith('skirt')]
    picture = clean_picture().astype(float)
    colour, weight = np.zeros((4, len(f), 3)), np.zeros((4, len(f)))
    for k, depth in enumerate(depths(V, F)):
        x, y, z = project(point, k)
        at = [(y * ZOOM).clip(0, picture.shape[0] - 1), (x * ZOOM).clip(k * 500 * ZOOM, (k + 1) * 500 * ZOOM - 1)]
        for c in range(3):
            colour[k, :, c] = ndimage.map_coordinates(picture[..., c], at, order=1)
        dy, dx = (y * FINE).round().astype(int).clip(0, 640 * FINE - 1), ((x - VIEWS[k] + 250) * FINE).round().astype(int).clip(0, 500 * FINE - 1)
        # What covers the neighbourhood: the drawing is a few pixels off, and more under the arms of the side views.
        near = ndimage.maximum_filter(depth, 5 * FINE)
        wide_near = ndimage.maximum_filter(depth, 23 * FINE)[dy, dx] if k % 2 else near[dy, dx]
        skirt = np.isin(own[f], SKIRT)
        weight[k] = (z > depth[dy, dx] - 0.006) * (z > near[dy, dx] - 0.045) * (~skirt | (z > wide_near - 0.045)) * np.clip((normal @ DIRS[k] - 0.12) / 0.88, 0, 1)
    # Small round things: the front drawing goes all around them.
    small = np.isin(own[f], [i for i, p in enumerate(parts(), 1) if p.name in ('potion', 'cork', 'buckle')])
    weight[0] = np.where(small, 1, weight[0])
    weight[1:, small] = 0
    body = own[f] == 0
    part = np.full(len(f), -1)
    part[body] = m['robin_part'][f[body]]
    # The eyes and the mouth are drawn in the front view: the middle of the face takes only that one.
    face_area = (part == HEAD) * np.clip((0.095 - np.abs(point[:, 0])) / 0.02, 0, 1) * (point[:, 2] > 0.02) * (weight[0] > 0)
    weight[1:] *= 1 - face_area
    weight = weight ** 5  # a short passage: the four drawings do not agree in every line

    # Claws: Robin's own painting knows where they are.
    h, wide = m['robin_texture'].shape[:2]
    ruv = np.einsum('nk,nkj->nj', w[body], m['robin_uv'][f[body]])
    his = m['robin_texture'][(((1 - ruv[:, 1]) % 1) * (h - 1)).astype(int), ((ruv[:, 0] % 1) * (wide - 1)).astype(int)].astype(float)
    claw = np.zeros(len(f), bool)
    claw[body] = (his.min(1) > 150) & (np.abs(point[body, 0]) > 0.085) & (point[body, 1] > 0.022) & (part[body] != HEAD)  # hands only: his toes and tail are pale too
    limb = body & (part != HEAD) & ~claw & (np.abs(point[:, 0]) > 0.085)
    pale = (colour.min(2) > 118) & (colour.max(2) - colour.min(2) < 60)
    weight[pale & limb] = 0

    if DEBUG:
        colour[:] = np.array([[255, 60, 60], [60, 255, 60], [255, 255, 60], [60, 60, 255]], float)[:, None]
    total = weight.sum(0)
    result = (colour * weight[..., None]).sum(0) / np.maximum(total, 1e-9)[:, None]
    plain = m['inside'][f]
    known = (total > 1e-6) & ~claw & ~plain
    tone = m['S'][f].copy()
    tone[body & (tone == 2) & ((np.abs(point[:, 0]) < 0.085) | (point[:, 1] < 0.022))] = 0  # his pale toes are fur here
    swatch = np.array(SWATCHES, float)[tone]
    result[plain] = swatch[plain]
    light = np.zeros(len(f))
    light[body] = his.mean(1)
    result[claw] = np.array(CLAW) * (light[claw] / 215).clip(0.55, 1.08)[:, None]
    # What no view sees takes the colour of the nearest seen place of the same thing.
    kind = own[f] * 100 + tone
    for value in np.unique(kind[~known & ~claw & ~plain]):
        want, have = (kind == value) & ~known & ~claw & ~plain, (kind == value) & known
        if have.sum() < 200:
            result[want] = swatch[want]
            continue
        far, near = cKDTree(point[have]).query(point[want], k=12)
        near_colour = result[have][near]
        g = 1 / (far + 1e-3)
        mix = np.exp(-far[:, 0] / (0.004 if value // 100 in SKIRT else 0.02))[:, None]  # far from any seen place: the plain colour
        result[want] = (near_colour * g[..., None]).sum(1) / g.sum(1)[:, None] * mix + swatch[want] * (1 - mix)

    atlas = np.zeros((ATLAS, ATLAS, 3))
    atlas[used] = result
    back = ndimage.distance_transform_edt(~used, return_distances=False, return_indices=True)
    atlas = atlas[back[0], back[1]]
    uv = (corner + 0.5) / ATLAS
    uv[..., 1] = 1 - uv[..., 1]
    return lift(Image.fromarray(atlas.clip(0, 255).astype(np.uint8))), uv


def pack(m, uv):
    """Final vertices: one for each (vertex, UV), back in the bind space the game skins from."""
    key = np.c_[m['F'].reshape(-1, 1), np.round(uv.reshape(-1, 2) * 32768)].astype(int)
    unique, first, back = np.unique(key, axis=0, return_index=True, return_inverse=True)
    source, uvs = unique[:, 0], uv.reshape(-1, 2)[first]
    w, j = m['W'][source], m['J'][source]
    w = w / w.sum(1, keepdims=True)
    order = np.argsort(-w, axis=1)
    w, j = np.take_along_axis(w, order, 1), np.take_along_axis(j, order, 1)
    j[w == 0] = 0
    move = np.einsum('nk,nkij->nij', w, m['skin'][j])
    pos = np.einsum('nij,nj->ni', np.linalg.inv(move), np.c_[m['V'][source], np.ones(len(source))])[:, :3]
    nor = np.einsum('nji,nj->ni', move[:, :3, :3], m['N'][source])
    nor /= np.linalg.norm(nor, axis=1, keepdims=True) + 1e-12
    return pos, nor, uvs, w, j, back.ravel().reshape(-1, 3)


def fill(m, pos, nor, uvs, w, j, faces):
    """Write the arrays into the mesh tree, keeping the vertex layout Robin's mesh has."""
    tree, count = m['tree'], len(pos)
    if count > 65535:
        raise SystemExit('too many vertices')
    vd = tree['m_VertexData']
    size = {0: 4, 1: 2, 10: 4}
    stride, start, total = {}, {}, 0
    for c in vd['m_Channels']:
        d = c['dimension'] & 15
        if d:
            stride[c['stream']] = max(stride.get(c['stream'], 0), c['offset'] + d * size[c['format']])
    for s in sorted(stride):
        stride[s] = (stride[s] + 3) & ~3
        start[s] = total
        total = (total + stride[s] * count + 15) & ~15
    vd['m_VertexCount'], vd['m_DataSize'] = count, bytes(total)
    raw, views = base.channels(tree)
    if set(views) != {0, 1, 4, 12, 13}:
        raise SystemExit('unexpected vertex channels: %s' % sorted(views))
    views[0][:], views[1][:], views[4][:], views[12][:], views[13][:] = pos, nor, uvs, w, j
    vd['m_DataSize'] = bytes(raw)
    tree['m_IndexBuffer'] = list(faces.astype('<u2').tobytes()) if isinstance(tree['m_IndexBuffer'], list) else faces.astype('<u2').tobytes()
    lo, hi = pos.min(0), pos.max(0)
    bounds = {'m_Center': dict(zip('xyz', map(float, (lo + hi) / 2))), 'm_Extent': dict(zip('xyz', map(float, (hi - lo) / 2)))}
    if len(tree['m_SubMeshes']) != 1:
        raise SystemExit('unexpected submeshes')
    tree['m_SubMeshes'][0].update(firstByte=0, indexCount=faces.size, baseVertex=0, firstVertex=0, vertexCount=count, localAABB=bounds)
    tree['m_LocalAABB'] = bounds
    boxes = []
    for n, b in enumerate(m['binds']):
        used = ((j == n) & (w > 0)).any(axis=1)
        local = (np.c_[pos[used], np.ones(used.sum())] @ b.T)[:, :3] if used.any() else None
        a, z = (local.min(0), local.max(0)) if used.any() else (np.full(3, np.inf), np.full(3, -np.inf))
        boxes.append({'m_Min': dict(zip('xyz', map(float, a))), 'm_Max': dict(zip('xyz', map(float, z)))})
    tree['m_BonesAABB'] = boxes
    tree['m_Name'] = 'mage_mesh'
    return views


def light_map(apk):
    """Neutral light map: the most common value of Robin's, since that one follows another drawing."""
    im = np.asarray(base.load(apk, base.LIGHT)[1].read().image.convert('RGB')).reshape(-1, 3)
    values, counts = np.unique(im // 4, axis=0, return_counts=True)
    top = np.argsort(-counts)[:6]
    print('light map values', [(tuple(int(x) * 4 for x in values[t]), round(counts[t] / len(im), 3)) for t in top])
    return Image.new('RGB', (64, 64), tuple(int(x) * 4 for x in values[top[0]]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', type=pathlib.Path, default=REPO / 'offline' / 'assets' / 'ui')
    ap.add_argument('--preview', type=pathlib.Path)
    a = ap.parse_args()
    apk_path = REPO / json.loads((REPO / 'config' / 'local.json').read_text(encoding='utf-8-sig'))['originalApk']
    if hashlib.sha256(apk_path.read_bytes()).hexdigest() != base.APK_SHA256:
        raise SystemExit('unexpected APK')
    apk = zipfile.ZipFile(apk_path)
    m = build(apk)
    atlas, uv = paint(m)
    arrays = pack(m, uv)
    views = fill(m, *arrays)
    a.out.mkdir(parents=True, exist_ok=True)
    atlas.save(a.out / 'mage_color.jpg', quality=93, subsampling=0, optimize=True)
    if (a.out / 'mage_color.jpg').stat().st_size > 3 * 1024 * 1024:
        raise SystemExit('mage_color.jpg is over the 3 MB the game loader takes')
    light_map(apk).save(a.out / 'mage_light.png')
    base.write_bundle(m['env'], m['obj'], m['tree'], a.out / 'mage_model.bundle', 'mage')
    back = next(iter(UnityPy.load(str(a.out / 'mage_model.bundle')).container.values())).read_typetree()
    assert back['m_Name'] == 'mage_mesh' and back['m_VertexData']['m_VertexCount'] == len(arrays[0])
    print('vertices %d, triangles %d, painted by view %s' % (len(arrays[0]), len(arrays[5]), np.bincount(m['view'] + 1, minlength=5).tolist()))
    if a.preview:
        base.preview(a.preview, a.out / 'mage_color.jpg', views, m['binds'], m['hashes'], m['tree'], m['world'], centre=(0, MID_YW, MID_ZW), scale=739.5)


if __name__ == '__main__':
    main()
