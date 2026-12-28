"""The photo scans as the page wants them: every surface and every piece of furniture with its own pictures.

A picture set is two files: <name>_c.webp (colour, already darkened in its own cracks) and <name>_s.webp, which holds only grey
values so that nothing is lost to colour compression: the slope to the right, the slope downwards, and below them, at half the
size, the roughness on the left and either the height (surfaces) or the metal (things) on the right.
"""
import importlib.util, json, os, struct, subprocess
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image, ImageEnhance
Image.MAX_IMAGE_PIXELS = None
ROOT = Path(__file__).resolve().parents[2]
SCANS, SAVED = ROOT / 'Supply/scans', ROOT / 'Saved'
_ = importlib.util.spec_from_file_location('relabel', ROOT / 'Art/World/relabel.py')
relabel = importlib.util.module_from_spec(_)
_.loader.exec_module(relabel)                                                                    # our own signs instead of those of the place a thing was scanned in
# What the workshop's own pieces, the guns and the clothes are made of: name in the page, scan.
STUFF = [('steel', 'Metal055A'), ('chrome', 'Metal049C'), ('brass', 'Metal048C'), ('copper', 'Metal057C'), ('iron', 'rust_coarse_01'), ('chips', 'rusty_metal_04'), ('linen', 'rough_linen'), ('skin', 'Leather033B'),
         ('oak', 'dark_wood'), ('pine', 'rough_wood'), ('snow', 'Snow010A'), ('scratch', 'SurfaceImperfections013'), ('smear', 'SurfaceImperfections003')]
OWN = ['Enamel', 'Twill', 'Hide', 'Webbing']


def grey(im, n):
    return im.convert('L').resize((n, n), Image.LANCZOS) if im.size != (n, n) else im.convert('L')


def pair(name, out, colour, nx, ny, rough, last, n, qc=80, qs=74):
    """Writes the two files of a set."""
    colour.convert('RGB').resize((n, n), Image.LANCZOS).save(out / f'{name}_c.webp', quality=qc, method=5)
    h = n // 2
    s = Image.new('L', (n, 2 * n + h))
    s.paste(grey(nx, n), (0, 0)); s.paste(grey(ny, n), (0, n)); s.paste(grey(rough, h), (0, 2 * n)); s.paste(grey(last, h), (h, 2 * n))
    s.convert('RGB').save(out / f'{name}_s.webp', quality=qs, method=5)
    return (out / f'{name}_c.webp').stat().st_size + (out / f'{name}_s.webp').stat().st_size


def shade(colour, ao, much=.55):
    k = np.asarray(ao.convert('L').resize(colour.size, Image.LANCZOS), 'f4') / 255
    return Image.fromarray(np.clip(np.asarray(colour.convert('RGB'), 'f4') * ((1 - much) + much * k)[..., None], 0, 255).astype('u1'))


def even(height):
    """The middle of the scan's own range, as in surfaces.py, so that one formula fits every scan."""
    a = np.asarray(height.convert('L').resize((512, 512), Image.LANCZOS), 'f4'); m, s = a.mean(), max(a.std(), 4.)
    return Image.fromarray(np.clip(127.5 + (a - m) / s * 42, 0, 255).astype('u1'))


def open_(name, tag, mode='RGB'):
    for e in ('jpg', 'png'):
        p = SCANS / name / f'{tag}.{e}'
        if p.exists():
            return Image.open(p).convert(mode)
    return None


def fresh(name, out, *src):
    """Both files are there and younger than what they are made of."""
    f = [out / f'{name}_c.webp', out / f'{name}_s.webp']
    if not all(q.exists() for q in f):
        return 0
    born = min(q.stat().st_mtime for q in f)
    return sum(q.stat().st_size for q in f) if all(q.stat().st_mtime < born for q in src if q.exists()) else 0


def surface(job):
    kind, name, out, n = job
    done = fresh('pic_' + (name.lower() if kind == 'own' else name[0]), out, Path(__file__), *([] if kind == 'own' else (SCANS / name[1]).glob('*.jpg')))
    if done:
        return done
    if kind == 'own':  # the project's own detail pictures: slope x, slope y, roughness, height
        p = next(q for q in (ROOT / 'Art/Milestone1/Maps' / f'T_{name}.png', SAVED / 'Maps' / f'T_{name}.png') if q.exists() and q.stat().st_size > 2000)
        a, b, c, d = Image.open(p).convert('RGBA').split()
        return pair('pic_' + name.lower(), out, Image.new('RGB', (n, n), (186, 186, 186)), a, b, c, d, n, 60, 82)
    page, scan = name
    c, m, h = open_(scan, 'C'), open_(scan, 'N'), open_(scan, 'H', 'L')
    arm = open_(scan, 'ARM')
    if arm:
        ao, r, _ = arm.split(); c = shade(c, ao)
    else:
        r = open_(scan, 'R', 'L') or open_(scan, 'C', 'L')
        ao = open_(scan, 'AO', 'L')
        c = shade(c, ao) if ao else c
    if h is None:
        h = open_(scan, 'O', 'L') or c.convert('L')
    if m is None:
        flat = Image.new('L', (n, n), 128); x = y = flat
    else:
        x, y, _ = m.split()
    return pair('pic_' + page, out, c, x, y, r, even(h), n)


