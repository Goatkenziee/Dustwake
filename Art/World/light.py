#!/usr/bin/env python3
"""Packs the finished light of the building (cecilia.sh light) for the game.

  python3 Art/World/light.py

Reads Saved/World/light/<Room>.{l16,air,ball} and Saved/World/cecilia.json, writes
  Saved/World/light/out/Light.png   the light maps of all rooms side by side
  Saved/World/light/out/Air.png     the light at points in the air of every room: layers side by side, four parts one below the other
  Saved/World/light/out/Ball.png    what mirror balls in the rooms show, from sharp to dull
  Saved/World/light/out/rooms.json  where in the pictures each room lies: the numbers the level gives to every wall and every piece (Shaders/light*.hlsl)
  Content/Light/Cecilia.dwl         the light in the air once more, for the game itself (RoomLight.cpp): people, guns, the exposure of the eye
and, for the browser preview (Bench/web), coarser light maps and points in Saved/World/web.
"""
import json
import math
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
SRC, OUT, WEB = ROOT / 'Saved/World/light', ROOT / 'Saved/World/light/out', ROOT / 'Saved/World/web'
TOP = 1501.
CELL, ROW = (200, 132), 10
LEVEL = ((1, 1, 128), (131, 1, 64), (131, 67, 32), (165, 67, 16), (165, 85, 16))
Image.MAX_IMAGE_PIXELS = None


def code(v):
    return np.log2(1 + np.maximum(v, 0) * 50) / math.log2(TOP)


def grain(shape):
    """A regular pattern between -.5 and .5: rounding with it leaves no steps in soft gradients."""
    y, x = np.indices(shape)
    return np.mod(52.9829189 * np.mod(.06711056 * x + .00583715 * y, 1), 1) - .5


def read_air(name):
    b = (SRC / f'{name}.air').read_bytes()
    n, box = struct.unpack_from('<3i', b), struct.unpack_from('<6f', b, 12)
    v = np.frombuffer(b, '<f4', offset=36).reshape(n[2], n[1], n[0], 4, 3)
    return n, box, v


def parts(v):
    """All-round light, and the three directions as a share of it: 0..1 each."""
    a = np.maximum(v[..., 0, :], 1e-5)
    return np.concatenate([np.clip(code(v[..., 0, :]), 0, 1)] + [np.clip(v[..., k, :] / a / 4 + .5, 0, 1) for k in (1, 2, 3)], -1)


def octa(d):
    d = d / np.abs(d).sum(-1, keepdims=True)
    o = d[..., :2].copy()
    s = np.where(d[..., :2] >= 0, 1., -1.)
    low = d[..., 2] < 0
    o[low] = ((1 - np.abs(d[..., 1::-1])) * s)[low]
    return o * .5 + .5


def fold(n):
    """The direction of every pixel of an n x n square."""
    u = (np.arange(n) + .5) / n * 2 - 1
    x, y = np.meshgrid(u, u)
    z = 1 - np.abs(x) - np.abs(y)
    sx, sy = np.where(x >= 0, 1., -1.), np.where(y >= 0, 1., -1.)
    d = np.stack([np.where(z < 0, (1 - np.abs(y)) * sx, x), np.where(z < 0, (1 - np.abs(x)) * sy, y), z], -1)
    return d / np.linalg.norm(d, axis=-1, keepdims=True)


def area(n):
    """The share of the sphere that every pixel covers."""
    d = fold(n)
    return np.abs(d).sum(-1) ** 3


DIRS = {n: fold(n).reshape(-1, 3) for n in (128, 64, 32, 16)}
AREA = {n: area(n).reshape(-1) for n in (64, 32)}


LOBE = {}


def lobe(rough, n):
    """What every direction of the small view gives to every pixel of the dull one (GGX, seen head on). The same for all balls."""
    if (rough, n) not in LOBE:
        src = 64 if rough < .6 else 32
        a2 = max(rough * rough, .02) ** 2
        c = np.clip(DIRS[n] @ DIRS[src].T, -1, 1)                       # view = mirror direction, so the half vector lies half way
        w = np.where(c > 0, a2 / ((1 + c) / 2 * (a2 - 1) + 1) ** 2, 0) * np.maximum(c, 0) * AREA[src]
        LOBE[rough, n] = src, (w / w.sum(1, keepdims=True)).astype(np.float32)
    return LOBE[rough, n]


