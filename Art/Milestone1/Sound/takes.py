"""Fetches the real recordings the foundry builds on: python3 Art/Milestone1/Sound/takes.py [pack ...]

Everything here is CC0 from OpenGameArt, read from a public mirror (github.com/zuujis-cc0) and checked against
the SHA-256 in takes.json. The files go to Supply/sound/<pack>/, which Git ignores: the game ships only what
the foundry makes out of them. takes.json is the ledger: pack, file, licence, where it comes from, and its hash.
"""
import concurrent.futures as cf, hashlib, json, pathlib, sys, urllib.parse, urllib.request

BASE = pathlib.Path(__file__).resolve().parents[3]
HERE = pathlib.Path(__file__).resolve().parent
OUT = BASE / 'Supply' / 'sound'


def get(job):
    pack, repo, path, size, sha = job
    out = OUT / pack / pathlib.PurePosixPath(path).name
    if out.exists() and out.stat().st_size == size and hashlib.sha256(out.read_bytes()).hexdigest() == sha:
        return 0
    url = f'https://raw.githubusercontent.com/zuujis-cc0/{repo}/main/' + urllib.parse.quote(path)
    for turn in range(4):
        try:
            data = urllib.request.urlopen(url, timeout=120).read()
            if hashlib.sha256(data).hexdigest() != sha:
                raise ValueError('wrong hash')
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(data)
            return size
        except Exception as e:                      # a dropped line is tried again, a wrong file never kept
            trouble = e
    print('FAILED', path, trouble)
    return -1


def main():
    ledger = json.loads((HERE / 'takes.json').read_text('utf-8'))
    want = set(sys.argv[1:])
    jobs = [(p, d['repo'], f['path'], f['bytes'], f['sha256']) for p, d in ledger['packs'].items()
            if not want or p in want for f in d['files']]
    with cf.ThreadPoolExecutor(8) as pool:
        got = list(pool.map(get, jobs))
    print(f'{len(jobs)} files, {sum(g > 0 for g in got)} new ({sum(max(0, g) for g in got) / 1e6:.0f} MB), {got.count(-1)} failed')
    return got.count(-1) > 0


if __name__ == '__main__':
    raise SystemExit(main())
