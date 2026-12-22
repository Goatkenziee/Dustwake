"""Pack surface maps for the world materials. Needs Pillow only.

    python surfaces.py SUPPLY_FOLDER

Each surface becomes two images, so a layer costs two texture reads instead of three:
    T_<Name>_C.png   colour, sRGB
    T_<Name>_S.png   linear: R,G normal x,y (DirectX)   B roughness   A height
Sources: Poly Haven CC0 photo scans in SUPPLY_FOLDER, the project's own Art/cement.png and Art/road.png,
and procedural sand and crack maps made here.
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageMath, ImageOps

import weather

ART = Path(__file__).resolve().parents[1]
OUT = Path(__file__).resolve().parent / 'Maps'
E = ImageMath.lambda_eval


def flt(im):
    return im.convert('L').convert('F')



def soft(im, r):
    m = int(r * 3) + 2
    w, h = im.size
    big = Image.new('L', (w + 2 * m, h + 2 * m))
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            big.paste(im, (m + i * w, m + j * h))
    return big.filter(ImageFilter.GaussianBlur(r)).crop((m, m, m + w, m + h))


def relief(im, radius):
    """Height from brightness: fine detail kept, slow stains removed."""
    return ImageOps.autocontrast(E(lambda a: a['x'] - a['y'] + 128, x=flt(im), y=flt(soft(im.convert('L'), radius))).convert('L'), cutoff=.2)


def normal(h, strength):
    f = flt(h)
    dx = E(lambda a: a['b'] - a['c'], b=ImageChops.offset(f, 1, 0), c=ImageChops.offset(f, -1, 0))
    dy = E(lambda a: a['b'] - a['c'], b=ImageChops.offset(f, 0, 1), c=ImageChops.offset(f, 0, -1))
    k = strength / 255.
    size = E(lambda a: (a['x'] * a['x'] * k * k + a['y'] * a['y'] * k * k + 1.) ** .5, x=dx, y=dy)
    one = lambda d: E(lambda a: a['x'] * k / a['s'] * 127.5 + 127.5, x=d, s=size).convert('L')
    return one(dx), one(dy)


def store(name, colour, nx, ny, rough, height):
    colour.convert('RGB').save(OUT / f'T_{name}_C.png')
    Image.merge('RGBA', (nx, ny, rough, height.point(lambda v: max(v, 3)))).save(OUT / f'T_{name}_S.png')
    print(name, colour.size)


def scan(supply, folder, name, side):
    d = supply / folder
    colour = Image.open(d / 'Diffuse.jpg').convert('RGB').resize((side, side), Image.LANCZOS)
    nx, ny, _ = Image.open(d / 'nor_dx.jpg').convert('RGB').resize((side, side), Image.LANCZOS).split()
    ao, rough, _ = Image.open(d / 'arm.jpg').convert('RGB').resize((side, side), Image.LANCZOS).split()
    height = ImageChops.multiply(relief(colour, side / 40), ao)
    store(name, colour, nx, ny, rough, ImageOps.autocontrast(height, cutoff=.3))


def photo(path, name, side, strength, rough_lo, rough_hi):
    colour = Image.open(path).convert('RGB').resize((side, side), Image.LANCZOS)
    height = relief(colour, side / 60)
    nx, ny = normal(soft(height, .6), strength)
    lum = colour.convert('L')
    rough = lum.point(lambda v: int(rough_lo + (rough_hi - rough_lo) * v / 255))
    store(name, colour, nx, ny, rough, height)


def tint(im, dark, light):
    return Image.merge('RGB', [im.point(lambda v, a=a, b=b: int(a + (b - a) * v / 255)) for a, b in zip(dark, light)])


def sand():
    weather.rng.seed(90417)
    ripple = weather.level(weather.fbm(7, 46, 4, .52))
    grain = weather.level(weather.fbm(256, 256, 3, .8))
    lumps = weather.level(weather.fbm(22, 22, 5, .6))
    h = E(lambda a: a['r'] * .50 + a['l'] * .36 + a['g'] * .14, r=flt(ripple), l=flt(lumps), g=flt(grain)).convert('L')
    h = ImageOps.autocontrast(h, cutoff=.2)
    shade = E(lambda a: a['h'] * .46 + a['g'] * .40 + a['l'] * .14, h=flt(h), g=flt(grain), l=flt(lumps)).convert('L')
    colour = tint(shade, (108, 94, 77), (186, 168, 141))
    draw = ImageDraw.Draw(colour)
    r = random.Random(5521)
    for _ in range(5200):                                   # grit
        x, y, s = r.randrange(1024), r.randrange(1024), r.choice((0, 0, 0, 1, 1, 2))
        t = r.randrange(58, 178)
        draw.ellipse((x - s, y - s, x + s, y + s), fill=(t, int(t * .94), int(t * .85)))
    nx, ny = normal(soft(h, .8), 5.5)
    store('Sand', colour, nx, ny, grain.point(lambda v: 214 + v * 34 // 255), h)


def cracks():
    """R long cracks   G crazing   B repair patches   A standing-water basins"""
    side = 2048
    r = random.Random(77031)
    long = Image.new('L', (side, side))
    d = ImageDraw.Draw(long)

    def line(p, q, w):
        for i in (-side, 0, side):
            for j in (-side, 0, side):
                if max(p[0], q[0]) + i > -9 and min(p[0], q[0]) + i < side + 9 and max(p[1], q[1]) + j > -9 and min(p[1], q[1]) + j < side + 9:
                    d.line((p[0] + i, p[1] + j, q[0] + i, q[1] + j), fill=255, width=w)

    def walk(x, y, a, n, w):
        import math
        for k in range(n):
            a += r.gauss(0, .34)
            s = r.uniform(9, 23)
            q = (x + math.cos(a) * s, y + math.sin(a) * s)
            line((x, y), q, max(1, round(w * (1 - k / n) + r.random() * .8)))
            x, y = q
            if n > 14 and r.random() < .07:
                walk(x, y, a + r.choice((-1, 1)) * r.uniform(.5, 1.3), n // 2, w * .7)

    for _ in range(26):
        walk(r.randrange(side), r.randrange(side), r.uniform(0, 6.28), r.randrange(40, 120), r.choice((2, 3, 4, 5)))
    craze = Image.new('L', (side, side))
    d = ImageDraw.Draw(craze)
    n, step = 46, side / 46
    pts = [[((i + r.uniform(-.42, .42)) * step, (j + r.uniform(-.42, .42)) * step) for i in range(n)] for j in range(n)]
    at = lambda i, j: (pts[j % n][i % n][0] + side * (i // n), pts[j % n][i % n][1] + side * (j // n))
    for j in range(n):
        for i in range(n):
            for q in (at(i + 1, j), at(i, j + 1)):
                if r.random() < .9:
                    p = at(i, j)
                    mid = ((p[0] + q[0]) / 2 + r.uniform(-9, 9), (p[1] + q[1]) / 2 + r.uniform(-9, 9))
                    w = r.choice((1, 2, 2, 3))
                    line(p, mid, w)
                    line(mid, q, w)
    patch = Image.new('L', (side, side))
    d = ImageDraw.Draw(patch)
    for _ in range(9):
        x, y, a, b = r.randrange(side), r.randrange(side), r.randrange(150, 520), r.randrange(110, 330)
        for i in (-side, 0, side):
            for j in (-side, 0, side):
                d.rectangle((x + i, y + j, x + a + i, y + b + j), fill=r.randrange(150, 255))
    weather.rng.seed(11833)
    pool = weather.level(weather.fbm(6, 6, 4, .42)).resize((side, side), Image.BICUBIC)
    Image.merge('RGBA', (soft(long, .7), soft(craze, .7), soft(patch, 2.2), pool.point(lambda v: max(v, 3)))).save(OUT / 'T_Cracks.png')
    print('Cracks', side)


def main():
    supply = Path(sys.argv[1])
    OUT.mkdir(exist_ok=True)
    scan(supply, 'cracked_concrete_wall', 'Plaster', 1024)
    scan(supply, 'rusty_painted_metal', 'Paint', 1024)
    scan(supply, 'corrugated_iron_03', 'Sheet', 1024)
    scan(supply, 'concrete_debris', 'Gravel', 1024)
    scan(supply, 'road_damaged_2', 'Dirt', 1024)
    scan(supply, 'denim_fabric_04', 'Weave', 1024)
    photo(ART / 'cement.png', 'Form', 1024, 4.2, 150, 236)
    photo(ART / 'road.png', 'Road', 1024, 5.0, 176, 240)
    sand()
    cracks()


if __name__ == '__main__':
    main()
