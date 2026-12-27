#!/usr/bin/env python3
"""The dies for the badges: twelve shapes and twenty-four signs, drawn here with distances and written as polygons into Source/Dustwake/BadgeMarks.inl.
Everything is our own drawing, nothing is traced.   python3 Art/Milestone1/badges.py [SHEET.png]"""
import math, pathlib, sys
import multiprocessing
import numpy as np

HERE = pathlib.Path(__file__).resolve().parents[2]
N, R = 720, 1.3
gx = np.linspace(-R, R, N)
X, Y = np.meshgrid(gx, gx)


def turn(d):
    c, s = math.cos(math.radians(d)), math.sin(math.radians(d))
    return X * c + Y * s, -X * s + Y * c


def circle(x, y, r, P=None):
    a, b = P or (X, Y)
    return np.hypot(a - x, b - y) - r


def seg(ax, ay, bx, by, ra, rb=None, P=None):
    a, b = P or (X, Y)
    rb = ra if rb is None else rb
    dx, dy = bx - ax, by - ay
    t = np.clip(((a - ax) * dx + (b - ay) * dy) / max(dx * dx + dy * dy, 1e-9), 0, 1)
    return np.hypot(a - ax - t * dx, b - ay - t * dy) - (ra + (rb - ra) * t)


def line(points, r, r1=None, P=None):
    n = len(points) - 1
    r1 = r if r1 is None else r1
    return U(*[seg(*points[i], *points[i + 1], r + (r1 - r) * i / n, r + (r1 - r) * (i + 1) / n, P) for i in range(n)])


