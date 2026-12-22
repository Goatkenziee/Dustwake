"""Re-cut the courier jacket's two-tone seams along clean lines.

Shift/rigger.py picks a colour for each whole triangle, which left a saw-tooth
edge around the yoke, hem and front placket. This tool splits the triangles that
cross each seam, interpolating position, normal, tangent, UV and skin weights,
then assigns the colour from the side of the line the new piece is on.

Standard library only:
    python Art/Milestone1/yoke.py INPUT.dwf OUTPUT.dwf
"""
import collections
import math
import struct
import sys

HEAD, VERT, TRI = struct.Struct('<4siii'), struct.Struct('<11f8B'), struct.Struct('<4i')
SHELL, YOKE, PIPING = 0, 1, 9
WELT = .23                       # half width of the raised dark seam, cm
MAX_VERTS, MAX_TRIS = 120000, 140000


def load(path):
    data = open(path, 'rb').read()
    tag, joints, count, faces = HEAD.unpack_from(data)
    if tag != b'DWF9':
        raise SystemExit('Not a DWF9 garment: %r' % tag)
    at = HEAD.size
    names = data[at:at + joints * 32]
    at += joints * 32
    verts = [VERT.unpack_from(data, at + i * VERT.size) for i in range(count)]
    at += count * VERT.size
    tris = [TRI.unpack_from(data, at + i * TRI.size) for i in range(faces)]
    if at + faces * TRI.size != len(data):
        raise SystemExit('Garment has trailing data')
    return names, verts, tris


def save(path, names, verts, tris):
    with open(path, 'wb') as out:
        out.write(HEAD.pack(b'DWF9', len(names) // 32, len(verts), len(tris)))
        out.write(names)
        for v in verts:
            out.write(VERT.pack(*v))
        for t in tris:
            out.write(TRI.pack(*t))


def smooth(a, b, x):
    t = max(0., min(1., (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def unit(v):
    n = math.sqrt(sum(c * c for c in v)) or 1.
    return [c / n for c in v]


def split_vertex(a, b, t):
    """Interpolate two skinned vertices. Weights stay a set of four that adds to 255."""
    mix = [(1 - t) * p + t * q for p, q in zip(a[:11], b[:11])]
    weights = collections.Counter()
    for v, share in ((a, 1 - t), (b, t)):
        for joint, w in zip(v[11:15], v[15:19]):
            if w:
                weights[joint] += w * share
    best = weights.most_common(4)
    total = sum(w for _, w in best)
    exact = [w * 255 / total for _, w in best]
    whole = [int(w) for w in exact]
    for i in sorted(range(len(best)), key=lambda i: whole[i] - exact[i])[:255 - sum(whole)]:
        whole[i] += 1
    joints = [j for j, _ in best] + [0] * (4 - len(best))
    whole += [0] * (4 - len(whole))
    return tuple(mix[:3] + unit(mix[3:6]) + unit(mix[6:9]) + mix[9:11] + joints + whole)


def connected_shell(verts, tris):
    """The jacket body is the largest connected piece that carries the shell colour."""
    ids, weld = {}, []
    for v in verts:
        weld.append(ids.setdefault(tuple(round(c, 3) for c in v[:3]), len(ids)))
    parent = list(range(len(ids)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    for a, b, c, _ in tris:
        parent[find(weld[b])] = find(weld[a])
        parent[find(weld[c])] = find(weld[a])
    size = collections.Counter(find(weld[t[0]]) for t in tris if t[3] == SHELL)
    body = size.most_common(1)[0][0]
    return [find(weld[t[0]]) == body for t in tris]


# Signed distance from each seam, positive on the side that takes the yoke colour.
def yoke(v):
    return v[2] - (144.4 - 3.1 * smooth(14.5, 27.5, abs(v[0])))


def hem(v):
    return 90.85 - v[2]


def cut(verts, tris, body):
    cache = {}

    def crossing(i, j, seam, level):
        a, b = sorted((i, j), key=lambda k: verts[k][:3] + (k,))
        key = a, b, seam.__name__, level
        if key not in cache:
            p, q = seam(verts[a]) - level, seam(verts[b]) - level
            verts.append(split_vertex(verts[a], verts[b], p / (p - q)))
            cache[key] = len(verts) - 1
        return cache[key]

    def bisect(poly, seam, level):
        low, high = [], []
        for i, j in zip(poly, poly[1:] + poly[:1]):
            p, q = seam(verts[i]) - level, seam(verts[j]) - level
            if p <= 0:
                low.append(i)
            if p >= 0:
                high.append(i)
            if p * q < 0:
                k = crossing(i, j, seam, level)
                low.append(k)
                high.append(k)
        return low, high

    out, split = [], 0
    for t, inside in zip(tris, body):
        corners, slot = list(t[:3]), t[3]
        mid = [sum(verts[i][k] for i in corners) / 3 for k in range(3)]
        torso = abs(mid[0]) < 30 and (mid[2] > 137 or mid[2] < 93)
        if not inside or slot not in (SHELL, YOKE) or not torso:
            out.append(t)
            continue
        seam = yoke if mid[2] > 120 else hem
        lower, rest = bisect(corners, seam, -WELT)
        welt, upper = bisect(rest, seam, WELT) if len(rest) > 2 else ([], [])
        pieces = [(lower, SHELL), (welt, PIPING), (upper, YOKE)]
        pieces = [(p, m) for p, m in pieces if len(p) > 2]
        split += len(pieces) > 1
        for poly, m in pieces:
            for k in range(1, len(poly) - 1):
                out.append((poly[0], poly[k], poly[k + 1], m))
    return out, split


def main(source, target):
    names, verts, tris = load(source)
    before = len(verts), len(tris)
    tris, split = cut(verts, tris, connected_shell(verts, tris))
    if not split:
        raise SystemExit('No triangle crosses the seams. Is this already the re-cut jacket?')
    if len(verts) > MAX_VERTS or len(tris) > MAX_TRIS:
        raise SystemExit('Garment exceeds the limits in Draper.cpp')
    for v in verts:
        if sum(v[15:19]) != 255:
            raise SystemExit('Broken skin weights')
    save(target, names, verts, tris)
    print('split %d triangles | vertices %d -> %d | triangles %d -> %d'
          % (split, before[0], len(verts), before[1], len(tris)))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
