"""Fetches the CC0 scans listed in supply.json from Poly Haven into Supply/scans and checks every file against its published MD5.

  python Art/World/supply.py list     what would be fetched and how large it is
  python Art/World/supply.py fetch    fetch what is missing (safe to stop and run again)
  python Art/World/supply.py mirror   the same scans, at 2K at most, from the CC0 mirror on GitHub (github.com/zuujis-cc0):
                                      for machines that cannot reach Poly Haven. Checked against the mirror's SHA-256 lists.
  python Art/World/supply.py mirror extra   also what the workshops use for guns and clothes (supply_extra.json)
"""
import concurrent.futures as pool
import hashlib
import json
import sys
import time
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE.parent.parent / 'Supply' / 'scans'
API = 'https://api.polyhaven.com/files/'
AGENT = {'User-Agent': 'generic-asset-fetcher/1.0'}


def get(url, tries=4):
    for n in range(tries):
        try:
            return urllib.request.urlopen(urllib.request.Request(url, headers=AGENT), timeout=60).read()
        except Exception:
            if n == tries - 1:
                raise
            time.sleep(1.5 * (n + 1))


def files(kind, name, size):
    d = json.loads(get(API + name))
    if kind == 'tex':
        for k, tag in (('Diffuse', 'C'), ('nor_dx', 'N'), ('arm', 'ARM'), ('Displacement', 'H')):
            if k in d and size in d[k]:
                e = d[k][size].get('jpg') or d[k][size].get('png')
                yield f'{name}/{tag}.{e["url"].rsplit(".", 1)[1]}', e
        return
    if kind == 'sky':
        yield f'../sky/{name}.hdr', d['hdri'][size]['hdr']
        return
    g = d['gltf']
    e = g.get(size) or g[sorted(g)[0]]
    e = e['gltf']
    yield f'{name}/{name}.gltf', e
    for rel, x in e.get('include', {}).items():
        if '..' in rel or rel.startswith(('/', '\\')) or ':' in rel:
            raise RuntimeError(f'{name}: odd path {rel}')
        yield f'{name}/{rel}', x


MIRROR = 'https://raw.githubusercontent.com/zuujis-cc0/'
SHELVES = {
    'tex': ['asphalt-and-bitumen', 'brick-and-block', 'brick-and-block-2', 'brick-and-block-3', 'brick-and-block-4', 'brick-and-block-5', 'ceramic', 'concrete', 'concrete-2', 'concrete-3', 'concrete-4', 'metal', 'paper-and-card',
            'plastic-and-rubber', 'stone', 'textiles-and-leather', 'textiles-and-leather-2', 'textiles-and-leather-3', 'wood', 'wood-2', 'wood-3', 'wood-4', 'ground-and-terrain', 'ground-and-terrain-2', 'ground-and-terrain-3'],
    'mod': ['apparel-and-personal-items', 'architecture', 'containers-and-storage', 'decor-and-art', 'electronics-and-appliances', 'food-and-kitchen', 'furniture', 'industrial-and-infrastructure', 'leisure', 'lighting',
            'office-and-stationery', 'tools-and-equipment', 'vehicles-and-transport', 'weapons'],
    'sky': ['pure-skies', 'interiors', 'interiors-2', 'abandoned-and-ruins', 'industrial', 'studio', 'parks-and-gardens']}
SHELVES['amb'] = ['metal', 'metal-2', 'metal-3', 'leather', 'leather-2', 'fabric', 'fabric-2', 'fabric-3', 'fabric-4', 'painted-metal', 'rust', 'snow', 'surface-imperfections']
KIND = {'tex': 'polyhaven-textures-', 'mod': 'polyhaven-models-', 'sky': 'polyhaven-hdris-', 'amb': 'ambientcg-materials-'}
PLAIN = {'Color': 'C', 'NormalDX': 'N', 'Roughness': 'R', 'Displacement': 'H', 'Metalness': 'M', 'AmbientOcclusion': 'AO', 'Opacity': 'O'}