def poly(pts, round_=0.0, P=None):
    a, b = P or (X, Y)
    d, inside = np.full_like(a, 1e9), np.zeros(a.shape, bool)
    for i in range(len(pts)):
        (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
        d = np.minimum(d, seg(x0, y0, x1, y1, 0, 0, (a, b)))
        with np.errstate(divide='ignore', invalid='ignore'):
            inside ^= ((y0 > b) != (y1 > b)) & (a < (x1 - x0) * (b - y0) / (y1 - y0 + 1e-30) + x0)
    return np.where(inside, -d, d) - round_


def box(x, y, hx, hy, r=0.0, P=None):
    a, b = P or (X, Y)
    qx, qy = np.abs(a - x) - hx + r, np.abs(b - y) - hy + r
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r


def arc(x, y, rad, a0, a1, w, w1=None):
    n = 28
    pts = [(x + rad * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + rad * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
    return line(pts, w, w1)


def ring(d, w):
    return np.abs(d) - w


def U(*a):
    o = a[0]
    for b in a[1:]:
        o = np.minimum(o, b)
    return o


def SU(k, *a):
    o = a[0]
    for b in a[1:]:
        h = np.clip(.5 + .5 * (b - o) / k, 0, 1)
        o = b + (o - b) * h - k * h * (1 - h)
    return o


def S(a, *cuts):
    for b in cuts:
        a = np.maximum(a, -b)
    return a


def I(*a):
    o = a[0]
    for b in a[1:]:
        o = np.maximum(o, b)
    return o


M = (np.abs(X), Y)          # both sides at once
A = np.arctan2(Y, X)


def both(f):
    return f(M)


def wave(x0, x1, y, amp, times, r):
    n = 40
    return line([(x0 + (x1 - x0) * i / n, y + amp * math.sin(2 * math.pi * times * i / n)) for i in range(n + 1)], r)


def bezier(a, b, c, d, r, r1=None):
    n = 26
    p = [tuple((1 - t) ** 3 * a[k] + 3 * (1 - t) ** 2 * t * b[k] + 3 * (1 - t) * t * t * c[k] + t ** 3 * d[k] for k in (0, 1)) for t in (i / n for i in range(n + 1))]
    return line(p, r, r1)


def flame(x, y, s):
    return SU(.06 * s, circle(x, y, .15 * s), seg(x, y + .02 * s, x + .03 * s, y + .40 * s, .12 * s, .008))


def star(x, y, big, small, n, a=90):
    return poly([(x + (small if i & 1 else big) * math.cos(math.radians(a + 180 * i / n)), y + (small if i & 1 else big) * math.sin(math.radians(a + 180 * i / n))) for i in range(2 * n)])


# ---------------------------------------------------------------- twenty-four signs
def lantern():
    glass = poly([(-.40, -.52), (.40, -.52), (.50, .28), (-.50, .28)], .02)
    pane = poly([(-.27, -.40), (.27, -.40), (.345, .17), (-.345, .17)])
    return U(S(glass, pane), flame(0, -.21, 1.08), box(0, -.64, .52, .085, .03), poly([(-.60, .31), (.60, .31), (.24, .56), (-.24, .56)], .02), box(0, .63, .17, .06, .02), ring(circle(0, .84, .165), .05))


def bell():
    body = SU(.10, circle(0, .27, .35), poly([(-.35, .28), (.35, .28), (.44, -.26), (.62, -.46), (-.62, -.46), (-.44, -.26)]))
    crack = line([(.21, -.66), (.11, -.42), (.23, -.24), (.07, -.05), (.15, .13)], .045, .012)
    return U(S(U(body, box(0, -.50, .69, .085, .06)), crack), S(circle(0, -.76, .145), box(0, -.60, .4, .03)), ring(circle(0, .75, .125), .052))


def gull():
    wing = SU(.05, seg(.02, .02, .42, .33, .15, .125, M), seg(.42, .33, 1.0, .02, .125, .012, M))
    slits = U(seg(.40, .17, .50, -.05, .02, .05, M), seg(.60, .10, .69, -.10, .018, .05, M), seg(.78, .02, .86, -.14, .015, .045, M))
    body = SU(.05, seg(0, .16, 0, -.30, .15, .10), circle(0, .28, .12))
    tail = poly([(-.09, -.26), (.09, -.26), (.24, -.66), (.09, -.60), (0, -.70), (-.09, -.60), (-.24, -.66)], .01)
    return U(SU(.04, S(wing, slits), body), tail, poly([(-.05, .37), (.05, .37), (0, .56)], .008))


def ferry():
    hull = S(circle(0, .62, 1.10), circle(0, .86, 1.18))
    man = SU(.03, poly([(-.14, .28), (.10, .28), (.26, -.30), (-.32, -.30)], .03), circle(-.03, .40, .15))
    return U(I(hull, -(Y + .62)), S(man, seg(-.12, .39, -.02, .37, .055, .04)), seg(.40, .98, .26, -.62, .036), seg(.05, .20, .36, .16, .05), wave(-.78, .78, -.66, .045, 3, .04), wave(-.52, .52, -.84, .04, 2, .036))


def sole():
    foot = SU(.16, np.hypot((X + .02) / .36, (Y - .40) / .52) * .40 - .40, box(.04, -.16, .20, .14, .08))
    cuts = [box(0, 0, .6, .026, 0, (X * .985 + (Y - y) * .17, (Y - y) * .985 - X * .17)) for y in (.70, .52, .34, .16, -.02)]
    heel = S(box(.05, -.68, .25, .215, .11), I(circle(.05, -.60, .115), -(Y + .76)))
    return U(S(foot, *cuts), heel)


def hand():
    palm = SU(.05, box(0, -.20, .33, .32, .14), seg(-.24, .04, -.33, .58, .10, .085), seg(-.08, .1, -.10, .80, .105, .088), seg(.09, .1, .13, .74, .10, .083), seg(.25, .02, .36, .47, .088, .072), seg(-.20, -.26, -.68, .06, .125, .09), box(.02, -.66, .23, .20, .05))
    lid = U(arc(0, -.05, .21, 208, 332, .032), seg(-.13, -.245, -.17, -.33, .022), seg(0, -.27, 0, -.37, .022), seg(.13, -.245, .17, -.33, .022))
    return S(palm, lid, box(0, -.62, .4, .026))


def key():
    bow = S(U(circle(0, .60, .32), circle(-.24, .40, .15), circle(.24, .40, .15)), circle(0, .62, .135), circle(-.24, .40, .055), circle(.24, .40, .055))
    teeth = poly([(.03, -.34), (.46, -.34), (.46, -.50), (.30, -.50), (.30, -.57), (.46, -.57), (.46, -.74), (.03, -.74)])
    return U(bow, box(0, -.25, .078, .60, .02), box(0, .20, .17, .05, .02), box(0, .08, .12, .035, .01), teeth, circle(0, -.84, .105))


def moth():
    fore = SU(.12, seg(.06, .16, .74, .50, .08, .20, M), seg(.08, .02, .64, .20, .10, .13, M))
    hind = SU(.08, seg(.06, -.06, .40, -.36, .10, .21, M), seg(.42, -.44, .52, -.74, .12, .03, M))
    eyes = U(ring(circle(.62, .39, .085, M), .024), circle(.38, -.35, .075, M))
    return U(SU(.03, S(fore, eyes), S(hind, eyes)), seg(0, .32, 0, -.56, .105, .045), circle(0, .42, .095), line([(.03, .47), (.13, .68), (.34, .84)], .034, .022, M))


def crow():
    bird = SU(.09, seg(-.14, .20, .26, -.22, .27, .17), circle(-.27, .50, .195), poly([(.14, -.18), (.40, -.06), (.90, -.60), (.62, -.70)], .01))
    beak = poly([(-.40, .60), (-.42, .40), (-.88, .38)], .012)
    feather = U(bezier((-.05, .26), (.22, .22), (.36, .02), (.50, -.30), .022, .012), bezier((-.10, .02), (.08, 0), (.20, -.12), (.34, -.34), .02, .012))
    return U(S(U(bird, beak), circle(-.33, .54, .042), feather, seg(-.44, .49, -.84, .42, .010)), seg(-.05, -.24, -.10, -.66, .038), seg(.13, -.28, .10, -.66, .038), line([(-.72, -.76), (-.2, -.70), (.3, -.71), (.74, -.63)], .055, .035))


def candle():
    wax = U(box(0, -.10, .175, .40, .03), seg(.175, .16, .175, -.08, .062), seg(-.175, .22, -.175, .06, .05))
    fire = S(flame(0, .53, 1.12), flame(0, .52, .46))
    return U(wax, seg(0, .28, 0, .42, .028), fire, poly([(-.58, -.50), (.52, -.50), (.36, -.70), (-.42, -.70)], .03), ring(circle(.64, -.50, .13), .05))


def eye():
    lid = I(circle(0, -.52, .92), circle(0, .52, .92))
    rays = U(*[seg(.56 * math.cos(a), .56 * math.sin(a) - .02, (.86 if i % 2 else .74) * math.cos(a), (.86 if i % 2 else .74) * math.sin(a) - .02, .05, .02) for i, a in enumerate(np.radians([34, 62, 90, 118, 146]))])
    return U(ring(lid, .062), S(circle(0, 0, .27), ring(circle(0, 0, .165), .035)), rays, SU(.04, circle(0, -.76, .10), seg(0, -.72, 0, -.50, .07, .012)))


def glass():
    w = .062 + .29 * np.clip((np.abs(Y) - .03) / .42, 0, 1) ** .8
    d = (np.abs(X) - w) * .75
    keep = np.abs(Y) - .62
    sand = U(I(d + .05, Y + .26, keep), I(d + .05, Y - .26, -(Y - .10)))
    return U(I(ring(d, .042), keep), sand, seg(0, .1, 0, -.4, .024), box(0, .69, .50, .08, .03), box(0, -.69, .50, .08, .03), box(.43, 0, .040, .66, 0, M))


def needle():
    P = turn(-42)
    pin = S(seg(0, .92, 0, -.98, .085, .006, P), seg(0, .78, 0, .56, .036, None, P))
    c, s = math.cos(math.radians(-42)), math.sin(math.radians(-42))
    e = (-.67 * s, .67 * c)
    thread = U(bezier(e, (e[0] + .30, e[1] - .55), (-.55, .75), (-.62, .10), .036), bezier((-.62, .10), (-.70, -.60), (.10, -.42), (-.20, -.86), .036, .02))
    return U(pin, S(thread, S(seg(0, .92, 0, -.98, .12, .03, P), seg(0, .84, 0, .50, .05, None, P))))


def horn():
    tube = U(seg(-.86, .36, .16, .36, .038, .062), seg(.16, .36, .62, .36, .062, .12))
    mouth = poly([(.56, .47), (.70, .54), (.90, .72), (.90, 0), (.70, .18), (.56, .25)], .012)
    loop = ring(circle(-.02, -.02, .40), .068)
    cord = U(seg(-.12, -.42, -.24, -.80, .03), seg(.08, -.42, .20, -.80, .03), seg(-.24, -.74, -.28, -.92, .05, .085), seg(.20, -.74, .24, -.92, .05, .085))
    return U(S(loop, S(seg(-.9, .36, .5, .36, .11, .15), seg(-.9, .36, .6, .36, .06, .10))), tube, mouth, poly([(-.96, .47), (-.84, .40), (-.84, .32), (-.96, .25)], .01), cord)


def wheel():
    spokes = U(*[box(.42, 0, .30, .044, 0, turn(45 * i)) for i in range(8)])
    rim = S(ring(circle(0, 0, .72), .105), *[circle(.72 * math.cos(math.radians(22.5 + 45 * i)), .72 * math.sin(math.radians(22.5 + 45 * i)), .036) for i in range(8)])
    return U(rim, spokes, S(circle(0, 0, .20), circle(0, 0, .075)))


def claw():
    side = U(arc(.02, .02, .60, 270, 352, .085, .07), poly([(.47, -.02), (.80, -.02), (.64, .34)], .01))
    side = np.where(X >= 0, side, side[:, ::-1])
    return U(side, box(0, .10, .080, .66, .02), S(circle(0, .84, .185), circle(0, .84, .085)), box(0, .52, .20, .05, .02), poly([(-.12, -.52), (.12, -.52), (0, -.94)], .015))


def spark():
    return U(poly([(.16, .96), (-.46, -.06), (-.08, -.06), (-.24, -.96), (.50, .20), (.10, .20), (.42, .96)], .01), circle(-.62, .52, .06), circle(.66, -.46, .06), circle(-.60, -.60, .045), circle(.70, .52, .045))


def links():
    P = turn(38)
    a, b = ring(seg(-.56, 0, -.16, 0, .30, None, P), .078), ring(seg(.16, 0, .56, 0, .30, None, P), .078)
    gap = .045
    near = P[1] > 0
    a2 = np.where(near, S(a, b - gap), a)
    b2 = np.where(near, b, S(b, a - gap))
    return U(np.where(np.abs(P[0]) < .42, a2, a), np.where(np.abs(P[0]) < .42, b2, b))


def cup():
    bowl = poly([(-.50, .20), (.46, .20), (.40, -.10), (.24, -.36), (-.28, -.36), (-.44, -.10)], .03)
    steam = U(*[bezier((x, .34), (x + .16, .50), (x - .16, .66), (x + .04, .90), .04, .014) for x in (-.26, -.02, .22)])
    return U(bowl, S(ring(circle(.55, -.02, .17), .052), bowl), box(-.02, -.43, .20, .04, .01), poly([(-.72, -.52), (.68, -.52), (.46, -.68), (-.50, -.68)], .03), steam)


def moon():
    return U(S(circle(-.06, 0, .80), circle(.24, .12, .66)), star(.40, .22, .27, .085, 4), star(.16, -.22, .13, .042, 4), star(.62, -.24, .10, .034, 4))


def mask():
    face = SU(.24, np.hypot(X / .56, (Y - .18) / .60) * .56 - .56, circle(0, -.44, .30))
    eyes = seg(.17, .17, .37, .25, .085, .055, M)
    f = U(bezier((.33, -.04), (.20, .02), (.36, -.38), (.20, -.36), .022, .022), circle(.345, -.075, .046), circle(.19, -.325, .046))
    f = np.where(X >= 0, f, f[:, ::-1])
    crack = line([(-.10, .82), (-.02, .62), (-.12, .48), (-.04, .34)], .030, .010)
    return S(face, eyes, f, box(0, -.53, .12, .024), crack)


def nine():
    dots = [circle(x, y, .185) for x in (-.56, 0, .56) for y in (-.56, 0, .56) if not (x > .5 and y < -.5)]
    return U(*dots, ring(circle(.56, -.56, .155), .036))


def jar():
    body = box(0, -.16, .47, .60, .17)
    soul = S(SU(.05, circle(0, -.26, .19), seg(0, -.24, .05, .22, .15, .012)), circle(-.065, -.25, .032), circle(.065, -.25, .032), circle(0, -.355, .036))
    return U(ring(body + .05, .05), soul, box(0, .52, .30, .07, .02), box(0, .72, .38, .10, .04))


def letter():
    paper = box(0, -.02, .86, .56, .05)
    folds = U(seg(-.86, .50, 0, -.10, .032, None, M), seg(.84, -.56, .26, -.12, .024, None, M))
    seal = S(circle(0, -.10, .20), star(0, -.10, .12, .045, 4))
    return U(S(paper, S(folds, circle(0, -.10, .25)), ring(circle(0, -.10, .235), .03)), seal)


SIGNS = [('LANTERN', lantern), ('BELL', bell), ('GULL', gull), ('FERRYMAN', ferry), ('BOOT', sole), ('HAND', hand), ('KEY', key), ('MOTH', moth), ('CROW', crow), ('CANDLE', candle), ('EYE', eye), ('HOURGLASS', glass),
         ('NEEDLE', needle), ('POST HORN', horn), ('WHEEL', wheel), ('CLAW', claw), ('SPARK', spark), ('CHAIN', links), ('CUP', cup), ('MOON', moon), ('MASK', mask), ('NINE', nine), ('JAR', jar), ('LETTER', letter)]


# ---------------------------------------------------------------- twelve shapes. Behind the name: where the sign sits and how large it may be
def polar(f):
    r = np.hypot(X, Y)
    return (r - f(A)) * .9


SHAPES = [
    ('ROUND', lambda: circle(0, 0, 1), 0, 0, .62),
    ('SHIELD', lambda: I(circle(-.60, .16, 1.42), circle(.60, .16, 1.42), Y - .90) - .02, 0, .06, .57),
    ('NUT', lambda: poly([(1.02 * math.cos(math.radians(a)), 1.02 * math.sin(math.radians(a))) for a in range(0, 360, 60)], .05), 0, 0, .58),
    ('LOZENGE', lambda: poly([(1.12, 0), (0, 1.12), (-1.12, 0), (0, -1.12)], .06), 0, 0, .51),
    ('DROP', lambda: SU(.22, circle(0, -.26, .82), seg(0, .10, 0, 1.10, .46, .02)), 0, -.24, .52),
    ('KEYSTONE', lambda: I(poly([(-.98, 1.05), (.98, 1.05), (.62, -.94), (-.62, -.94)]), circle(0, -1.10, 2.06)) - .02, 0, .02, .53),
    ('STAMP', lambda: S(box(0, 0, .95, .95), *[U(circle(-.95 + .2714 * i, s * .95, .088), circle(s * .95, -.95 + .2714 * i, .088)) for i in range(8) for s in (-1, 1)]), 0, 0, .60),
    ('TAG', lambda: S(poly([(-.70, -1.04), (.70, -1.04), (.70, .56), (.36, 1.0), (-.36, 1.0), (-.70, .56)], .03), circle(0, .76, .105)), 0, -.24, .50),
    ('ARCH', lambda: U(circle(0, .24, .78), box(0, -.37, .78, .61, .05)), 0, -.06, .55),
    ('COG', lambda: polar(lambda a: .95 + .085 * np.tanh(3.2 * np.cos(12 * a))), 0, 0, .57),
    ('PLATE', lambda: box(0, 0, 1.14, .80, .26), 0, 0, .54),
    ('BURST', lambda: polar(lambda a: .93 + .10 * (2 * np.abs(((a * 16 / (2 * math.pi)) % 1) - .5) * 2 - 1)), 0, 0, .55),
]


# ---------------------------------------------------------------- from distances to polygons
def contour(d):
    """Closed loops where the distance is zero, the inside on the left."""
    step = gx[1] - gx[0]
    links_ = {}
    inn = d < 0
    ys, xs = np.nonzero(inn[:-1, :-1] | inn[1:, :-1] | inn[:-1, 1:] | inn[1:, 1:])

    def cut(p, q):
        a, b = d[p[1], p[0]], d[q[1], q[0]]
        t = a / (a - b)
        return p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t

    for x, y in zip(xs, ys):
        c = [(x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1)]
        i = [bool(inn[q[1], q[0]]) for q in c]
        if all(i):
            continue
        out, into = [], []
        for k in range(4):
            if i[k] != i[(k + 1) % 4]:
                e = tuple(sorted((c[k], c[(k + 1) % 4])))
                (out if i[k] else into).append((k, e))
        for k, e in out:                    # leaving the inside at this edge, coming back at the next one
            j, f = min(into, key=lambda q: (q[0] - k) % 4)
            links_[e] = f
    loops = []
    while links_:
        first = next(iter(links_))
        at, run = first, []
        while at in links_:
            run.append(cut(*at))
            at = links_.pop(at)
        if len(run) > 8:
            loops.append([(-R + px * step, -R + py * step) for px, py in run])
    return loops


def area(p):
    return sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p))) / 2


