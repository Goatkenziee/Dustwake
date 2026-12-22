"""Small polygon builder shared by the kit generators. Pure Python, so shapes can be previewed without Unreal.

Units are centimetres, Z up, left handed as in Unreal. Every face owns its corners, which keeps edges hard.
A colour is (r, g, b) in linear albedo. Very dark colours are treated as glass or open rooms by the material.
"""
import math
import random


def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, k): return (a[0] * k, a[1] * k, a[2] * k)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def mix(a, b, t): return tuple(x + (y - x) * t for x, y in zip(a, b))


def unit(a):
    n = math.sqrt(dot(a, a)) or 1.
    return (a[0] / n, a[1] / n, a[2] / n)


def shade(c, k): return (c[0] * k, c[1] * k, c[2] * k)


class Solid:
    def __init__(self):
        self.p, self.n, self.c, self.t = [], [], [], []

    def poly(self, pts, col, n=None, smooth=None):
        """Convex polygon. n is the side that faces out; the winding is worked out from it."""
        i = len(self.p)
        g = cross(sub(pts[2], pts[0]), sub(pts[1], pts[0]))
        if n is None:
            n = unit(g)
        flip = dot(g, n) < 0
        for k, q in enumerate(pts):
            self.p.append(q)
            self.n.append(smooth[k] if smooth else n)
            self.c.append(col)
        for k in range(1, len(pts) - 1):
            self.t.append((i, i + k + 1, i + k) if flip else (i, i + k, i + k + 1))

    def box(self, lo, hi, col, skip=''):
        x, y, z = lo
        X, Y, Z = hi
        for tag, n, q in (('x', (-1, 0, 0), ((x, y, z), (x, Y, z), (x, Y, Z), (x, y, Z))), ('X', (1, 0, 0), ((X, y, z), (X, Y, z), (X, Y, Z), (X, y, Z))),
                          ('y', (0, -1, 0), ((x, y, z), (X, y, z), (X, y, Z), (x, y, Z))), ('Y', (0, 1, 0), ((x, Y, z), (X, Y, z), (X, Y, Z), (x, Y, Z))),
                          ('z', (0, 0, -1), ((x, y, z), (X, y, z), (X, Y, z), (x, Y, z))), ('Z', (0, 0, 1), ((x, y, Z), (X, y, Z), (X, Y, Z), (x, Y, Z)))):
            if tag not in skip:
                self.poly(q, col, n)

    def slab(self, corners, depth, col, under=None):
        """Quad plate from its top corners, any slope."""
        top = list(corners)
        low = [(a[0], a[1], a[2] - depth) for a in top]
        mid = mul(add(add(top[0], top[1]), add(top[2], top[3])), .25)
        self.poly(top, col, (0, 0, 1))
        self.poly(low, under or shade(col, .8), (0, 0, -1))
        for k in range(4):
            a, b, c, d = top[k], top[(k + 1) % 4], low[(k + 1) % 4], low[k]
            self.poly((a, b, c, d), col, unit(sub(mul(add(a, b), .5), mid)))

    def beam(self, a, b, w, h, col, ends=True):
        """Bar from a to b, w wide and h deep."""
        z = unit(sub(b, a))
        x = unit(cross((0, 0, 1) if abs(z[2]) < .95 else (1, 0, 0), z))
        y = cross(z, x)
        X, Y = mul(x, w * .5), mul(y, h * .5)
        ring = [add(X, Y), sub(X, Y), sub(mul(X, -1), Y), sub(Y, X)]
        A, B = [add(a, r) for r in ring], [add(b, r) for r in ring]
        for k in range(4):
            j = (k + 1) % 4
            self.poly((A[k], A[j], B[j], B[k]), col, unit(add(ring[k], ring[j])))
        if ends:
            self.poly(A, col, mul(z, -1))
            self.poly(B, col, z)

    def tube(self, a, b, ra, rb, sides, col, caps=True):
        z = unit(sub(b, a))
        x = unit(cross((0, 0, 1) if abs(z[2]) < .95 else (1, 0, 0), z))
        y = cross(z, x)
        dirs = [add(mul(x, math.cos(2 * math.pi * k / sides)), mul(y, math.sin(2 * math.pi * k / sides))) for k in range(sides)]
        A, B = [add(a, mul(d, ra)) for d in dirs], [add(b, mul(d, rb)) for d in dirs]
        for k in range(sides):
            j = (k + 1) % sides
            self.poly((A[k], A[j], B[j], B[k]), col, unit(add(dirs[k], dirs[j])), (dirs[k], dirs[j], dirs[j], dirs[k]))
        if caps:
            self.poly(A, col, mul(z, -1))
            self.poly(B, col, z)

    def chunk(self, at, size, col, rng, cuts=7, face=None):
        """Broken block: a box trimmed by random planes, then turned."""
        s = [k * .5 for k in size]
        faces = []
        for ax in range(3):
            for sg in (-1, 1):
                n = [0, 0, 0]
                n[ax] = sg
                o = [k for k in range(3) if k != ax]
                q = []
                for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    v = [0, 0, 0]
                    v[ax], v[o[0]], v[o[1]] = sg * s[ax], i * s[o[0]], j * s[o[1]]
                    q.append(tuple(v))
                faces.append((q, tuple(n), col))
        for _ in range(cuts):
            d = unit((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))
            reach = abs(d[0]) * s[0] + abs(d[1]) * s[1] + abs(d[2]) * s[2]
            w = reach * rng.uniform(.58, .9)
            faces = clip(faces, d, w, face or shade(col, .82))
        a, b, c = (rng.uniform(0, 2 * math.pi) for _ in range(3))
        b = math.asin(max(-1, min(1, (b / math.pi - 1) * .9)))
        ca, sa, cb, sb, cc, sc = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(c), math.sin(c)

        def turn(v):
            x, y, z = v
            y, z = y * cc - z * sc, y * sc + z * cc
            x, z = x * cb + z * sb, -x * sb + z * cb
            return (x * ca - y * sa, x * sa + y * ca, z)
        for q, n, k in faces:
            if len(q) > 2:
                self.poly([add(at, turn(v)) for v in q], k, turn(n))

    def merge(self, other, move=(0, 0, 0), yaw=0., scale=1., lean=None):
        i, c, s = len(self.p), math.cos(yaw), math.sin(yaw)
        r = lambda v: (v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2])
        for q in other.p:
            q = add(mul(r(q), scale), move)
            self.p.append(lean(q) if lean else q)
        self.n += [r(v) for v in other.n]
        self.c += other.c
        self.t += [(a + i, b + i, d + i) for a, b, d in other.t]
        return self

    def warp(self, f):
        self.p = [f(q) for q in self.p]
        return self


