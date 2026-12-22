"""Largest GPU passes from a plates run started with -PlateProfile.  python gpu.py TAG [min_ms]"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

tag, low = sys.argv[1], float(sys.argv[2]) if len(sys.argv) > 2 else .25
rows = []
for line in open(ROOT / f'Saved/Checks/{tag}/plates.log', encoding='utf-8', errors='replace'):
    if '┃' not in line:
        continue
    cells = line.split('┃')
    t = re.findall(r'([\d.]+) ms', line)
    if len(cells) < 4 or len(t) < 2:
        continue
    name = cells[-1].rstrip() if cells[-1].strip() else cells[-2].rstrip()
    draws = re.findall(r'^\s*(\d+)\s*│', cells[2])
    prim = cells[2].split('│')
    rows.append((float(t[0]), float(t[1]), len(name) - len(name.lstrip()), name.strip(), draws[0] if draws else '', prim[2].strip() if len(prim) > 2 else ''))
print('exclusive  inclusive  draws  tris  pass')
for own, whole, depth, name, draws, tris in rows:
    if whole >= low and 'Frame' not in name:
        print(f'{own:8.2f} {whole:9.2f} {draws:>6} {tris:>8}  {" " * (depth // 2)}{name[:90]}')