def thin(p, eps):
    """Douglas and Peucker on a closed line."""
    def run(a, b):
        ax, ay = p[a]
        bx, by = p[b % len(p)]
        L = math.hypot(bx - ax, by - ay) or 1e-9
        far, w = 0, -1
        for i in range(a + 1, b):
            h = abs((p[i][0] - ax) * (by - ay) - (p[i][1] - ay) * (bx - ax)) / L if L > 1e-6 else math.hypot(p[i][0] - ax, p[i][1] - ay)
            if h > far:
                far, w = h, i
        return run(a, w) + run(w, b) if far > eps else [p[a]]
    # begin at a corner, not in the middle of a straight line
    s = max(range(len(p)), key=lambda i: math.hypot(*p[i]))
    p = p[s:] + p[:s]
    m = max(range(len(p)), key=lambda i: math.hypot(p[i][0] - p[0][0], p[i][1] - p[0][1]))
    return run(0, m) + run(m, len(p))


def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def meets(a, b, c, d):
    if a in (c, d) or b in (c, d):
        return False
    return (cross(a, b, c) > 0) != (cross(a, b, d) > 0) and (cross(c, d, a) > 0) != (cross(c, d, b) > 0)


def fill(loops):
    """Triangles over all loops, holes left out. Indices count through the loops one after the other."""
    pts = [q for l in loops for q in l]
    first, k = [], 0
    for l in loops:
        first.append(k)
        k += len(l)
    tris = []
    outer = [i for i, l in enumerate(loops) if area(l) > 0]

    def inside(q, l):
        c = False
        for i in range(len(l)):
            (x0, y0), (x1, y1) = l[i], l[(i + 1) % len(l)]
            if (y0 > q[1]) != (y1 > q[1]) and q[0] < (x1 - x0) * (q[1] - y0) / (y1 - y0) + x0:
                c = not c
        return c
    for o in outer:
        ring_ = [first[o] + i for i in range(len(loops[o]))]
        holes = [i for i, l in enumerate(loops) if area(l) < 0 and inside(l[0], loops[o]) and not any(j != o and inside(l[0], loops[j]) and inside(loops[j][0], loops[o]) for j in outer)]
        edges = [(pts[first[h] + i], pts[first[h] + (i + 1) % len(loops[h])]) for h in holes + [o] for i in range(len(loops[h]))]
        for h in sorted(holes, key=lambda h: -max(q[0] for q in loops[h])):
            H = [first[h] + i for i in range(len(loops[h]))]
            best = None
            for d, a, b in sorted((math.dist(pts[ring_[a]], pts[H[b]]), a, b) for a in range(len(ring_)) for b in range(len(H))):
                if not any(meets(pts[ring_[a]], pts[H[b]], *e) for e in edges):
                    # the way must begin into the polygon, not out of it: matters where a bridge already touches this corner
                    P, C, Q = pts[ring_[a - 1]], pts[ring_[a]], pts[ring_[(a + 1) % len(ring_)]]
                    T = pts[H[b]]
                    good = cross(P, C, T) > 0 and cross(C, Q, T) > 0 if cross(P, C, Q) > 0 else cross(P, C, T) > 0 or cross(C, Q, T) > 0
                    if good:
                        best = a, b
                        break
            a, b = best
            edges.append((pts[ring_[a]], pts[H[b]]))
            ring_ = ring_[:a + 1] + H[b:] + H[:b + 1] + ring_[a:]
        while len(ring_) > 3:
            pick, worth = None, -1
            for i in range(len(ring_)):
                a, b, c = pts[ring_[i - 1]], pts[ring_[i]], pts[ring_[(i + 1) % len(ring_)]]
                w = cross(a, b, c)
                if w <= 1e-12:
                    continue
                if any(q not in (a, b, c) and cross(a, b, q) >= 0 and cross(b, c, q) >= 0 and cross(c, a, q) >= 0 for q in (pts[j] for j in ring_)):
                    continue
                # fat ears first
                v = w / (max(math.dist(a, b), math.dist(b, c), math.dist(c, a)) ** 2)
                if v > worth:
                    pick, worth = i, v
            if pick is None:
                pick = min(range(len(ring_)), key=lambda i: abs(cross(pts[ring_[i - 1]], pts[ring_[i]], pts[ring_[(i + 1) % len(ring_)]])))
                if abs(cross(pts[ring_[pick - 1]], pts[ring_[pick]], pts[ring_[(pick + 1) % len(ring_)]])) > 1e-6:
                    raise SystemExit('a polygon that cannot be cut')
            else:
                tris.append((ring_[pick - 1], ring_[pick], ring_[(pick + 1) % len(ring_)]))
            ring_.pop(pick)
        if cross(*(pts[i] for i in ring_)) > 1e-12:
            tris.append(tuple(ring_))
    whole = sum(area(l) for l in loops)
    got = sum(cross(pts[a], pts[b], pts[c]) / 2 for a, b, c in tris)
    if abs(whole - got) > 2e-3 * max(1, whole):
        raise SystemExit(f'the triangles cover {got:.4f} of {whole:.4f}')
    return pts, tris


