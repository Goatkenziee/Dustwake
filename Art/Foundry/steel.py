"""The striped plate on the old machines of the street, from a scan we know: ambientCG "PaintedMetal012" (CC0 1.0). Nobody wrote down where the pictures
came from that lay under these names before, so these take their place: Art/Milestone1/forge.py brings them into Unreal under the same names.

  python3 Art/Foundry/steel.py          needs Supply/scans/PaintedMetal012 (Art/World/supply.py mirror extra), writes Art/Foundry/Maps/T_SteelCream_{A,D,N}.jpg

A = shade, roughness, metal.   D = colour.   N = relief, green downwards as Unreal wants it."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
SCAN, OUT, SIDE, STRIPES = ROOT / 'Supply/scans/PaintedMetal012', ROOT / 'Art/Foundry/Maps', 1024, 4


def read(k, mode='L'):
    return np.asarray(Image.open(SCAN / f'{k}.jpg').convert(mode).resize((SIDE, SIDE), Image.LANCZOS), 'f4') / 255


colour, bare, rough, shade, relief = read('C', 'RGB'), read('M'), read('R'), read('AO'), read('N', 'RGB')
y, x = np.mgrid[0:SIDE, 0:SIDE] / SIDE
rng = np.random.default_rng(12)
wave = np.asarray(Image.fromarray((rng.random((64, 64)) * 255).astype('u1')).resize((SIDE, SIDE), Image.BICUBIC).filter(ImageFilter.GaussianBlur(3)), 'f4') / 255
# Stripes at 45 degrees that meet at the edges, painted by hand: the border wanders by a few millimetres.
t = ((x + y) * STRIPES + (wave - .5) * .035) % 1.
black = np.clip((np.abs(t - .5) - .25) * 90 + .5, 0, 1)
# Paint keeps the scan's dirt: its brightness against its own average.
light = colour.mean(2)
dirt = np.clip(light / light[bare < .1].mean(), .25, 1.15)[:, :, None]
paint = (np.array([.80, .56, .14]) * (1 - black[:, :, None]) + np.array([.075, .072, .070]) * black[:, :, None]) * dirt
worn = np.clip(bare * 1.6 - .12, 0, 1)
edge = np.asarray(Image.fromarray((worn * 255).astype('u1')).filter(ImageFilter.GaussianBlur(2.2)), 'f4') / 255
rust = np.clip(edge * (1 - worn) * 2.2, 0, .75)[:, :, None]                            # where the paint ends it rusts first
out = paint * (1 - worn[:, :, None]) + colour * .62 * worn[:, :, None]
out = out * (1 - rust) + np.array([.23, .10, .045]) * rust


def save(a, k, q):
    Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('u1')).save(OUT / f'T_SteelCream_{k}.jpg', quality=q, subsampling=0)


save(out, 'D', 90)
save(np.dstack([shade, np.clip(rough * (1 - .12 * black), .18, 1), worn * (1 - rust[:, :, 0])]), 'A', 90)
save(relief, 'N', 93)
print('steel plate written,', sum((OUT / f'T_SteelCream_{k}.jpg').stat().st_size for k in 'ADN') >> 10, 'kB')
