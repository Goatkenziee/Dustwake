"""Skyline of the drowned-in-dust city, as geometry: floors at 3 m, real openings, exposed frames where walls have gone.

Each function returns a Solid standing on z = 0 and centred on the origin. Run preview.py to look at them without Unreal.
"""
import math
import random

from solid import Noise, Solid, add, mix, mul, shade, sub, unit

CON = (.335, .310, .275)
PALE = (.430, .400, .345)
SOOT = (.060, .056, .052)
VOID = (.0045, .0048, .0055)
GLASS = (.010, .013, .016)
STEEL = (.115, .098, .085)
RUST = (.200, .082, .036)
PLY = (.260, .180, .100)
ROOMS = ((.40, .35, .24), (.23, .31, .29), (.40, .24, .17), (.29, .30, .33), (.45, .42, .35), (.33, .36, .24))
CLAD = {'cream': (.470, .415, .310), 'teal': (.170, .255, .250), 'ochre': (.420, .285, .130), 'grey': (.330, .330, .325), 'brick': (.270, .125, .080), 'white': (.520, .500, .460)}


def block(seed, nx, ny, nf, bay=330., flr=305., bites=(), style='panel', paint='cream', loggia=(), top=True, frame_band=1.32, rough=.42, deep=None):
    """Cell building. bites are (x, y, z, radius) in cells; what they reach is gone, what they nearly reach is stripped to the frame."""
    rng, noise, s = random.Random(seed), Noise(seed), Solid()
    dy = deep or bay
    W, D = nx * bay, ny * dy
    base = CLAD[paint]
    GONE, FRAME, WHOLE = 0, 1, 2
    st = {}
    for x in range(nx):
        for y in range(ny):
            for f in range(nf):
                d = min([math.dist((x + .5, (y + .5) * dy / bay, (f + .5) * flr / bay), (a, b * dy / bay, c * flr / bay)) / r for a, b, c, r in bites] or [9])
                d += (noise(x * .7 + 5, y * .7, f * .6) - .5) * rough * 2
                st[x, y, f] = GONE if d < 1 else FRAME if d < frame_band else WHOLE
    look = lambda x, y, f: st.get((x, y, f), -1 if f < nf or 0 <= x < nx and 0 <= y < ny else -1)
    for f in range(1, nf):
        for x in range(nx):
            for y in range(ny):
                if st[x, y, f - 1] == GONE and not any(look(x + i, y + j, f) == WHOLE for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    st[x, y, f] = GONE
                elif st[x, y, f - 1] == GONE and st[x, y, f] == WHOLE:
                    st[x, y, f] = FRAME
    X = lambda i: i * bay - W / 2
    Y = lambda j: j * dy - D / 2
    posts, beams, done = set(), set(), set()

    def wall(o, u, n, wide, high, kind, tone, x, f):
        """One facade bay. o is its low corner on the outer face, u runs along the wall, n faces out."""
        P = lambda a, b, d=0.: (o[0] + u[0] * a + n[0] * d, o[1] + u[1] * a + n[1] * d, o[2] + b)
        burn = noise(x * .55 + 9, f * .5, seed) > .69
        c = shade(tone, .42) if burn else tone
        up, dn, nu = (0, 0, 1), (0, 0, -1), mul(u, -1)
        if kind == 'loggia':
            s.poly((P(0, 0), P(wide, 0), P(wide, 104), P(0, 104)), c, n)
            s.poly((P(0, 104), P(wide, 104), P(wide, 104, -14), P(0, 104, -14)), shade(c, 1.1), up)
            back = ROOMS[rng.randrange(6)] if not burn else SOOT
            s.poly((P(0, 10, -122), P(wide, 10, -122), P(wide, high, -122), P(0, high, -122)), shade(back, .62), n)
            s.poly((P(wide * .30, 10, -120), P(wide * .72, 10, -120), P(wide * .72, high - 62, -120), P(wide * .30, high - 62, -120)), VOID, n)
            s.poly((P(0, 0), P(0, high), P(0, high, -122), P(0, 0, -122)), shade(CON, .85), u)
            s.poly((P(wide, 0), P(wide, high), P(wide, high, -122), P(wide, 0, -122)), shade(CON, .85), nu)
            s.poly((P(0, high), P(wide, high), P(wide, high, -122), P(0, high, -122)), shade(CON, .6), dn)
            return
        a, b, lo, hi, dep = {'panel': (.21, .79, .30, .82, 30), 'office': (.03, .97, .33, .93, 24), 'fin': (.30, .70, .12, .86, 48), 'plant': (.16, .84, .10, .90, 40)}[kind]
        a, b, lo, hi = a * wide, b * wide, lo * high, hi * high
        for q in (((0, 0), (wide, 0), (wide, lo), (0, lo)), ((0, hi), (wide, hi), (wide, high), (0, high)), ((0, lo), (a, lo), (a, hi), (0, hi)), ((b, lo), (wide, lo), (wide, hi), (b, hi))):
            s.poly([P(*k) for k in q], c, n)
        rim = shade(CON, .5 if burn else .95)
        s.poly((P(a, lo), P(b, lo), P(b, lo, -dep), P(a, lo, -dep)), rim, up)
        s.poly((P(a, hi), P(b, hi), P(b, hi, -dep), P(a, hi, -dep)), shade(rim, .7), dn)
        s.poly((P(a, lo), P(a, hi), P(a, hi, -dep), P(a, lo, -dep)), rim, u)
        s.poly((P(b, lo), P(b, hi), P(b, hi, -dep), P(b, lo, -dep)), rim, nu)
        r = rng.random()
        pane = VOID if burn or r < .46 else GLASS if r < .80 else shade(PALE, .55) if r < .90 else PLY if r < .96 else shade(CON, .9)
        s.poly((P(a, lo, -dep), P(b, lo, -dep), P(b, hi, -dep), P(a, hi, -dep)), pane, n)
        if kind == 'plant':
            for k in (1, 2, 3):
                m = a + (b - a) * k / 4
                s.poly((P(m - 7, lo, -dep + 9), P(m + 7, lo, -dep + 9), P(m + 7, hi, -dep + 9), P(m - 7, hi, -dep + 9)), STEEL, n)
            for k in (1, 2, 3, 4):
                m = lo + (hi - lo) * k / 5
                s.poly((P(a, m - 6, -dep + 8), P(b, m - 6, -dep + 8), P(b, m + 6, -dep + 8), P(a, m + 6, -dep + 8)), STEEL, n)
        elif pane in (GLASS, VOID):
            m = a + (b - a) * (.5 if kind != 'office' else .33)
            s.poly((P(m - 5, lo, -dep + 6), P(m + 5, lo, -dep + 6), P(m + 5, hi, -dep + 6), P(m - 5, hi, -dep + 6)), shade(PALE, .8), n)
            if pane is GLASS and rng.random() < .35:
                h = hi - (hi - lo) * rng.uniform(.25, .7)
                s.poly((P(a, h, -dep + 3), P(b, h, -dep + 3), P(b, hi, -dep + 3), P(a, hi, -dep + 3)), shade(PALE, .5), n)

    sides = ((0, -1), (1, 0), (0, 1), (-1, 0))
    for (x, y, f), v in st.items():
        if v == GONE:
            continue
        x0, x1, y0, y1, z = X(x), X(x + 1), Y(y), Y(y + 1), f * flr
        if v == WHOLE:
            for i, j in sides:
                k = look(x + i, y + j, f)
                if k == WHOLE:
                    continue
                n = (i, j, 0)
                o = (x0 if i <= 0 else x1, y0 if j <= 0 else y1, z)
                u, wide = ((1, 0, 0), bay) if j else ((0, 1, 0), dy)
                if k == -1:
                    along = x if j else y
                    kind = 'loggia' if j and along in loggia else style
                    wall(o, u, n, wide, flr, kind, shade(base, rng.uniform(.80, 1.14)), along + (7 if j > 0 else 0), f)
                else:                                   # a room opened to the air
                    P = lambda a, b, d=0.: (o[0] + u[0] * a + n[0] * d, o[1] + u[1] * a + n[1] * d, z + b)
                    s.poly((P(0, 0), P(wide, 0), P(wide, flr), P(0, flr)), shade(ROOMS[rng.randrange(6)], rng.uniform(.55, .95)), n)
                    if rng.random() < .6:
                        m = wide * rng.uniform(.18, .55)
                        s.poly((P(m, 14, 2), P(m + 98, 14, 2), P(m + 98, 222, 2), P(m, 222, 2)), VOID, n)
            if look(x, y, f + 1) != WHOLE:
                s.poly(((x0, y0, z + flr), (x1, y0, z + flr), (x1, y1, z + flr), (x0, y1, z + flr)), shade(CON, rng.uniform(.8, 1.05)), (0, 0, 1))
            if f and look(x, y, f - 1) != WHOLE:
                s.poly(((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)), shade(CON, .6), (0, 0, -1))
            continue
        # stripped to the frame: a plate that sags where its neighbour has gone, posts, edge beams, rubbish
        c = {}
        for a in (0, 1):
            for b in (0, 1):
                open_x, open_y = look(x + (1 if a else -1), y, f) == GONE, look(x, y + (1 if b else -1), f) == GONE
                px, py, pz = (x1 if a else x0), (y1 if b else y0), z
                if open_x:
                    px += (-1 if a else 1) * bay * rng.uniform(.0, .46)
                if open_y:
                    py += (-1 if b else 1) * dy * rng.uniform(.0, .46)
                if (open_x or open_y) and rng.random() < .5:
                    pz -= rng.uniform(15, 175)
                c[a, b] = (px, py, pz)
        s.slab((c[0, 0], c[1, 0], c[1, 1], c[0, 1]), 26, shade(CON, rng.uniform(.82, 1.08)), shade(CON, .55))
        for a in (0, 1):
            for b in (0, 1):
                if (x + a, y + b, f) not in posts and rng.random() < .93:
                    posts.add((x + a, y + b, f))
                    q = (X(x + a), Y(y + b), z)
                    tip = (q[0] + rng.uniform(-9, 9), q[1] + rng.uniform(-9, 9), z + flr * (1 if look(x, y, f + 1) > 0 or rng.random() < .6 else rng.uniform(.25, .9)))
                    s.beam(q, tip, 42, 42, shade(CON, .92), ends=tip[2] < z + flr - 5)
        for i, j in sides:
            if look(x + i, y + j, f) == -1:
                key = (x, y, f, i, j)
                a, b = ((x0, y0 if j < 0 else y1), (x1, y0 if j < 0 else y1)) if j else ((x0 if i < 0 else x1, y0), (x0 if i < 0 else x1, y1))
                s.beam((*a, z - 30), (*b, z - 30), 34, 58, shade(CON, .97), ends=False)
                if rng.random() < .24:                  # cladding that never fell
                    q0, q1 = mix(a, b, 0), mix(a, b, rng.uniform(.4, 1))
                    h = flr * rng.uniform(.3, .95)
                    s.poly(((*q0, z), (*q1, z), (*q1, z + h * rng.uniform(.5, 1)), (*q0, z + h)), shade(base, rng.uniform(.5, .9)), (i, j, 0))
        for i, j in sides:                              # bent bars at the broken edge
            if look(x + i, y + j, f) == GONE:
                for _ in range(3):
                    t = rng.random()
                    q = (mix((x0,), (x1,), t)[0] if j else (x0 if i < 0 else x1), mix((y0,), (y1,), t)[0] if i else (y0 if j < 0 else y1), z - 12)
                    s.beam(q, (q[0] + i * rng.uniform(40, 150) + rng.uniform(-40, 40), q[1] + j * rng.uniform(40, 150) + rng.uniform(-40, 40), z - rng.uniform(10, 150)), 7, 7, RUST, ends=False)
        if rng.random() < .55:
            for _ in range(rng.randint(1, 3)):
                k = rng.uniform(40, 120)
                s.chunk((rng.uniform(x0 + 60, x1 - 60), rng.uniform(y0 + 60, y1 - 60), z + k * .25), (k, k * .8, k * .5), shade(CON, rng.uniform(.6, 1)), rng, 3)
    # string courses and fins tie the whole cells together
    for f in range(1, nf + 1):
        for j, yy in ((-1, 0), (1, ny - 1)):
            run = None
            for x in range(nx + 1):
                ok = x < nx and st[x, yy, f - 1] == WHOLE
                if ok and run is None:
                    run = x
                if not ok and run is not None:
                    a, b = (Y(0) - 14, Y(0) + 2) if j < 0 else (Y(ny) - 2, Y(ny) + 14)
                    s.box((X(run) - 14, a, f * flr - 13), (X(x) + 14, b, f * flr + 13), shade(CON, 1.05))
                    run = None
        for i, xx in ((-1, 0), (1, nx - 1)):
            run = None
            for y in range(ny + 1):
                ok = y < ny and st[xx, y, f - 1] == WHOLE
                if ok and run is None:
                    run = y
                if not ok and run is not None:
                    a, b = (X(0) - 14, X(0) + 2) if i < 0 else (X(nx) - 2, X(nx) + 14)
                    s.box((a, Y(run), f * flr - 13), (b, Y(y), f * flr + 13), shade(CON, 1.05))
                    run = None
    if style in ('fin', 'plant'):
        out = 62 if style == 'fin' else 46
        for x in range(nx + 1):
            for j, yy in ((-1, 0), (1, ny - 1)):
                hs = [f for f in range(nf) if any(0 <= k < nx and st[k, yy, f] == WHOLE for k in (x - 1, x))]
                if hs:
                    lo, hi = 0, 0
                    for f in hs:
                        if f == hi:
                            hi = f + 1
                    if hi:
                        a, b = (Y(0) - out, Y(0)) if j < 0 else (Y(ny), Y(ny) + out)
                        s.box((X(x) - 26, a, 0), (X(x) + 26, b, hi * flr + 40), shade(PALE, .95))
    # roof
    if top:
        for x in range(nx):
            for y in range(ny):
                if st[x, y, nf - 1] == WHOLE:
                    z = nf * flr
                    for i, j in sides:
                        if look(x + i, y + j, nf - 1) != WHOLE:
                            a, b = ((X(x), Y(y) if j < 0 else Y(y + 1)), (X(x + 1), Y(y) if j < 0 else Y(y + 1))) if j else ((X(x) if i < 0 else X(x + 1), Y(y)), (X(x) if i < 0 else X(x + 1), Y(y + 1)))
                            s.beam((*a, z + 48), (*b, z + 48), 24, 96, shade(base, .85))
        whole = [(x, y) for x in range(nx) for y in range(ny) if st[x, y, nf - 1] == WHOLE]
        if whole:
            for x, y in rng.sample(whole, min(len(whole), 1 + len(whole) // 6)):
                z, h = nf * flr, rng.uniform(210, 460)
                s.box((X(x) + 40, Y(y) + 50, z), (X(x + 1) - 20, Y(y + 1) - 50, z + h), shade(CON, rng.uniform(.7, 1.05)))
                s.box((X(x) + 24, Y(y) + 34, z + h), (X(x + 1) - 4, Y(y + 1) - 34, z + h + 22), shade(CON, .75))
            for x, y in rng.sample(whole, min(len(whole), 2)):
                q = (X(x) + bay * .5, Y(y) + dy * .22, nf * flr)
                h = rng.uniform(420, 980)
                s.beam(q, add(q, (0, 0, h)), 15, 15, STEEL)
                for k in (.55, .75, .92):
                    s.beam(add(q, (-90 * (1.2 - k), 0, h * k)), add(q, (90 * (1.2 - k), 0, h * k)), 8, 8, STEEL)
    return s


def heap(seed, W, D, H, count=60):
    """Fallen floors at the foot of a building."""
    rng, s = random.Random(seed), Solid()
    for _ in range(count):
        t = rng.random()
        a = rng.uniform(0, 2 * math.pi)
        r = math.sqrt(rng.random())
        k = rng.uniform(120, 420)
        s.chunk((math.cos(a) * r * W / 2, math.sin(a) * r * D / 2, H * (1 - r) ** 1.2 * t), (k, k * rng.uniform(.5, 1), rng.uniform(25, 90)), shade(CON, rng.uniform(.6, 1.05)), rng, 3)
    return s


def estate_long():
    s = block(11, 13, 3, 9, loggia=(2, 6, 10), paint='cream', bites=((13.2, 1.5, 9.6, 3.6), (6.1, .4, 10.4, 2.6)))
    return s.merge(heap(3, 1500, 1200, 520, 46), (1900, -300, 0))


def estate_slab():
    return block(23, 8, 3, 16, loggia=(1, 4, 6), paint='teal', bites=((8.6, 1.5, 17.5, 5.2), (-.6, .2, 8.2, 1.9)))


def estate_point():
    return block(37, 4, 4, 22, loggia=(1, 2), paint='white', bites=((.2, .3, 23.5, 4.6), (4.4, 2.2, 12.5, 2.1)), style='panel')


def tower_office():
    s = block(41, 5, 4, 18, bay=400, flr=372, style='office', paint='grey', bites=((2.6, 2, 21.4, 4.9), (5.4, .5, 9, 2.4)), frame_band=1.75)

    def lean(p):
        t = max(0., (p[2] - 3400) / 3300) ** 1.6
        return (p[0] + 300 * t, p[1] - 120 * t, p[2] - 40 * t * (p[0] / 900))
    return s.warp(lean)


def tower_fin():
    return block(53, 5, 4, 15, bay=300, flr=330, style='fin', paint='ochre', bites=((5.8, 4.2, 16.2, 3.4),))


def works():
    """Power station: turbine hall, boiler house, flues and a coal conveyor."""
    s = block(67, 11, 3, 3, bay=520, flr=900, style='plant', paint='brick', deep=620, bites=((9.4, 1.5, 3.5, 2.5),), top=False, frame_band=1.6)
    for k in range(-5, 3):                               # roof monitors
        x = k * 520 + 260
        s.poly(((x - 240, -900, 2700), (x + 60, -900, 3010), (x + 60, 900, 3010), (x - 240, 900, 2700)), shade(STEEL, 1.4), unit((-310, 0, 300)))
        s.poly(((x + 60, -900, 3010), (x + 90, -900, 2700), (x + 90, 900, 2700), (x + 60, 900, 3010)), GLASS, (1, 0, 0))
        for g in (-1, 1):
            s.poly(((x - 240, g * 900, 2700), (x + 90, g * 900, 2700), (x + 60, g * 900, 3010)), shade(CLAD['brick'], .8), (0, g, 0))
    b = block(71, 5, 3, 5, bay=520, flr=860, style='plant', paint='brick', deep=560, bites=((-.4, -.2, 5.3, 1.8),), frame_band=1.5)
    s.merge(b, (-1400, 1750, 0))
    for i in range(4):
        x = -2300 + i * 600
        h = (6900, 7300, 4700, 7100)[i]
        flue(s, (x, 1760, 4200), h - 4200, 170, 135, i, broken=i == 2)
    a, b = (900, 1500, 3300), (3900, 2600, 500)          # conveyor gallery on trestles
    s.beam(a, b, 330, 300, shade(STEEL, 1.6))
    for k in range(1, 6):
        q = mix(a, b, k / 6)
        for g in (-140, 140):
            s.beam((q[0] + g, q[1] - g, 0), (q[0] + g * .5, q[1] - g * .5, q[2]), 34, 34, RUST)
        s.beam((q[0] - 140, q[1] + 140, q[2] * .5), (q[0] + 140, q[1] - 140, q[2] * .5), 26, 26, RUST)
    return s


def flue(s, at, h, r0, r1, seed, sides=14, broken=False):
    noise = Noise(seed + 100)
    rows = 9
    for k in range(rows):
        a, b = k / rows, (k + 1) / rows
        ra, rb = r0 + (r1 - r0) * a, r0 + (r1 - r0) * b
        c = shade(CON, .95 if k % 2 else 1.05)
        if k >= rows - 3:
            c = (.32, .10, .065) if (k + rows) % 2 else (.45, .42, .37)
        if not (broken and k == rows - 1):
            s.tube(add(at, (0, 0, h * a)), add(at, (0, 0, h * b)), ra, rb, sides, c, caps=False)
        else:
            for i in range(sides):
                t0, t1 = 2 * math.pi * i / sides, 2 * math.pi * (i + 1) / sides
                h0, h1 = (h * (a + (b - a) * noise(math.cos(t) * 2, math.sin(t) * 2)) for t in (t0, t1))
                q = [(at[0] + ra * math.cos(t), at[1] + ra * math.sin(t), at[2] + z) for t, z in ((t0, h * a), (t1, h * a), (t1, h1), (t0, h0))]
                m = unit((math.cos((t0 + t1) / 2), math.sin((t0 + t1) / 2), 0))
                s.poly(q, c, m)
                s.poly(q, SOOT, mul(m, -1))
    if not broken:
        s.tube(add(at, (0, 0, h - 40)), add(at, (0, 0, h)), r1 + 22, r1 + 22, sides, shade(CON, .7))
        s.poly([(at[0] + r1 * .8 * math.cos(2 * math.pi * k / sides), at[1] + r1 * .8 * math.sin(2 * math.pi * k / sides), at[2] + h + 3) for k in range(sides)], VOID, (0, 0, 1))
    for k in (.33, .66):
        r = r0 + (r1 - r0) * k
        s.tube(add(at, (0, 0, h * k)), add(at, (0, 0, h * k + 14)), r + 85, r + 85, sides, STEEL)
        for i in range(sides):
            t = 2 * math.pi * i / sides
            q = (at[0] + (r + 80) * math.cos(t), at[1] + (r + 80) * math.sin(t), at[2] + h * k)
            s.beam(q, add(q, (0, 0, 110)), 6, 6, STEEL, ends=False)
    s.beam(add(at, (r0 + 24, 0, 0)), add(at, (r1 + 24, 0, h * (.7 if broken else .98))), 44, 12, STEEL)
    return s


def stack():
    s = flue(Solid(), (0, 0, 0), 9200, 330, 185, 5, sides=20)
    s.box((-620, -520, 0), (640, 560, 620), shade(CON, .9))
    return s


def stack_broken():
    s = flue(Solid(), (0, 0, 0), 6900, 310, 210, 9, sides=20, broken=True)
    return s.merge(heap(19, 1300, 1300, 260, 26))


def cooling():
    """Hyperbolic shell, bitten through at the rim."""
    s, noise = Solid(), Noise(77)
    H, neck, waist, c, n, rows = 7600., 5700., 1430., 3900., 44, 15
    R = lambda z: waist * math.sqrt(1 + ((z - neck) / c) ** 2)

    def rim(t):
        d = abs((t - 1.1 + math.pi) % (2 * math.pi) - math.pi)
        return H - 2500 * max(0, 1 - d / .82) ** .8 - 420 * noise(math.cos(t) * 3 + 9, math.sin(t) * 3) * (1.6 if d < 1.2 else .16)
    Z0 = 620.
    for i in range(n):
        t0, t1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        e0, e1 = rim(t0), rim(t1)
        for k in range(rows):
            z = [Z0 + (H - Z0) * j / rows for j in (k, k + 1)]
            q = [(t0, min(z[0], e0)), (t1, min(z[0], e1)), (t1, min(z[1], e1)), (t0, min(z[1], e0))]
            if q[0][1] >= e0 and q[1][1] >= e1:
                continue
            out = [(R(v) * math.cos(t), R(v) * math.sin(t), v) for t, v in q]
            ins = [((R(v) - 34) * math.cos(t), (R(v) - 34) * math.sin(t), v) for t, v in q]
            nm = [unit((math.cos(t), math.sin(t), -(v - neck) * waist * waist / (c * c) / R(v))) for t, v in q]
            tone = shade(PALE, .92 + .16 * noise(i * .7, k * .9))
            m = unit((math.cos((t0 + t1) / 2), math.sin((t0 + t1) / 2), 0))
            s.poly(out, tone, m, nm)
            s.poly(ins, shade(CON, .7), mul(m, -1), [mul(v, -1) for v in nm])
        s.poly([(R(v) * math.cos(t), R(v) * math.sin(t), v) for t, v in ((t0, e0), (t1, e1))] + [((R(v) - 34) * math.cos(t), (R(v) - 34) * math.sin(t), v) for t, v in ((t1, e1), (t0, e0))], shade(CON, 1.1), (0, 0, 1))
        a, r = (t0 + t1) / 2, R(Z0)                       # raking legs
        for g in (t0, t1):
            s.beam((r * 1.045 * math.cos(a), r * 1.045 * math.sin(a), 0), (r * math.cos(g), r * math.sin(g), Z0), 52, 52, shade(CON, .8), ends=False)
    s.tube((0, 0, Z0 - 50), (0, 0, Z0 + 40), R(Z0) + 26, R(Z0) + 26, n, shade(CON, 1.05), caps=False)
    s.tube((0, 0, 0), (0, 0, 150), R(Z0) * 1.1, R(Z0) * 1.1, n, shade(CON, .7))
    return s


def lattice(s, a, b, w0, w1, steps, chord, col, faces=4):
    """Square lattice mast or jib between two points."""
    z = unit(sub(b, a))
    x = unit((z[1], -z[0], 0)) if abs(z[2]) < .95 else (1, 0, 0)
    y = (z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0])
    at = lambda t, i: add(mix(a, b, t), add(mul(x, (w0 + (w1 - w0) * t) * .5 * (1 if i in (0, 1) else -1)), mul(y, (w0 + (w1 - w0) * t) * .5 * (1 if i in (0, 3) else -1))))
    for i in range(4):
        s.beam(at(0, i), at(1, i), chord, chord, col, ends=False)
    for k in range(steps):
        t0, t1 = k / steps, (k + 1) / steps
        for i in range(faces):
            j = (i + 1) % 4
            s.beam(at(t0, i if k % 2 else j), at(t1, j if k % 2 else i), chord * .55, chord * .55, col, ends=False)
            s.beam(at(t1, i), at(t1, j), chord * .55, chord * .55, col, ends=False)


def crane():
    s, c = Solid(), (.36, .20, .055)
    lattice(s, (0, 0, 0), (0, 0, 5300), 250, 250, 20, 36, c)
    s.box((-190, -190, 5300), (190, 190, 5420), STEEL)
    s.box((140, -330, 5330), (330, -150, 5610), shade(PALE, .7))
    lattice(s, (100, 0, 5560), (4300, 0, 5790), 210, 130, 22, 30, c)
    lattice(s, (-100, 0, 5560), (-1450, 0, 5560), 210, 190, 7, 30, c)
    lattice(s, (0, 0, 5420), (0, 0, 6350), 190, 50, 5, 18, c)
    s.box((-1500, -150, 5230), (-1060, 150, 5600), shade(CON, .8))
    for x in (1500, 3300):
        s.beam((0, 0, 6340), (x, 0, 5680 + x * .05), 10, 10, STEEL, ends=False)
    s.beam((0, 0, 6340), (-1300, 0, 5640), 10, 10, STEEL, ends=False)
    s.beam((2900, 0, 5650), (2900, 0, 3100), 9, 9, STEEL, ends=False)
    s.box((2860, -40, 2960), (2940, 40, 3110), RUST)
    s.box((-330, -330, 0), (330, 330, 120), CON)
    return s


def gasholder():
    """Guide frame of a gasholder with the bell sunk and torn."""
    s, n, R, H = Solid(), 16, 2100., 4300.
    P = lambda i, z, r=R: (r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z)
    fallen = {4: .52, 5: .30, 6: .74}
    for i in range(n):
        h = H * fallen.get(i, 1)
        lattice(s, P(i, 0), P(i, h), 120, 84, max(4, int(12 * h / H)), 20, RUST, 4)
        for k, z in enumerate((1080, 2160, 3240, 4250)):
            j = (i + 1) % n
            if z <= H * min(fallen.get(i, 1), fallen.get(j, 1)):
                s.beam(P(i, z), P(j, z), 34, 34, RUST, ends=False)
                s.beam(P(i, z - 130), P(j, z - 130), 26, 26, RUST, ends=False)
                for q in range(5):
                    s.beam(mix(P(i, z - 130 * (q % 2)), P(j, z - 130 * (q % 2)), q / 5), mix(P(i, z - 130 * ((q + 1) % 2)), P(j, z - 130 * ((q + 1) % 2)), (q + 1) / 5), 14, 14, RUST, ends=False)
                if k and (i + k) % 3 == 0:
                    s.beam(P(i, z - 1080), P(j, z), 12, 12, STEEL, ends=False)
    m = 32
    for i in range(m):                                    # the sunk bell and its crown
        a, b = 2 * math.pi * i / m, 2 * math.pi * (i + 1) / m
        q = lambda t, r, z: (r * math.cos(t), r * math.sin(t), z)
        col = shade(RUST, .9 if i % 2 else 1.15)
        s.poly((q(a, 1950, 0), q(b, 1950, 0), q(b, 1950, 940), q(a, 1950, 940)), col, unit(q((a + b) / 2, 1, 0)), (q(a, 1, 0), q(b, 1, 0), q(b, 1, 0), q(a, 1, 0)))
        for r0, r1, z0, z1 in ((1950, 1250, 940, 1120), (1250, 520, 1120, 1190)):
            if not (2 < i < 7 and r1 < 1000):
                s.poly((q(a, r0, z0), q(b, r0, z0), q(b, r1, z1), q(a, r1, z1)), shade(col, 1.1), unit(add(q((a + b) / 2, .2, 0), (0, 0, 1))))
    return s


def pylon():
    s = Solid()
    lattice(s, (0, 0, 0), (0, 0, 2900), 760, 210, 9, 32, STEEL)
    lattice(s, (0, 0, 2900), (0, 0, 5200), 210, 90, 10, 26, STEEL)
    for z, w in ((3150, 980), (3950, 1220), (4700, 860)):
        for g in (-1, 1):
            for e in (-1, 1):
                s.beam((0, e * 80, z), (0 + g * w, 0, z + 60), 15, 15, STEEL, ends=False)
            s.beam((0, 0, z + 330), (g * w, 0, z + 60), 13, 13, STEEL, ends=False)
            s.beam((g * w, 0, z + 60), (g * w, 0, z - 130), 16, 16, shade(PALE, .6), ends=False)
    return s


KIT = {
    'EstateLong': estate_long, 'EstateSlab': estate_slab, 'EstatePoint': estate_point, 'TowerOffice': tower_office, 'TowerFin': tower_fin,
    'Works': works, 'Cooling': cooling, 'Stack': stack, 'StackBroken': stack_broken, 'Gasholder': gasholder, 'Crane': crane, 'Pylon': pylon,
}