def make(lines, eps, least=4e-4):
    loops = [thin(l, eps) for l in lines]
    loops = [l for l in loops if abs(area(l)) > least and len(l) >= 3]
    loops.sort(key=lambda l: -area(l))
    pts, tris = fill(loops)
    return loops, pts, tris


def drawn(i):
    return contour([*SIGNS, *SHAPES][i][1]())


def main():
    out = ['// The outlines of the badges. Written by Art/Milestone1/badges.py, do not change it here.', '// Places in 1/10000. Loops: outer ones run against the clock, holes with it. Three places in a row make one triangle of the filling.']
    P, L, T, rows = [], [], [], []
    done = []
    with multiprocessing.get_context('fork').Pool() as pool:
        lines = pool.map(drawn, range(len(SIGNS) + len(SHAPES)))
    every = [(e[0], l, *(e[2:] or (0, 0, 1))) for e, l in zip([*SIGNS, *SHAPES], lines)]
    # Twice: once for the large picture and for the thing one wears, once with far fewer places for the size of a letter.
    for rough, (name, lines, *more) in [(k, e) for k in (0, 1) for e in every]:
        eps = (.018 if more[2] == 1 else .012) if rough else .0045 if more[2] == 1 else .0030
        while True:
            try:
                loops, pts, tris = make(lines, eps, 4e-3 if rough else 4e-4)
                break
            except SystemExit:                    # so rough that a line runs across another one: a little finer
                eps *= .8
                if not rough or eps < .004:
                    raise
        if len(pts) > 255:
            raise SystemExit(f'{name}: {len(pts)} points')
        rows.append(f'    {{TEXT("{name}"),{len(P) // 2},{len(L)},{len(T)},{len(loops)},{len(tris)},{more[0]:g}f,{more[1]:g}f,{more[2]:g}f}},'.replace('0f,', '0.f,').replace(',1f}', ',1.f}'))
        done.append((name, loops, pts, tris))
        for x, y in pts:
            P += [round(x * 1e4), round(y * 1e4)]
        L += [len(l) for l in loops]
        for t in tris:
            T += t
    wrap = lambda v, k: ',\n'.join('    ' + ','.join(map(str, v[i:i + k])) for i in range(0, len(v), k))
    out += [f'constexpr int32 DieSigns={len(SIGNS)},DieShapes={len(SHAPES)};', 'struct FDie{const TCHAR* Name;int32 Place,Loop,Tri,Loops,Tris;float X,Y,Size;};     // behind the numbers of a shape: where the sign sits on it, and how large',
            '// First the signs and the shapes in fine lines, then all of them once more in rough ones.', 'inline const FDie Dies[]={', *rows, '};', 'inline const int16 DiePlaces[]={', wrap(P, 40), '};', 'inline const uint8 DieLoops[]={', wrap(L, 60), '};', 'inline const uint8 DieTris[]={', wrap(T, 72), '};', '']
    to = HERE / 'Source/Dustwake/BadgeMarks.inl'
    to.write_text('\n'.join(out))
    print(f'BADGES {len(done)} dies, {len(P) // 2} places, {len(T) // 3} triangles, {to.stat().st_size // 1024} KB')
    if len(sys.argv) > 1:
        from PIL import Image, ImageDraw
        s, cols = 220, 12
        im = Image.new('RGB', (cols * s, (len(done) + cols - 1) // cols * s), (28, 32, 30))
        dr = ImageDraw.Draw(im)
        for i, (name, loops, pts, tris) in enumerate(done):
            ox, oy = (i % cols + .5) * s, (i // cols + .5) * s
            at = lambda q: (ox + q[0] * s * .40, oy - q[1] * s * .40)
            for t in tris:
                dr.polygon([at(pts[k]) for k in t], fill=(222, 206, 170))
            dr.text((ox - s / 2 + 4, oy - s / 2 + 2), f'{name} {len(pts)}', fill=(240, 176, 76))
        im.save(sys.argv[1])


if __name__ == '__main__':
    main()
