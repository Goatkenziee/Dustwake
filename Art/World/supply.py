"""Fetches the CC0 scans listed in supply.json from Poly Haven into Supply/scans and checks every file against its published MD5.

  python Art/World/supply.py list     what would be fetched and how large it is
  python Art/World/supply.py fetch    fetch what is missing (safe to stop and run again)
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


def fetch(job):
    rel, e = job
    p = OUT / rel
    if p.exists() and p.stat().st_size == e['size'] and hashlib.md5(p.read_bytes()).hexdigest() == e['md5']:
        return 0
    b = get(e['url'])
    if hashlib.md5(b).hexdigest() != e['md5']:
        raise RuntimeError('fingerprint differs: ' + rel)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(b)
    return len(b)


if __name__ == '__main__':
    want = json.loads((HERE / 'supply.json').read_text())
    names = [(k, n, s) for k, v in want.items() for n, s in v.items()]
    with pool.ThreadPoolExecutor(8) as p:
        jobs = [j for r in p.map(lambda a: list(files(*a)), names) for j in r]
    total = sum(e['size'] for _, e in jobs)
    print(f'{len(names)} assets, {len(jobs)} files, {total / 1e6:.0f} MB', flush=True)
    if sys.argv[1:] == ['fetch']:
        t, done, last = time.time(), 0, 0
        with pool.ThreadPoolExecutor(6) as p:
            for i, n in enumerate(p.map(fetch, jobs), 1):
                done += n
                if time.time() - last > 20 or i == len(jobs):
                    last = time.time()
                    print(f'{i}/{len(jobs)} files, {done / 1e6:.0f} MB, {done / 1e6 / max(time.time() - t, .1):.1f} MB/s', flush=True)
        print('SUPPLY complete')
