"""Quick painter's-algorithm look at the generators.  python preview.py OUT.jpg [Name Name ...] [--module yard]"""
import math
import sys
import time

from PIL import Image, ImageDraw

from solid import cross, dot, sub, unit

args = [a for a in sys.argv[1:] if not a.startswith('--')]
name = sys.argv[sys.argv.index('--module') + 1] if '--module' in sys.argv else 'ruins'
args = [a for a in args if a != name]
mod = __import__(name)
out, names = args[0], args[1:] or list(mod.KIT)
cols = min(4, len(names))
cell = 1920 // cols
rows = (len(names) + cols - 1) // cols
sheet = Image.new('RGB', (cols * cell, rows * cell), (178, 170, 158))
sun = unit((-.45, -.62, .5))
for k, nm in enumerate(names):
    t0 = time.time()
    s = mod.KIT[nm]()
    built = time.time() - t0
    lo = [min(q[i] for q in s.p) for i in range(3)]
    hi = [max(q[i] for q in s.p) for i in range(3)]
    mid = [(a + b) / 2 for a, b in zip(lo, hi)]
    size = max(math.dist(lo, hi), 1)
    eye = unit((-.66, -1., .10 if name == 'ruins' else .55))
    right = unit((-eye[1], eye[0], 0))
    up = unit(cross(eye, right))
    up = up if up[2] > 0 else (-up[0], -up[1], -up[2])
    scale = cell / size * 1.12
    im = Image.new('RGB', (cell, cell), (178, 170, 158))
    dr = ImageDraw.Draw(im)
    todo = []
    for a, b, c in s.t:
        n = s.n[a]
        if dot(n, eye) <= 0:
            continue
        q = [sub(s.p[i], mid) for i in (a, b, c)]
        z = sum(dot(v, eye) for v in q)
        l = .34 + .30 * max(0, n[2]) + .95 * max(0, dot(n, sun))
        todo.append((z, [(cell / 2 + dot(v, right) * scale, cell / 2 - dot(v, up) * scale) for v in q], tuple(int(255 * min(1, (max(0, x) * l * 1.5)) ** .4545) for x in s.c[a])))
    todo.sort(key=lambda r: r[0])
    for _, q, c in todo:
        dr.polygon(q, fill=c)
    dr.text((8, 6), f'{nm}  tris {len(s.t)}  verts {len(s.p)}  {hi[0]-lo[0]:.0f} x {hi[1]-lo[1]:.0f} x {hi[2]-lo[2]:.0f}  {built:.1f}s', fill=(20, 20, 20))
    sheet.paste(im, ((k % cols) * cell, (k // cols) * cell))
    print(nm, 'tris', len(s.t), 'size', [round(b - a) for a, b in zip(lo, hi)], f'{built:.1f}s')
sheet.save(out, quality=88)
