"""Packs small sculpted pieces into the one file the game puts together when it starts: Content/Wardrobe/Kitbag.dwm

    bash Art/Milestone1/Atelier/build.sh chain && python3 Art/Milestone1/kitbag.py

Whoever compiles the game has the pieces at once, without importing anything. A piece that has been imported all the same
(/Game/World/Cast/SM_<Name>, see cast.py) wins. Read by Source/Dustwake/Kitbag.cpp."""
import array
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC, OUT = ROOT / 'Saved' / 'Atelier', ROOT / 'Content' / 'Wardrobe' / 'Kitbag.dwm'
PIECES = ['chain_link', 'chain_claw', 'chain_talon', 'chain_seat', 'chain_winch', 'chain_drum']


def read(p):
    b = p.read_bytes()
    magic, nv, nt, nb = struct.unpack_from('<4i', b)
    if magic != 0x314C5441:
        raise RuntimeError(f'{p} is no model')
    v = array.array('f', b[16 + 32 * nb:16 + 32 * nb + 72 * nv])
    t = array.array('i', b[16 + 32 * nb + 72 * nv:16 + 32 * nb + 72 * nv + 16 * nt])
    return v, t, nv, nt


def main():
    out = [struct.pack('<4sI', b'DWM1', len(PIECES))]
    for name in PIECES:
        levels = [read(SRC / f'{name}_{k}.mdl') for k in range(3)]
        lo = [min(min(v[i::18]) for v, *_ in levels) for i in range(3)]
        span = [max(1e-3, max(max(v[i::18]) for v, *_ in levels) - lo[i]) for i in range(3)]
        out.append(struct.pack('<24sI6f', ''.join(w.capitalize() for w in name.split('_')).encode(), len(levels), *lo, *span))
        for v, t, nv, nt in levels:
            if nv > 65535:
                raise RuntimeError(f'{name} has too many points for one level')
            by = {}
            for i in range(0, 4 * nt, 4):
                a, b, c, s = t[i:i + 4]
                if a != b and b != c and a != c:
                    by.setdefault(s, []).extend((a, b, c))
            faces = sum(len(x) for x in by.values()) // 3
            out.append(struct.pack('<3I', nv, faces, len(by)))
            for i in range(0, 18 * nv, 18):
                p = [round((v[i + k] - lo[k]) / span[k] * 65535) for k in range(3)]
                n = [max(-127, min(127, round(v[i + 3 + k] * 127))) for k in range(3)]
                c = [max(0, min(255, round(v[i + 6 + k] * 255))) for k in range(3)]
                out.append(struct.pack('<3H3b3B', *p, *n, *c))
            at = 0
            for s in sorted(by):
                out.append(struct.pack('<3I', s, at, len(by[s]) // 3))
                at += len(by[s]) // 3
            row = array.array('H')
            for s in sorted(by):
                row.extend(by[s])
            if len(row) % 2:
                row.append(0)
            out.append(row.tobytes())
            print(f'{name:12} {nv:6} points {faces:6} triangles {len(by)} materials')
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_bytes(b''.join(out))
    print(f'{OUT.relative_to(ROOT)} {OUT.stat().st_size >> 10} kB')


if __name__ == '__main__':
    sys.exit(main())