def clip(faces, d, w, col):
    """Cut a convex block with the plane dot(v, d) = w and close it."""
    out, rim = [], []
    for q, n, k in faces:
        r = []
        for i in range(len(q)):
            a, b = q[i], q[(i + 1) % len(q)]
            da, db = dot(a, d) - w, dot(b, d) - w
            if da <= 0:
                r.append(a)
            if (da < 0 < db) or (db < 0 < da):
                x = mix(a, b, da / (da - db))
                r.append(x)
                rim.append(x)
        if len(r) > 2:
            out.append((r, n, k))
    if len(rim) > 2:
        m = mul(tuple(sum(v[i] for v in rim) for i in range(3)), 1. / len(rim))
        x = unit(sub(rim[0], m))
        y = cross(d, x)
        rim.sort(key=lambda v: math.atan2(dot(sub(v, m), y), dot(sub(v, m), x)))
        ring = [rim[0]]
        for v in rim[1:]:
            if dot(sub(v, ring[-1]), sub(v, ring[-1])) > 1e-4:
                ring.append(v)
        if len(ring) > 2:
            out.append((ring, d, col))
    return out


class Noise:
    """Smooth value noise on a repeatable lattice."""
    def __init__(self, seed):
        self.s = seed

    def cell(self, x, y, z):
        return random.Random((x * 73856093) ^ (y * 19349663) ^ (z * 83492791) ^ (self.s * 2654435)).random()

    def __call__(self, x, y=0., z=0.):
        X, Y, Z = math.floor(x), math.floor(y), math.floor(z)
        f = [(t * t * (3 - 2 * t)) for t in (x - X, y - Y, z - Z)]
        v = 0.
        for i in (0, 1):
            for j in (0, 1):
                for k in (0, 1):
                    v += self.cell(X + i, Y + j, Z + k) * (f[0] if i else 1 - f[0]) * (f[1] if j else 1 - f[1]) * (f[2] if k else 1 - f[2])
        return v
