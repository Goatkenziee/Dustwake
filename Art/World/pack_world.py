"""Everything a PC needs to build Saint Cecilia in Unreal, and nothing it does not: for the download (Package/pack.sh).

  python3 Art/World/pack_world.py OUT        writes OUT/World and OUT/Kit; the starter on the PC copies them into Saved

Only the pieces that stand in the level go along. Art/World/world.py reads exactly these files.
"""
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORLD, KIT = ROOT / 'Saved/World', ROOT / 'Saved/Kit'


def files():
    """(file, where it goes)"""
    level = json.loads((WORLD / 'cecilia.json').read_text('utf-8'))
    used = {s[0] for s in level['spots']}
    scans = json.loads((WORLD / 'scan/pieces.json').read_text('utf-8'))
    for n in ('cecilia.json', 'surfaces.txt', 'scan/pieces.json', 'light/out/rooms.json', 'light/out/Light.png', 'light/out/Air.png', 'light/out/Ball.png', 'picture/means.json', 'picture/Outside.png'):
        yield WORLD / n, 'World/' + n
    for r in level['rooms']:
        yield WORLD / f"shell/{r['name']}.room", f"World/shell/{r['name']}.room"
    for f in sorted((WORLD / 'picture').glob('*.jpg')):
        yield f, 'World/picture/' + f.name
    skins = {Path(m[k]).stem.replace('_2k', '') for p in scans.values() for m in p['materials'] for k in ('color', 'normal', 'arm', 'glow') if m[k]}
    for n in sorted(skins):
        yield WORLD / f'skin/{n}.jpg', f'World/skin/{n}.jpg'
    for n in sorted(scans):
        yield WORLD / f'scan/{n}.kit', f'World/scan/{n}.kit'
    for n in sorted(used - set(scans)):
        here = [KIT / f'{n}_{k}.kit' for k in range(3)]
        if here[0].exists():
            for f in [f for f in here if f.exists()] + [KIT / f'{n}.json']:
                yield f, 'Kit/' + f.name


def main():
    out, n, size = Path(sys.argv[1]), 0, 0
    todo = list(files())
    lack = [str(f.relative_to(ROOT)) for f, _ in todo if not f.exists()]
    if lack:
        raise SystemExit('missing: ' + ', '.join(lack[:10]) + f' ({len(lack)})')
    for d in ('World', 'Kit'):
        shutil.rmtree(out / d, ignore_errors=True)
    for f, to in todo:
        (out / to).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(f, out / to)
        n, size = n + 1, size + f.stat().st_size
    print(f'the hospital: {n} files, {size / 1e6:.0f} MB')


if __name__ == '__main__':
    main()
