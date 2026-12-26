"""Our own signs on scanned things. A scan brings the lettering of the place it was found in, sometimes with the name of a real company:
that has no business in Saint Cecilia. Whoever opens a picture of a scan opens it through open_(), and gets it with our lettering on it.

  python3 -I Art/World/relabel.py OUT.jpg            shows every changed picture, before and after

Only scans whose licence allows changes (CC0) may be changed here. Letters: Barlow Condensed and Courier Prime (SIL Open Font License)."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
TYPE = ROOT / 'Content/Type'


def face(name, size):
    return ImageFont.truetype(str(TYPE / f'{name}.ttf'), size)


def noise(w, h, seed, cells):
    """Soft blotches between 0 and 1, one layer per number in cells."""
    r, a = np.random.default_rng(seed), np.zeros((h, w), 'f4')
    for i, c in enumerate(cells):
        s = Image.fromarray((r.random((max(2, h // c), max(2, w // c))) * 255).astype('u1')).resize((w, h), Image.BICUBIC)
        a += np.asarray(s, 'f4') / 255 / (i + 1)
    a -= a.min()
    return a / a.max()


def healed(im, box, bad, soft):
    """Fills what `bad` marks inside the box with what lies around it."""
    a = np.asarray(im.crop(box), 'f4')
    m = np.asarray(Image.fromarray((bad * 255).astype('u1')).filter(ImageFilter.MaxFilter(13)), 'f4') / 255
    keep = 1 - m
    bell = np.exp(-.5 * (np.arange(-3 * soft, 3 * soft + 1) / soft) ** 2)
    bell /= bell.sum()

    def blur(x):
        for k in (0, 1):
            x = np.apply_along_axis(lambda v: np.convolve(np.pad(v, 3 * soft, 'edge'), bell, 'valid'), k, x)
        return x

    tiny = 2e-3                                                                                     # far from anything that is kept: the mean of it
    w = blur(keep) + tiny
    fill = np.dstack([(blur(a[:, :, k] * keep) + tiny * (a[:, :, k] * keep).sum() / max(1., keep.sum())) / w for k in range(3)])
    edge = np.asarray(Image.fromarray((m * 255).astype('u1')).filter(ImageFilter.GaussianBlur(2)), 'f4')[:, :, None] / 255
    im.paste(Image.fromarray(np.clip(a * (1 - edge) + fill * edge, 0, 255).astype('u1')), box[:2])


PLATE, LABEL = (8, 8, 652, 280), (388, 1197, 869, 1379)


def letters(im):
    """Where the old lettering of the plate was: grey on red."""
    a = np.asarray(im.crop(PLATE), 'f4')
    return (np.minimum(a[:, :, 1], a[:, :, 2]) > a[:, :, 0] * .42).astype('f4')


def body(im):
    im = im.convert('RGB')
    healed(im, PLATE, letters(im), 26)
    # The plate: one word, painted through a stencil, chipped by years of trolleys.
    w, h = PLATE[2] - PLATE[0], PLATE[3] - PLATE[1]
    m = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(m)
    f = face('BarlowCondensed-Bold', 168)
    x = 96
    for c in 'FIRE':
        d.text((x, 134), c, 255, f, anchor='lm')
        x += 146 - (54 if c == 'I' else 0)
    for y in (40, 214):
        d.rectangle((30, y, w - 30, y + 8), 255)
    chips = noise(w, h, 5, (46, 15, 6, 3))
    a = np.asarray(m, 'f4') / 255 * np.clip((chips - .30) * 14, 0, 1)
    tone = np.array([206, 197, 178], 'f4') * (.80 + .3 * noise(w, h, 9, (60, 9)))[:, :, None]
    under = np.asarray(im.crop(PLATE), 'f4')
    im.paste(Image.fromarray(np.clip(under * (1 - a[:, :, None]) + tone * a[:, :, None], 0, 255).astype('u1')), PLATE[:2])
    im.paste(label(), LABEL[:2])
    return im


def label():
    """The paper on the bottle: how to use it, and whose it is."""
    w, h, k = LABEL[2] - LABEL[0], LABEL[3] - LABEL[1], 3
    im = Image.new('RGB', (w * k, h * k), (221, 212, 190))
    d = ImageDraw.Draw(im)
    ink, red = (34, 30, 28), (142, 32, 26)
    b, s, t = (lambda z: face('BarlowCondensed-Bold', z * k)), (lambda z: face('BarlowCondensed-SemiBold', z * k)), (lambda z: face('CourierPrime-Bold', z * k))
    d.rectangle((3 * k, 3 * k, (w - 4) * k, (h - 4) * k), outline=ink, width=k + 1)
    d.rectangle((9 * k, 9 * k, 158 * k, 34 * k), red)
    d.text((83 * k, 22 * k), 'IF IT BURNS', (226, 216, 194), b(20), anchor='mm')
    for i, line in enumerate(('1  PULL THE RING', '2  AIM AT THE FOOT', '3  PRESS, AND SWEEP', '4  THEN RUN')):
        d.text((14 * k, (52 + 31 * i) * k), line, ink, s(19), anchor='lm')
    d.rectangle((167 * k, 9 * k, 336 * k, 92 * k), ink)
    d.text((251 * k, 36 * k), 'SAINT CECILIA', (226, 216, 194), b(29), anchor='mm')
    d.text((251 * k, 68 * k), 'HOSPITAL STORES', (190, 160, 96), s(18), anchor='mm')
    d.text((251 * k, 114 * k), 'DRY POWDER', ink, b(26), anchor='mm')
    d.text((251 * k, 147 * k), 'NOT FOR ELECTRIC BEDS', red, s(15), anchor='mm')
    d.line((345 * k, 12 * k, 345 * k, (h - 12) * k), ink, k)
    d.text((408 * k, 30 * k), 'BOTTLE', ink, s(17), anchor='mm')
    d.text((408 * k, 75 * k), '41', red, b(62), anchor='mm')
    d.line((356 * k, 118 * k, 460 * k, 118 * k), ink, k)
    d.text((408 * k, 137 * k), 'to be weighed', ink, t(12), anchor='mm')
    d.text((408 * k, 154 * k), 'by the porter', ink, t(12), anchor='mm')
    im = im.resize((w, h), Image.LANCZOS)
    a = np.asarray(im, 'f4') * (.78 + .26 * noise(w, h, 21, (70, 18, 5)))[:, :, None]
    old = np.clip((noise(w, h, 33, (24, 7, 3)) - .80) * 9, 0, 1)[:, :, None]                    # rubbed through to the red
    return Image.fromarray(np.clip(a * (1 - old) + np.array([120, 34, 26], 'f4') * old, 0, 255).astype('u1'))


def flat(im):
    """Relief and shine of the plate: the old letters stood in both."""
    im = im.convert('RGB')
    c = Image.open(ROOT / 'Supply/scans/korean_fire_extinguisher_01/textures/korean_fire_extinguisher_01_body_diff_2k.jpg').convert('RGB')
    healed(im, PLATE, letters(c), 14)
    return im


def card(im):
    """The card of the inspections. Its back is clean: that is what the new front is made of."""
    im = im.convert('RGB')
    x0, y0, x1, y1 = 111, 116, 890, 1262
    blank = im.crop((1100, 770, 1920, 1930)).resize((x1 - x0, y1 - y0), Image.LANCZOS)
    m = Image.new('L', blank.size, 0)
    ImageDraw.Draw(m).rectangle((10, 10, blank.size[0] - 11, blank.size[1] - 11), 255)
    im.paste(blank, (x0, y0), m.filter(ImageFilter.GaussianBlur(6)))
    d = ImageDraw.Draw(im)
    ink, red, pencil = (44, 40, 38), (150, 40, 34), (62, 66, 84)
    b, s, t = face('BarlowCondensed-Bold', 84), face('BarlowCondensed-SemiBold', 44), face('CourierPrime-Bold', 50)
    d.rectangle((x0, y0, x1, y1), outline=red, width=16)
    d.rectangle((x0, y0, x1, y0 + 138), red)
    d.text(((x0 + x1) // 2, y0 + 70), 'LOOKED AT', (224, 216, 200), b, anchor='mm')
    cols = (x0 + 24, x0 + 240, x0 + 500, x1 - 24)
    top = y0 + 160
    for i, word in enumerate(('DAY', 'BY', 'STATE')):
        d.text((cols[i] + 16, top + 34), word, ink, s, anchor='lm')
    rows = (('4 / 3', 'ILO', 'good'), ('3 / 4', 'ILO', 'good'), ('3 / 5', 'JUNE', 'good'), ('5 / 6', 'JUNE', 'good'), ('3 / 7', 'LEV', 'light'),
            ('7 / 8', 'VENA', 'filled'), ('5 / 9', 'MARA', 'good'), ('4 / 10', 'C.', 'good'), ('2 / 11', 'C.', 'good'), ('6 / 12', 'C.', 'good'))
    r = np.random.default_rng(4)
    for k in range(len(rows) + 2):
        y = top + 68 + 76 * k
        d.line((cols[0], y, cols[3], y), ink, 3)
        if k < len(rows):
            for i in range(3):
                dx, dy = r.integers(-6, 7), r.integers(-4, 5)
                d.text((cols[i] + 18 + dx, y + 40 + dy), rows[k][i], pencil, t, anchor='lm')
    for x in cols:
        d.line((x, top, x, top + 68 + 76 * (len(rows) + 1)), ink, 3)
    box = (x0, y0, x1 + 1, y1 + 1)
    a = np.asarray(im.crop(box), 'f4')
    n = noise(a.shape[1], a.shape[0], 12, (160, 40, 12))
    im.paste(Image.fromarray(np.clip(a * (.86 + .18 * n)[:, :, None], 0, 255).astype('u1')), (x0, y0))
    ImageDraw.Draw(im).ellipse((151, 66, 223, 138), (0, 0, 0))                                      # the hole for the string goes through everything
    return im


NAME, DIAL = (1018, 1500, 1076, 1692), (500, 1218, 618, 1322)


def bright(box):
    """Where the old name stood on the back of the television: light on dark."""
    c = Image.open(ROOT / 'Supply/scans/Television_01/textures/Television_01_diff_2k.jpg').convert('L').crop(box)
    a = np.asarray(c, 'f4')
    a = (a > np.median(a) + 22).astype('f4')
    a[:, :6] = a[:, -6:] = 0                                                                        # the edge of the small plate stays
    return a


def television(im):
    """The plate on its back: whose set this is, instead of a maker's name."""
    im = im.convert('RGB')
    healed(im, NAME, bright(NAME), 14)
    w, h, k = NAME[3] - NAME[1], NAME[2] - NAME[0], 3
    m = Image.new('L', (w * k, h * k), 0)
    d = ImageDraw.Draw(m)
    d.text((w * k // 2, 20 * k), 'SAINT CECILIA', 255, face('BarlowCondensed-Bold', 25 * k), anchor='mm')
    d.text((w * k // 2, 40 * k), 'DAY ROOM. OFF AT NINE.', 225, face('BarlowCondensed-SemiBold', 14 * k), anchor='mm')
    m = m.resize((w, h), Image.LANCZOS).rotate(90, expand=True)
    a = np.asarray(m, 'f4')[:, :, None] / 255 * np.clip((noise(m.size[0], m.size[1], 3, (14, 5, 2)) - .22) * 9, .15, 1)[:, :, None]
    u = np.asarray(im.crop(NAME), 'f4')
    im.paste(Image.fromarray(np.clip(u * (1 - a) + np.array([196, 190, 174], 'f4') * a, 0, 255).astype('u1')), NAME[:2])
    return im


def plain(im):
    """Shine of that plate without the old name."""
    im = im.convert('RGB')
    healed(im, NAME, bright(NAME), 14)
    return im


def clock(im):
    im = im.convert('RGB')
    x0, y0, x1, y1 = DIAL
    clean = im.crop((x0, y1 + 8, x1, y1 + 8 + y1 - y0))                                             # clean paper from just below
    m = Image.new('L', clean.size, 0)
    ImageDraw.Draw(m).rectangle((5, 5, clean.size[0] - 6, clean.size[1] - 6), 255)
    im.paste(clean, (x0, y0), m.filter(ImageFilter.GaussianBlur(3)))
    d = ImageDraw.Draw(im)
    d.text(((x0 + x1) // 2, 1256), 'SAINT', (38, 36, 34), face('BarlowCondensed-Bold', 33), anchor='mm')
    d.text(((x0 + x1) // 2, 1287), 'CECILIA', (38, 36, 34), face('BarlowCondensed-Bold', 33), anchor='mm')
    return im


def stamp(im, box, lines, tone, seed, down=False, worn=.30):
    """Lettering through a stencil, chipped by the years. lines: (text, face, size, middle of the line in px from the top). down: it reads from top to bottom."""
    w, h = box[2] - box[0], box[3] - box[1]
    if down:
        w, h = h, w
    m = Image.new('L', (w * 3, h * 3), 0)
    d = ImageDraw.Draw(m)
    for text, name, size, y in lines:
        if text is None:                                                                            # a rule: size = its thickness, name = (from, to)
            d.rectangle((name[0] * 3, y * 3, name[1] * 3, (y + size) * 3), 255)
        else:
            d.text((w * 3 // 2, y * 3), text, 255, face(name, size * 3), anchor='mm')
    m = m.resize((w, h), Image.LANCZOS)
    chips = Image.fromarray((np.clip((noise(w, h, seed, (28, 9, 4, 2)) - worn) * 11, 0, 1) * 255).astype('u1'))
    a = np.asarray(m, 'f4') / 255 * (np.asarray(chips, 'f4') / 255)
    if down:
        a = np.rot90(a, -1)
    a = a[:, :, None] * .92
    under = np.asarray(im.crop(box), 'f4')
    light = .82 + .30 * noise(under.shape[1], under.shape[0], seed + 1, (40, 8))[:, :, None]
    im.paste(Image.fromarray(np.clip(under * (1 - a) + np.array(tone, 'f4') * light * a, 0, 255).astype('u1')), box[:2])


CRATE = ((1268, 556, 1392, 812), (1290, 1940, 1540, 2042))                                          # the name stands on it twice, once lying down


def crate(im):
    im = im.convert('RGB')
    for box, down in zip(CRATE, (True, False)):
        a = np.asarray(im.crop(box), 'f4')
        healed(im, box, ((a[:, :, 2] > 66) & (a[:, :, 0] - a[:, :, 2] < 52)).astype('f4'), 16)
        s = 112 if down else 100
        stamp(im, box, (('SAINT', 'BarlowCondensed-Bold', 25, s * .15), ('CECILIA', 'BarlowCondensed-Bold', 66, s * .50), ('STORES', 'BarlowCondensed-Bold', 23, s * .86), (None, (36, 84), 3, s * .86 - 1), (None, (168, 216), 3, s * .86 - 1)), (158, 146, 134), 71 + down, down)
    return im


GAS, GASNAME = (560, 1010, 945, 1215), (520, 940, 880, 1290)


def maker(box):
    """The maker's sign and the small print on the bottle: everything in the box that is not red."""
    c = np.asarray(Image.open(ROOT / 'Supply/scans/propane_tank/textures/propane_tank_diff_2k.jpg').convert('RGB').crop(box), 'f4')
    return (c[:, :, 0] - np.maximum(c[:, :, 1], c[:, :, 2]) < 62).astype('f4')


def bottle(im):
    im = im.convert('RGB')
    healed(im, GAS, maker(GAS), 14)
    stamp(im, GASNAME, (('GAS', 'BarlowCondensed-Bold', 215, 120), ('IT HATES A SPARK', 'BarlowCondensed-Bold', 50, 262), (None, (20, 330), 7, 308)), (206, 196, 172), 81, True, .27)
    return im


def bottle_flat(im):
    im = im.convert('RGB')
    healed(im, GAS, maker(GAS), 14)
    return im


SIGNS = {
    'korean_fire_extinguisher_01_body_diff_2k': body, 'korean_fire_extinguisher_01_body_nor_gl_2k': flat, 'korean_fire_extinguisher_01_body_arm_2k': flat,
    'korean_fire_extinguisher_01_paper_diff_2k': card,
    'Television_01_diff_2k': television, 'Television_01_arm_2k': plain, 'wall_clock_diff_2k': clock,
    'plastic_crate_01_diff_2k': crate, 'propane_tank_diff_2k': bottle, 'propane_tank_nor_gl_2k': bottle_flat,
}


def open_(path):
    path = Path(path)
    im = Image.open(path)
    return SIGNS[path.stem](im) if path.stem in SIGNS else im


if __name__ == '__main__':
    todo = [p for p in sorted((ROOT / 'Supply/scans').glob('*/textures/*.jpg')) if p.stem in SIGNS]
    sheet = Image.new('RGB', (900 * len(todo), 1800))
    for i, p in enumerate(todo):
        sheet.paste(Image.open(p).convert('RGB').resize((900, 900), Image.LANCZOS), (900 * i, 0))
        sheet.paste(open_(p).convert('RGB').resize((900, 900), Image.LANCZOS), (900 * i, 900))
    sheet.save(sys.argv[1], quality=92)
    print(len(todo), 'pictures with our own signs')
