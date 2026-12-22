"""Packs the scanned surfaces for Unreal: two textures per material instead of four.

  python Art/World/surfaces.py [NAME ...]

  <name>_C   colour, already darkened a little in its own cracks (sRGB)
  <name>_S   normal x, normal y, roughness, height (linear)

Reads Supply/scans/<set>/{C,N,ARM,H}.jpg, writes Saved/World/surface/*.png. Uses every core politely.
"""
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from PIL import Image, ImageChops, ImageStat

HERE = Path(__file__).resolve().parents[2]
OUT = HERE / 'Saved' / 'World' / 'surface'
# Big halls and floors seen at a flat angle keep 4K; everything else already beats the screen at 2K.
BIG = {'floor_tiles_06', 'hangar_concrete_floor', 'factory_wall', 'concrete_wall_008', 'damaged_concrete_floor', 'concrete_floor_painted'}


def names():
    text = (HERE / 'Art/World/Cecilia/surfaces.inl').read_text('utf-8')
    table = text[text.index('SURF[SURFACES]'):]
    found = []
    for a in re.findall(r'"([a-z0-9_]+)"', table):
        if a not in found:
            found.append(a)
    return found + [n for n in ('green_metal_rust', 'metal_plate', 'worn_cracked_plaster') if n not in found]  # details for the kit material


def pack(name):
    src, size = HERE / 'Supply' / 'scans' / name, 4096 if name in BIG else 2048
    if (OUT / f'{name}_S.png').exists():
        return name, None
    def get(f, mode):
        im = Image.open(src / f'{f}.jpg').convert(mode)
        return im if im.size[0] == size else im.resize((size, size), Image.LANCZOS)
    colour, normal, arm, height = get('C', 'RGB'), get('N', 'RGB'), get('ARM', 'RGB'), get('H', 'L')
    ao, rough, _ = arm.split()
    soft = ao.point([int(255 * (.45 + .55 * i / 255) + .5) for i in range(256)])
    colour = ImageChops.multiply(colour, Image.merge('RGB', (soft,) * 3))
    lo, hi = height.getextrema()
    st = ImageStat.Stat(height.resize((256, 256)))
    # Heights use the middle of their own range, so one mask formula fits every scan.
    m, s = st.mean[0], max(st.stddev[0], 4.)
    height = height.point([max(0, min(255, int(127.5 + (i - m) / s * 42))) for i in range(256)])
    nx, ny, _ = normal.split()
    colour.save(OUT / f'{name}_C.png', compress_level=1)
    Image.merge('RGBA', (nx, ny, rough, height)).save(OUT / f'{name}_S.png', compress_level=1)
    small = colour.resize((64, 64), Image.BOX)
    lin = [(sum(((p[k] / 255) ** 2.2) for p in small.getdata()) / 4096) for k in range(3)]
    return name, [round(v, 5) for v in lin] + [round(ImageStat.Stat(rough).mean[0] / 255, 4), lo, hi]


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    book = OUT / 'means.txt'
    known = dict(l.split(' ', 1) for l in book.read_text('utf-8').splitlines()) if book.exists() else {}
    with ProcessPoolExecutor(4) as pool:
        for n, mean in pool.map(pack, sys.argv[1:] or names()):
            if mean:
                known[n] = ' '.join(map(str, mean))
                print(n, *mean)
    book.write_text('\n'.join(f'{k} {v}' for k, v in sorted(known.items())), 'utf-8')
    print('SURFACES', len(known))
