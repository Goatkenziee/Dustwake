"""Contact sheet from a plates run.  python sheet.py TAG OUT.jpg [Name Name ...]"""
import glob
import sys
from pathlib import Path

from PIL import Image, ImageDraw

tag, out, names = sys.argv[1], sys.argv[2], sys.argv[3:]
files = sorted(glob.glob(str(Path(__file__).resolve().parents[2] / f'Saved/Checks/{tag}/User-plates/Saved/Screenshots/Windows/Plate_*.png')))
if names:
    files = [f for n in names for f in files if f.rstrip('.png').split('_', 2)[-1].startswith(n)]
cols = 1 if len(files) == 1 else 2
w = 1600 if cols == 1 else 960
h = w * 9 // 16
sheet = Image.new('RGB', (cols * w, ((len(files) + cols - 1) // cols) * h))
for i, f in enumerate(files):
    im = Image.open(f).convert('RGB').resize((w, h), Image.LANCZOS)
    ImageDraw.Draw(im).text((8, 6), f.rsplit('Plate_', 1)[-1][:-4], fill=(255, 255, 0))
    sheet.paste(im, ((i % cols) * w, (i // cols) * h))
sheet.save(out, quality=88)
print(len(files), 'plates')