def dull(img, rough, n):
    """The same view in a rougher mirror: every direction gathers what lies in its lobe."""
    src, w = lobe(rough, n)
    k = 128 // src
    small = img.reshape(src, k, src, k, 3).mean((1, 3)).reshape(-1, 3).astype(np.float32)
    return (w @ small).reshape(n, n, 3).astype(float)


def framed(img):
    """One more pixel on every side, taken from where the folded square goes on."""
    n = len(img)
    o = np.empty((n + 2, n + 2, 3))
    o[1:-1, 1:-1] = img
    o[0, 1:-1], o[-1, 1:-1], o[1:-1, 0], o[1:-1, -1] = img[0, ::-1], img[-1, ::-1], img[::-1, 0], img[::-1, -1]
    o[0, 0], o[0, -1], o[-1, 0], o[-1, -1] = img[-1, -1], img[-1, 0], img[0, -1], img[0, 0]
    return o


def to8(v, noisy=True):
    v = v * 255
    return np.clip(np.floor(v + .5 + (grain(v.shape[:2])[..., None] * .98 if noisy else 0)), 0, 255).astype(np.uint8)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    level = json.loads((ROOT / 'Saved/World/cecilia.json').read_text('utf-8'))
    rooms = level['rooms']
    lack = [f"{r['name']}.{k}" for r in rooms for k in ('l16', 'air', 'ball') if not (SRC / f"{r['name']}.{k}").exists()]
    if lack and '--part' not in sys.argv:
        raise SystemExit(f'the light is not finished: {len(lack)} files are missing, {lack[:4]}')
    table = [dict(name=r['name'], lo=r['lo'], hi=r['hi'], open=bool(r['open'])) for r in rooms]
    # ------------------------------------------------------------------------------------------------ light maps
    size = {}
    for r in table:
        f = SRC / f"{r['name']}.l16"
        size[r['name']] = struct.unpack('<2i', open(f, 'rb').read(8))[1] if f.exists() else 32
    W, x, y, high, place = 4096, 0, 0, 0, {}
    for n in sorted(size, key=lambda k: -size[k]):
        s = size[n] + 8
        if x + s > W:
            x, y, high = 0, y + high, 0
        place[n] = (x + 4, y + 4)
        x, high = x + s, max(high, s)
    H = -(-(y + high) // 64) * 64
    big = np.zeros((H, W, 3), np.uint8)
    for r in table:
        n, s = r['name'], size[r['name']]
        f = SRC / f'{n}.l16'
        v = np.frombuffer(f.read_bytes(), '<u2', offset=8).reshape(s, s, 3) / 65535. if f.exists() else np.full((s, s, 3), .3)
        x, y = place[n]
        big[y - 4:y + s + 4, x - 4:x + s + 4] = to8(np.pad(v, ((4, 4), (4, 4), (0, 0)), 'edge'))
        r['map'] = [x, y, s]
        if f.exists() and '--web' in sys.argv:
            h = s // 2
            u = (np.exp2(v * math.log2(TOP)) - 1) / 50
            u = u[:h * 2, :h * 2].reshape(h, 2, h, 2, 3).mean((1, 3))
            (WEB / f'{n}.ppm').write_bytes(b'P6\n%d %d\n255\n' % (h, h) + to8(code(u), False).tobytes())
    Image.fromarray(big).save(OUT / 'Light.png', compress_level=6)
    print(f'light maps {W} x {H}, {sum(s * s for s in size.values()) / W / H:.0%} used')
    # ------------------------------------------------------------------------------------------------ points in the air
    air = {r['name']: read_air(r['name']) for r in table}
    W, x, y, high, at = 4096, 0, 0, 0, {}
    for n in sorted(air, key=lambda k: -air[k][0][1]):
        (nx, ny, nz), _, _ = air[n]
        if nx * nz > W:
            raise SystemExit(f'{n}: {nx} x {nz} points do not fit beside each other')
        if x + nx * nz > W:
            x, y, high = 0, y + high, 0
        at[n] = (x, y)
        x, high = x + nx * nz, max(high, ny)
    PART = -(-(y + high) // 4) * 4
    AIR = W
    pic = np.zeros((PART * 4, W, 4), np.uint8)
    pic[..., 3] = 255
    blob, book = [], []
    for r in table:
        (nx, ny, nz), box, v = air[r['name']]
        q = parts(v)
        x, y = at[r['name']]
        for z in range(nz):
            for k in range(4):
                pic[k * PART + y:k * PART + y + ny, x + z * nx:x + (z + 1) * nx, :3] = to8(q[z, :, :, k * 3:k * 3 + 3], False)
        r['air'] = [x, y, nx, ny, nz]
        blob.append(to8(q.reshape(-1, 1, 12), False).tobytes())
    # Red, green, blue, and nothing in the fourth: kept without any packing, because neighbours in this picture have nothing to do with each other.
    Image.fromarray(pic).save(OUT / 'Air.png', compress_level=6)
    print(f'points in the air {W} x {PART * 4}, {sum(a[0][0] * a[0][1] * a[0][2] for a in air.values()) / W / PART:.0%} used')
    # ------------------------------------------------------------------------------------------------ mirror balls
    first, cells = 0, []
    for r in table:
        b = (SRC / f"{r['name']}.ball").read_bytes()
        N, n, axis = struct.unpack_from('<3i', b)
        o, mean = 12, 0
        for i in range(n):
            v = np.frombuffer(b, '<f4', N * N * 3, o + 12).reshape(N, N, 3).astype(float)
            o += 12 + N * N * 12
            cell = np.zeros((CELL[1], CELL[0], 3))
            for (x, y, s), rough in zip(LEVEL, (0, .25, .5, .75, 1.)):
                img = v if not rough else dull(v, rough, s)
                cell[y - 1:y + s + 1, x - 1:x + s + 1] = framed(img)
            w = np.abs(fold(N)).sum(-1) ** 3
            mean += float((v @ (.3, .6, .1) * w).sum() / w.sum()) / n
            cells.append(to8(code(cell)))
        r['ball'] = [first, -n if axis else n, round(max(mean, .02), 4)]
        first += n
    W, H = 2048, -(-first // ROW) * CELL[1]
    H = -(-H // 64) * 64
    pic = np.zeros((H, W, 3), np.uint8)
    for i, c in enumerate(cells):
        x, y = i % ROW * CELL[0], i // ROW * CELL[1]
        pic[y:y + CELL[1], x:x + CELL[0]] = c
    Image.fromarray(pic).save(OUT / 'Ball.png', compress_level=6)
    print(f'{first} mirror balls, {W} x {H}')
    # ------------------------------------------------------------------------------------------------ the table
    LW, LH = big.shape[1], big.shape[0]
    sizes = {'Light': [1 / LW, 1 / LH, 0, 0], 'Air': [1 / AIR, 1 / (PART * 4), PART, 0], 'Ball': [1 / W, 1 / H, 0, 0]}
    for r in table:
        x, y, nx, ny, nz = r['air']
        r['own'] = [x, y, nx, ny, nz, *r['map'], 0, 0, 0, 0, *r['lo'], r['ball'][0], *r['hi'], r['ball'][1], r['ball'][2], 600. if r['open'] else 0., 0, 1]
    (OUT / 'rooms.json').write_text(json.dumps({'sizes': sizes, 'rooms': table}), 'utf-8')
    out = ROOT / 'Content/Light/Cecilia.dwl'
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, 'wb') as f:
        f.write(struct.pack('<2i', 0x314C5744, len(table)))                      # DWL1
        for r in table:
            f.write(struct.pack('<3i', *r['air'][2:]) + struct.pack('<12f', *r['own'][12:24]))
        for b in blob:
            f.write(b)
    print(f'{out.relative_to(ROOT)} {out.stat().st_size / 1e6:.1f} MB')
    if '--web' in sys.argv:                                                      # the page: points every metre, as numbers
        with open(WEB / 'probes.tmp', 'wb') as f:
            f.write(struct.pack('<2i', 0x424F5250, len(table)))
            for r in table:
                (nx, ny, nz), box, v = air[r['name']]
                m = [max(2, int((r['hi'][k] - r['lo'][k] - 50) / 100 + .5) + 1) for k in range(3)]
                w = v.reshape(nz, ny, nx, 12)
                for axis, (a, b) in enumerate(zip((nz, ny, nx), m[::-1])):
                    p = np.linspace(0, a - 1, b)
                    i = np.minimum(p.astype(int), a - 2)
                    t = (p - i).reshape([-1 if k == axis else 1 for k in range(4)])
                    w = np.take(w, i, axis) * (1 - t) + np.take(w, i + 1, axis) * t
                f.write(struct.pack('<3i', *m) + struct.pack('<6f', *box) + w.astype('<f4').tobytes())
        (WEB / 'probes.tmp').replace(WEB / 'probes.bin')
        print('the browser preview has the same light now')


if __name__ == '__main__':
    main()
