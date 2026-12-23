"""Turns photo scans in Supply/scans into plain files the Forge reads (Saved/Forge/photo/NAME.raw).

int32 size, 6 floats mean, then size * size * 6 bytes: red, green, blue as in the picture, roughness, height, metal.
python3 Art/Milestone1/Atelier/photos.py     only makes what is missing. Without Supply/scans the Forge paints without photographs.
"""
import struct
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
SCANS, OUT = ROOT / 'Supply/scans', ROOT / 'Saved/Forge/photo'
WANT = {'coat': 'Metal046B', 'blue': 'Metal061C', 'bright': 'Metal049C', 'dull': 'Metal055A', 'pits': 'Metal062C', 'brass': 'Metal048C', 'copper': 'Metal057C', 'patina': 'Metal058B', 'flakes': 'PaintedMetal012', 'chips': 'PaintedMetal010', 'rust': 'rust_coarse_01',
        'walnut': 'wood_table_worn', 'rosewood': 'dark_wood', 'plank': 'rough_wood', 'hide': 'Leather033A', 'saddle': 'Leather033B', 'black_hide': 'Leather032', 'pebbled': 'Leather031', 'canvas': 'Fabric028', 'duck': 'Fabric066', 'twill': 'Fabric063', 'quilt': 'Fabric049', 'knit': 'Fabric079', 'wool': 'Fabric045',
        'cut': 'SurfaceImperfections013', 'wipe': 'SurfaceImperfections003', 'spots': 'SurfaceImperfections007', 'plaster': 'worn_plaster_wall', 'denim': 'denim_fabric_03', 'linen': 'rough_linen'}


def one(job):
    name, src, n = job
    d, o = SCANS / src, OUT / (name + '.raw')
    if o.exists() and o.stat().st_size > 1000:
        return 0
    get = lambda f, mode: np.asarray(Image.open(d / f).convert(mode).resize((n, n), Image.LANCZOS), 'u1') if (d / f).exists() else None
    first = lambda *names: next((g for g in names if g is not None), None)
    c = get('C.jpg', 'RGB')
    arm = get('ARM.jpg', 'RGB')
    r = first(get('R.jpg', 'L'), arm[..., 1] if arm is not None else None, c.mean(2).astype('u1'))
    m = first(get('M.jpg', 'L'), arm[..., 2] if arm is not None else None, np.zeros((n, n), 'u1'))
    h = get('H.jpg', 'L')
    if h is None:  # height out of the slopes would be a guess: brightness is close enough for smears and scratches
        h = c.mean(2).astype('u1')
    px = np.dstack([c, r, h, m])
    lin = (px[..., :3] / 255.) ** 2.2
    mean = [*lin.reshape(-1, 3).mean(0), *(px[..., 3:].reshape(-1, 3).mean(0) / 255.)]
    o.write_bytes(struct.pack('<i6f', n, *mean) + px.tobytes())
    return o.stat().st_size


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = [(k, v, 2048) for k, v in WANT.items() if (SCANS / v).is_dir()]
    missing = [v for v in WANT.values() if not (SCANS / v).is_dir()]
    with Pool(3) as p:
        n = sum(p.map(one, jobs))
    print(f'{len(jobs)} photographs ready, {n / 1e6:.0f} MB new' + (f', not on this machine: {" ".join(missing)}' if missing else ''))
