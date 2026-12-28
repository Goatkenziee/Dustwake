"""The photo scans as Unreal wants them, small enough to travel: plain JPEG files that the editor imports as they are.

  python3 Art/World/pictures.py            (needs Supply/scans: python3 Art/World/supply.py mirror)

  Saved/World/picture/<name>_C.jpg   colour, already darkened a little in its own cracks (sRGB)
                      <name>_S.jpg   normal x, normal y (green downwards), roughness (linear)
                      <name>_H.jpg   height, around the middle of the scan's own range (linear); only for what walls and floors are made of
                      means.json     average colour and roughness of every set
  Saved/World/skin/<file>.jpg        the pictures of the scanned furniture, no larger than one can see

The same sets with the same treatment as in the browser preview (Bench/web/scans.py), so that both show the same building.
"""
import importlib.util
import json
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image, ImageEnhance

Image.MAX_IMAGE_PIXELS = None
ROOT = Path(__file__).resolve().parents[2]


def tool(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    m = importlib.util.module_from_spec(spec)
    sys.modules[name] = m
    spec.loader.exec_module(m)
    return m


scans, surfaces = tool('page_scans', 'Bench/web/scans.py'), tool('world_surfaces', 'Art/World/surfaces.py')     # Art/World has a scans.py too, and that one is a script
relabel = tool('relabel', 'Art/World/relabel.py')                               # our own signs instead of those of the place a thing was scanned in

SUPPLY, OUT, SKIN = ROOT / 'Supply/scans', ROOT / 'Saved/World/picture', ROOT / 'Saved/World/skin'
SIDE, HIGH = 2048, 1024
LARGE = scans.BIG                                                                # furniture one stands right in front of


def save(im, path, quality, fine=False):
    im.save(path, quality=quality, subsampling=0 if fine else 2, optimize=True)


def sized(im, n):
    return im if im.size == (n, n) else im.resize((n, n), Image.LANCZOS)


def surface(job):
    """One set of pictures that repeats. Returns its averages."""
    name, scan, high = job
    c, m, h, arm = (scans.open_(scan, k, 'L' if k == 'H' else 'RGB') for k in ('C', 'N', 'H', 'ARM'))
    if arm:
        ao, r, _ = arm.split()
        c = scans.shade(c, ao)
    else:
        r = scans.open_(scan, 'R', 'L') or scans.open_(scan, 'C', 'L')
        ao = scans.open_(scan, 'AO', 'L')
        c = scans.shade(c, ao) if ao else c
    if m is None:
        x = y = Image.new('L', (SIDE, SIDE), 128)
    else:
        x, y, _ = m.split()
    c, r = sized(c.convert('RGB'), SIDE), sized(r, SIDE)
    save(c, OUT / f'{name}_C.jpg', 90)
    save(Image.merge('RGB', (sized(x, SIDE), sized(y, SIDE), r)), OUT / f'{name}_S.jpg', 91, True)
    if high:
        save(sized(scans.even(h if h is not None else scans.open_(scan, 'O', 'L') or c.convert('L')).resize((HIGH, HIGH), Image.BICUBIC), HIGH) if h is None else level(h), OUT / f'{name}_H.jpg', 88)
    a = np.asarray(c.resize((256, 256), Image.BOX), 'f4') / 255
    lin = np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4).mean((0, 1))
    return name, [round(float(v), 5) for v in lin] + [round(float(np.asarray(r.resize((256, 256), Image.BOX), 'f4').mean() / 255), 4)]


def level(h):
    """Heights around the middle of their own range, so that one formula fits every scan (surfaces.py)."""
    a = np.asarray(h.convert('L').resize((HIGH, HIGH), Image.LANCZOS), 'f4')
    b = np.asarray(h.convert('L').resize((256, 256), Image.BOX), 'f4')
    return Image.fromarray(np.clip(127.5 + (a - b.mean()) / max(b.std(), 4.) * 42, 0, 255).astype('u1'))


def skin(job):
    src, name, kind, n, dull = job
    im = relabel.open_(src).convert('RGB')
    if max(im.size) > n:
        im = im.resize((n * im.size[0] // max(im.size), n * im.size[1] // max(im.size)), Image.LANCZOS)
    if dull < 1:                                                                 # new goods from the studio that nobody has left lying in a wet hall for forty years
        im = ImageEnhance.Brightness(ImageEnhance.Color(im).enhance(dull)).enhance(.84)
    save(im, SKIN / f'{name}.jpg', {'colour': 88, 'normal': 91, 'mask': 86}[kind], kind != 'colour')
    return name


def sets():
    """name -> (scan, does it need its height)"""
    walls = surfaces.names()
    o = {n: (n, True) for n in walls}
    for name, scan in scans.STUFF:
        o.setdefault(name, (scan, False))
    o.setdefault('concrete_wall_008', ('concrete_wall_008', True))
    return o


def skins():
    """file stem -> job, the largest size anybody asks for"""
    book, o = json.loads((ROOT / 'Saved/World/scan/pieces.json').read_text('utf-8')), {}
    for piece, p in book.items():
        big = max(p['high'][k] - p['low'][k] for k in range(3))
        n = 2048 if piece in LARGE and big > 120 else 1024 if big > 45 or piece in LARGE else 512
        for m in p['materials']:
            for key, kind in (('color', 'colour'), ('normal', 'normal'), ('arm', 'mask'), ('glow', 'colour')):
                if m[key]:
                    stem = Path(m[key]).stem.replace('_2k', '')
                    dull = next((v for w, v in scans.DULL.items() if w in stem), 1.) if key == 'color' else 1.
                    was = o.get(stem)
                    o[stem] = (str(SUPPLY / m[key]), stem, kind, max(n if key != 'glow' else 512, was[3] if was else 0), dull)
    return o


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    SKIN.mkdir(parents=True, exist_ok=True)
    book = OUT / 'means.json'
    known = json.loads(book.read_text('utf-8')) if book.exists() else {}
    todo = [(n, s, h) for n, (s, h) in sets().items() if n not in known or not (OUT / f'{n}_S.jpg').exists() or h and not (OUT / f'{n}_H.jpg').exists()]
    with ProcessPoolExecutor(4) as pool:
        for n, mean in pool.map(surface, todo):
            known[n] = mean
        list(pool.map(skin, [j for j in skins().values() if not (SKIN / f'{j[1]}.jpg').exists()]))
    book.write_text(json.dumps(known, indent=0, sort_keys=True), 'utf-8')
    size = lambda d: sum(f.stat().st_size for f in d.iterdir()) / 1e6
    print(f'pictures: {len(known)} sets {size(OUT):.0f} MB, {len(list(SKIN.glob("*.jpg")))} skins {size(SKIN):.0f} MB')


if __name__ == '__main__':
    main()