def pictures(out, surfaces, n=1024):
    """All pictures that repeat: the building's surfaces, then the stuff things are made of. Returns their names in order."""
    jobs = [('scan', (s, s), out, n) for s in surfaces] + [('scan', s, out, n) for s in STUFF] + [('own', s, out, n) for s in OWN]
    names = [s for s in surfaces] + [s[0] for s in STUFF] + [s.lower() for s in OWN]
    with ProcessPoolExecutor(4) as p:
        total = sum(p.map(surface, jobs))
    print(f'pictures {len(names)} sets, {total / 1e6:.1f} MB')
    return names


BIG = {'bed', 'wheelchair', 'cabinet_glass', 'cabinet_file', 'cabinet_wood', 'desk', 'cart', 'trolley', 'shelf_c', 'shelf_a', 'bin', 'schoolchair', 'barrel_a', 'barrel_b', 'barrel_c', 'daybed', 'bench', 'crate_mil', 'crate_b', 'carton', 'compressor',
       'generator', 'barrier', 'hoist', 'toolcart', 'drawers', 'tote'}


# New goods from the scan studio that nobody has left lying in a wet hall for forty years: how much of their colour stays.
DULL = {'steel_frame_shelves': .42, 'cardboard_box': .8}


def skin(job):
    key, m, out, n = job
    done = fresh('skin_' + key, out, Path(__file__) if not any(m[k] and Path(m[k]).stem in relabel.SIGNS for k in ('color', 'normal', 'arm')) else ROOT / 'Art/World/relabel.py', *[SCANS / m[k] for k in ('color', 'normal', 'arm') if m[k]])
    if done:
        return done
    pic = lambda k: relabel.open_(SCANS / m[k]) if m[k] and (SCANS / m[k]).exists() else None
    c, nor, arm = pic('color'), pic('normal'), pic('arm')
    if c is None:
        f = [int(255 * max(0., min(1., x)) ** (1 / 2.2)) for x in m['factor'][:3]]; c = Image.new('RGB', (n, n), tuple(f))
    flat = Image.new('L', (n, n), 128)
    if nor is None:
        x = y = flat
    else:  # the models come with green upwards, the page counts downwards
        x, y, _ = nor.convert('RGB').split(); y = y.point([255 - i for i in range(256)])
    if arm is None:
        r, k = Image.new('L', (n, n), 150), Image.new('L', (n, n), 0)
    else:
        ao, r, k = arm.convert('RGB').split(); c = shade(c.convert('RGB').resize((n, n), Image.LANCZOS), ao, .5)
    for word, much in DULL.items():
        if word in key:
            c = ImageEnhance.Brightness(ImageEnhance.Color(c.convert('RGB')).enhance(much)).enhance(.84)
    return pair('skin_' + key, out, c, x, y, r, k, n, 82, 74)


def things(out, used):
    """Skins of the scanned furniture. Returns, per piece, the numbers of its materials, and the table of the materials."""
    book = json.loads((SAVED / 'World/scan/pieces.json').read_text('utf-8'))
    table, number, jobs = [], {}, []
    slots = {}
    for piece in sorted(book):
        if piece not in used:
            continue
        L = []
        for m in book[piece]['materials']:
            key = Path(m['color']).stem.replace('_diff_2k', '').replace('_2k', '') if m['color'] else m['name']
            clear = m['see'] > 0 or m['mode'] == 'BLEND' and ('glass' in m['name'] or 'glass' in key)
            tag = (key, clear)
            if tag not in number:
                big = piece in BIG and not clear
                number[tag] = len(table); table.append({'name': key, 'big': big, 'clear': clear, 'cut': m['mode'] != 'OPAQUE'})
                if not clear:
                    jobs.append((key, m, out, 1024 if big else 512))
            L.append(number[tag])
        slots[piece] = L
    with ProcessPoolExecutor(4) as p:
        total = sum(p.map(skin, jobs))
    print(f'skins {len(jobs)}, {total / 1e6:.1f} MB, {sum(t["big"] for t in table)} big')
    return slots, table


def slim(names, want):
    """Three levels of every scanned piece, cut with meshoptimizer (MIT). want: triangles of the levels, per piece."""
    folder = SAVED / 'Web/slim'; folder.mkdir(parents=True, exist_ok=True)
    todo = []
    for n in names:
        src = SAVED / 'World/scan' / f'{n}.kit'
        if not all((folder / f'{n}_{k}.kit').exists() and (folder / f'{n}_{k}.kit').stat().st_mtime > src.stat().st_mtime for k in range(3)):
            todo.append([str(src), str(folder / n), want(n)])
    if todo:
        tool = SAVED / 'Web/tool'
        if not (tool / 'node_modules/meshoptimizer').exists():
            tool.mkdir(parents=True, exist_ok=True); (tool / 'package.json').write_text('{"private":true,"type":"module"}')
            subprocess.run(['npm', 'i', '--silent', 'meshoptimizer@1.3.0'], cwd=tool, check=True)
        parts = [todo[i::4] for i in range(4)]
        run = [subprocess.Popen(['node', str(ROOT / 'Bench/web/slim.mjs'), str(tool)], stdin=subprocess.PIPE, text=True) for p in parts if p]
        for r, p in zip(run, [p for p in parts if p]):
            r.stdin.write(json.dumps(p)); r.stdin.close()
        if any(r.wait() for r in run):
            raise SystemExit('slim.mjs failed')
    return folder
