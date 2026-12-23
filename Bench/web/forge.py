"""The forged things of the page: guns and the hunter with the skins the workshop painted for them (Saved/Forge/<set>).
A set has three files at each of its two sizes: <set>_c.webp, the colour, and <set>_s.webp, a grey sheet four pictures high:
normal to the right, normal downwards, roughness, and at half the size metal | openness over glow | heat (on glass: dirt).
A third, small size of every set is there from the first moment. So are the two coarser meshes of every part; the finest mesh is a
file of its own per set (forge_<set>_m.txt) and is fetched together with the sharp skin, except for the gun everybody starts with."""
import json, pathlib
import numpy as np
from PIL import Image
FIRST = 'timmy'
SETS = ['cinder', 'vespers', 'knell', 'timmy', 'wren', 'rush', 'oxide', 'vielle']
V = np.dtype([('p', '<u2', 3), ('s', 'u1', 2), ('n', '<u4'), ('t', '<u4'), ('u', '<u2', 2)])

def small(a, n):
    """Mean of whole blocks: the honest way down for normals and masks."""
    k = a.shape[0] // n
    return a if k <= 1 else a.reshape(n, k, n, k, -1).mean((1, 3))

def ten(v, w):
    """Three numbers from -1 to 1 in ten bits each, and a sign in two."""
    v = v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
    q = np.clip(np.round(v * 511), -511, 511).astype(np.int64) & 1023
    return (q[:, 0] | q[:, 1] << 10 | q[:, 2] << 20 | (np.where(w < 0, 3, 1).astype(np.int64) << 30)).astype('<u4')

def pictures(folder, out, name):
    """Writes the three sizes. Returns the larger two."""
    files = {k: folder / f'{k}.png' for k in ('BC', 'N', 'ORM', 'E')}
    side = Image.open(files['BC']).width
    sizes = [n for n in (2048, 1024) if n <= side] or [side]
    if len(sizes) < 2: sizes = [sizes[0], sizes[0]]
    done = [out / f'forge_{name}_{q}{k}.webp' for q in 'cs' for k in {*sizes, 512}]
    newest = max(p.stat().st_mtime for p in files.values())
    if all(p.exists() and p.stat().st_mtime >= newest for p in done): return sizes
    for p in out.glob(f'forge_{name}_*.webp'): p.unlink()
    read = lambda k: np.asarray(Image.open(files[k]).convert('RGB'), 'f4') / 255
    bc, nm, orm, e = read('BC') ** 2.2, read('N') * 2 - 1, read('ORM'), read('E')
    for n in sorted({*sizes, 512}, reverse=True):
        c = small(bc, n) ** (1 / 2.2)
        m = small(nm, n); long = np.linalg.norm(m, axis=2, keepdims=True); o = small(orm, n); g = small(e, n)
        loose = np.clip(1 - long, 0, 1) / np.maximum(long, .05)          # bumps that got too small to see make the metal duller
        rough = np.clip(np.sqrt(o[..., 1:2] ** 2 + np.minimum(.35, loose * .9)), 0, 1); m = m / np.maximum(long, 1e-6)
        half = lambda a: small(a[..., None] if a.ndim == 2 else a, n // 2)[..., 0]
        sheet = np.concatenate([m[..., 0] * .5 + .5, m[..., 1] * .5 + .5, rough[..., 0],
                                np.concatenate([half(o[..., 2]), half(o[..., 0])], 1),
                                np.concatenate([half(g[..., 1]), half(np.maximum(g[..., 0], g[..., 2]))], 1)], 0)
        q = 90 if n > 600 else 84
        Image.fromarray(np.clip(c * 255 + .5, 0, 255).astype('u1')).save(out / f'forge_{name}_c{n}.webp', quality=q, method=5)
        Image.fromarray(np.clip(sheet * 255 + .5, 0, 255).astype('u1')).convert('RGB').save(out / f'forge_{name}_s{n}.webp', quality=q, method=5)
    return sizes

def read(p):
    b = p.read_bytes(); h = np.frombuffer(b, '<i4', 4)
    assert h[0] == 0x32544C46, p
    v = np.frombuffer(b, '<f4', h[1] * 16, 16).reshape(-1, 16)
    return v, np.frombuffer(b, '<i4', h[2] * 4, 16 + h[1] * 64).reshape(-1, 4)

def pack(saved, out, Pool, box16, tight):
    pool, models, sets = Pool(), {}, []
    for name in SETS:
        folder = saved / 'Forge' / name
        if not (folder / 'info.json').exists() or not (folder / 'E.png').exists(): continue
        info = json.loads((folder / 'info.json').read_text()); number = len(sets)
        sets.append([name] + pictures(folder, out, name) + [info.get('flame', [1, .4, .07])]); own = Pool()
        for part in info['parts']:
            levels = [read(p) for p in (folder / f'{part}_{k}.fmd' for k in range(3)) if p.exists()]
            levels = [l for l in levels if len(l[1])]
            if not levels: continue
            all_ = np.concatenate([l[0][:, :3] for l in levels]); lo, hi = all_.min(0), all_.max(0); lod = []
            fine = None
            for k, (v, t) in enumerate(levels):
                order, I = tight(t[:, :3], len(v)); v = v[order]; slot = t[:, 3]
                a = np.zeros(len(v), V)
                a['p'] = box16(v[:, :3], lo, hi); a['n'] = ten(v[:, 3:6], np.ones(len(v))); a['t'] = ten(v[:, 6:9], v[:, 9])
                a['u'] = np.clip(np.round(v[:, 10:12] * 65535), 0, 65535); a['s'][I.reshape(-1), 0] = np.repeat(slot, 3)
                I = np.concatenate([I[slot == 0], I[slot != 0]]); apart = k == 0 and len(levels) > 1 and name != FIRST; at = (own if apart else pool).add(a, I)
                one = [at[0], at[1], int((slot == 0).sum() * 3), int((slot != 0).sum() * 3)]
                if apart: fine = one
                else: lod.append(one)
            if fine: lod.insert(0, lod[0])
            title = f'SM_{name.capitalize()}_{part.capitalize()}'
            one = {'set': number, 'lo': [round(float(x), 3) for x in lo], 'hi': [round(float(x), 3) for x in hi], 'lod': lod, **({'fine': fine} if fine else {})}
            models[title] = one
            if name == 'vielle': models[title + '_L'] = {**one, 'flip': 1}
        if name != FIRST: own.save(f'forge_{name}_m')
    if models: print('forged', pool.save('forged') >> 10, 'kB raw,', len(models), 'parts of', len(sets), 'sets')
    return models, sets
