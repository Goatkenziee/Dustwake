#!/usr/bin/env python3
"""Packs the forged sets small enough to travel to another computer:  python3 Art/Milestone1/pack_forge.py OUT [set ...]

Saved/Forge/<set> holds the pictures as PNG (60 MB a set). Here they become JPEG of high quality (14 MB); forge.py takes either kind.
On the other side the folder goes to Saved/Forge again.
"""
import pathlib
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor

from PIL import Image

Image.MAX_IMAGE_PIXELS = None
FORGE = pathlib.Path(__file__).resolve().parents[2] / 'Saved' / 'Forge'
SETS = 'timmy arms courier plates meds cinder vespers knell wren rush oxide shrike tocsin litany prism vigil harrow compline vielle kettle diapason host stoker'.split()


def one(job):
    name, out = job
    src, to = FORGE / name, pathlib.Path(out) / name
    if to.exists():
        shutil.rmtree(to)
    to.mkdir(parents=True)
    for stem, quality, colour in (('BC', 91, 2), ('N', 92, 0), ('ORM', 90, 0)):
        Image.open(src / f'{stem}.png').convert('RGB').save(to / f'{stem}.jpg', quality=quality, subsampling=colour, optimize=True)
    e = Image.open(src / 'E.png').convert('RGB')
    e.resize((e.width // 2, e.height // 2), Image.BOX).save(to / 'E.png', optimize=True)
    for f in [*src.glob('*.fm[ds]'), src / 'info.json']:
        if f.suffix != '.fmd' or not f.with_suffix('.fms').exists():             # what has bones travels with its bones only
            shutil.copy2(f, to / f.name)
    return name, sum(f.stat().st_size for f in to.iterdir()) / 1e6


if __name__ == '__main__':
    with ProcessPoolExecutor(4) as pool:
        for name, size in pool.map(one, [(n, sys.argv[1]) for n in sys.argv[2:] or SETS]):
            print(f'{name}: {size:.1f} MB')