def mirrored(want):
    """What the mirror holds of the wanted scans, as the same kind of list that files() gives."""
    def shelf(a):
        kind, name = a
        try:
            text = get(MIRROR + KIND[kind] + name + '/main/MANIFEST.tsv').decode('utf-8')
        except Exception:
            return []
        rows = [l.split('\t') for l in text.splitlines()[1:]]
        return [(kind, KIND[kind] + name, r[0], int(r[1]), r[2]) for r in rows if len(r) > 2 and r[0].split('/')[0] in want.get(kind, {})]
    with pool.ThreadPoolExecutor(12) as p:
        rows = [r for l in p.map(shelf, [(k, n) for k in SHELVES for n in SHELVES[k]]) for r in l]
    sizes = {}
    for kind, repo, path, size, sha in rows:
        sizes.setdefault((kind, path.split('/')[0]), set()).add(path.split('/')[1])
    for kind, repo, path, size, sha in rows:
        name, step, rest = (path.split('/', 2) + [''])[:3]
        if kind == 'amb':  # ambientCG: every map a grey picture of its own
            tag = PLAIN.get(rest.rsplit('_', 1)[-1].split('.')[0])
            if step == want[kind][name] + '-JPG' and tag and '..' not in path:
                yield f'{name}/{tag}.{rest.rsplit(".", 1)[1]}', {'url': MIRROR + repo + '/main/' + urllib.request.quote(path), 'size': size, 'sha256': sha}
            continue
        ask = want[kind][name]
        have = sizes[kind, name]
        take = ask if ask in have or kind == 'sky' else '2k' if '2k' in have else '1k'
        if '..' in path or (step != take and rest):
            continue
        e = {'url': MIRROR + repo + '/main/' + urllib.request.quote(path), 'size': size, 'sha256': sha}
        if kind == 'tex':
            tag = {'diff': 'C', 'nor_dx': 'N', 'arm': 'ARM', 'disp': 'H'}.get(rest[len(name) + 1:].rsplit('_', 1)[0])
            if tag:
                yield f'{name}/{tag}.{rest.rsplit(".", 1)[1]}', e
        elif kind == 'sky':
            if path.endswith('.hdr') and take in path:
                yield f'../sky/{name}.hdr', e
        else:
            yield f'{name}/{name}.gltf' if rest.endswith('.gltf') else f'{name}/{rest}', e


def right(b, e):
    return hashlib.sha256(b).hexdigest() == e['sha256'] if 'sha256' in e else hashlib.md5(b).hexdigest() == e['md5']


def fetch(job):
    rel, e = job
    p = OUT / rel
    if p.exists() and p.stat().st_size == e['size'] and right(p.read_bytes(), e):
        return 0
    b = get(e['url'])
    if not right(b, e):
        raise RuntimeError('fingerprint differs: ' + rel)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(b)
    return len(b)


if __name__ == '__main__':
    want = json.loads((HERE / 'supply.json').read_text())
    if 'extra' in sys.argv:
        for k, v in json.loads((HERE / 'supply_extra.json').read_text()).items():
            want.setdefault(k, {}).update(v)
    names = [(k, n, s) for k, v in want.items() for n, s in v.items()]
    if sys.argv[1:2] == ['mirror']:
        jobs = list(mirrored(want))
        found = {j[0].split('/')[0] if not j[0].startswith('../') else j[0][7:-4] for j in jobs}
        print('missing in the mirror:', [n for _, n, _ in names if n not in found])
    else:
        with pool.ThreadPoolExecutor(8) as p:
            jobs = [j for r in p.map(lambda a: list(files(*a)), names) for j in r]
    total = sum(e['size'] for _, e in jobs)
    print(f'{len(names)} assets, {len(jobs)} files, {total / 1e6:.0f} MB', flush=True)
    if sys.argv[1:2] in (['fetch'], ['mirror']):
        t, done, last = time.time(), 0, 0
        with pool.ThreadPoolExecutor(12) as p:
            for i, n in enumerate(p.map(fetch, jobs), 1):
                done += n
                if time.time() - last > 20 or i == len(jobs):
                    last = time.time()
                    print(f'{i}/{len(jobs)} files, {done / 1e6:.0f} MB, {done / 1e6 / max(time.time() - t, .1):.1f} MB/s', flush=True)
        print('SUPPLY complete')
