"""Seeded, seamlessly tiling noise for the world materials. Needs Pillow only.

T_Weather.png  R broad stains   G rain streaks (vertical)   B chips and speckle   A drifts
T_Cloud.png    R cloud body     G cloud detail              B high wisps
Original procedural work, no third-party images.
"""
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageFilter, ImageMath, ImageOps

HERE = Path(__file__).resolve().parent / 'Maps'
SIDE = 1024
rng = random.Random(41073)


def layer(nx, ny):
    """One octave of smooth noise that wraps on both axes."""
    grid = Image.frombytes('L', (nx, ny), rng.randbytes(nx * ny))
    pad = Image.new('L', (nx * 3, ny * 3))
    for i in range(3):
        for j in range(3):
            pad.paste(grid, (i * nx, j * ny))
    big = pad.convert('F').resize((SIDE * 3, SIDE * 3), Image.BICUBIC) if nx * ny <= 4096 else None
    if big is None:
        # Large grids: only stretch the middle tile plus a margin.
        m = 4
        crop = pad.crop((nx - m, ny - m, 2 * nx + m, 2 * ny + m)).convert('F')
        sx, sy = SIDE / nx, SIDE / ny
        big = crop.resize((round((nx + 2 * m) * sx), round((ny + 2 * m) * sy)), Image.BICUBIC)
        return big.crop((round(m * sx), round(m * sy), round(m * sx) + SIDE, round(m * sy) + SIDE))
    return big.crop((SIDE, SIDE, SIDE * 2, SIDE * 2))


def fbm(nx, ny, octaves, fall=.5, ridged=False):
    total, weight, amp = None, 0., 1.
    for _ in range(octaves):
        o = layer(nx, ny)
        if ridged:
            o = o.point(lambda v: v * 1. + 0.)
            o = ImageMath.lambda_eval(lambda a: 255 - abs(a['x'] - 127.5) * 2, x=o)
        o = o.point(lambda v, a=amp: v * a + 0.)
        total = o if total is None else ImageMath.lambda_eval(lambda a: a['x'] + a['y'], x=total, y=o)
        weight += amp
        amp *= fall
        nx, ny = min(nx * 2, SIDE), min(ny * 2, SIDE)
    return total.point(lambda v: v * (1 / weight) + 0.)


def level(im):
    """Stretch to the full range so the shader thresholds behave."""
    flat = im.point(lambda v: v * 1. + 0.).convert('L')
    return ImageOps.autocontrast(flat, cutoff=.4)


def wrap_filter(im, f, m=48):
    big = Image.new('L', (SIDE + 2 * m,) * 2)
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            big.paste(im, (m + i * SIDE, m + j * SIDE))
    return big.filter(f).crop((m, m, m + SIDE, m + SIDE))


def main():
    HERE.mkdir(exist_ok=True)
    stains = level(fbm(5, 5, 6, .56))
    # Long vertical runs, broken up by a broad mask so they start at different heights.
    runs = ImageChops.multiply(level(fbm(150, 5, 3, .6)), level(fbm(26, 3, 4, .55)))
    runs = level(ImageChops.multiply(runs, level(fbm(7, 4, 4))))
    chips = level(fbm(90, 90, 4, .7))
    chips = ImageChops.lighter(chips, wrap_filter(level(fbm(260, 260, 2, .6)), ImageFilter.GaussianBlur(.8)).point(lambda v: int(v * .86)))
    drifts = level(fbm(4, 7, 5, .47))
    Image.merge('RGBA', (stains, runs, chips, drifts.point(lambda v: max(v, 3)))).save(HERE / 'T_Weather.png')
    body = level(fbm(5, 5, 7, .52))
    detail = level(fbm(17, 17, 6, .58, ridged=True))
    wisps = level(fbm(4, 22, 6, .55))
    Image.merge('RGB', (body, detail, wisps)).save(HERE / 'T_Cloud.png')
    for n in ('T_Weather.png', 'T_Cloud.png'):
        im = Image.open(HERE / n)
        print(n, im.size, im.mode, im.getextrema())


if __name__ == '__main__':
    main()
