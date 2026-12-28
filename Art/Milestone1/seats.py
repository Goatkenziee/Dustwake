#!/usr/bin/env python3
"""Where a badge lies on what people wear. Writes Source/Dustwake/BadgeSeats.inl from the finished bodies (Saved/Forge).
A flat disc is laid on whatever is outermost at that spot, turned until it fits, and lifted until nothing pokes through it. What comes out is its place as each
bone sees it, with the share of that bone: so the badge goes where the cloth under it goes, also on a skeleton that is a little different from ours.
    python3 Art/Milestone1/seats.py            forged.py runs it too"""
import json
import pathlib
import struct
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
FORGE = ROOT / 'Saved/Forge'
# name, body, part, roughly where, roughly which way it looks, radius in cm, only on pieces that begin like this, a fixed lift (None: as much as it takes)
SPOTS = [('Hood', 'courier', 'head', (9.5, 13.3, 143.0), (.1, 1, .2), 2.25, ('hood',), None),          # a brooch, above the lamp
         ('Shoulder', 'courier', 'torso', (25, -2.7, 148.2), (.62, .1, .78), 2.7, ('shoulder',), None),   # on the leather patch
         ('Pack', 'courier', 'pack', (3.6, -33, 108.6), (0, -1, 0), 5.0, None, None),                     # a plate, for whoever walks behind
         ('Pipe', 'host', 'body', (8.6, 19.05, 139.35), (0, 1, 0), 2.7, ('yoke',), 0.)]                   # on a guard: it hangs from the pipe across the chest


def soft(path):
    b = path.read_bytes()
    _, nv, nt, _, nb = struct.unpack_from('<5i', b)
    at = 20 + 32 * nb
    names = [b[20 + 32 * k:52 + 32 * k].split(b'\0')[0].decode() for k in range(nb)]
    return np.frombuffer(b[at:at + 96 * nv], '<f4').reshape(-1, 24).astype(float), np.frombuffer(b[at + 96 * nv:at + 96 * nv + 16 * nt], '<i4').reshape(-1, 4), names


def spread(v, t, step=.3):
    """Points all over the triangles, with their directions and the number of the triangle."""
    a, b, c = (v[t[:, k], :3] for k in range(3))
    n = np.cross(b - a, c - a)
    long = np.max([np.linalg.norm(b - a, axis=1), np.linalg.norm(c - a, axis=1), np.linalg.norm(c - b, axis=1)], axis=0)
    cuts, p, q, w = np.clip(np.ceil(long / step).astype(int), 1, 60), [], [], []
    for k in np.unique(cuts):
        m = cuts == k
        for i in range(k + 1):
            for j in range(k + 1 - i):
                p.append(a[m] + (b[m] - a[m]) * i / k + (c[m] - a[m]) * j / k)
                q.append(n[m])
                w.append(np.nonzero(m)[0])
    q = np.concatenate(q)
    return np.concatenate(p), q / np.maximum(1e-9, np.linalg.norm(q, axis=1))[:, None], np.concatenate(w)


def frame(out):
    up = np.array([0, 0, 1.]) - out * out[2]
    return np.cross(up, out), up / np.linalg.norm(up)


def seat(name, body, part, at, out, radius, only, lift):
    sheet = json.loads((FORGE / body / 'info.json').read_text())
    v, t, bones = soft(FORGE / body / f'{part}_0.fms')
    if only:
        t = t[[sheet['pieces'][int(k)].startswith(only) for k in v[t[:, 0], 14] * 256]]
    s, n, which = spread(v, t)
    at, out = np.array(at, float), np.array(out, float) / np.linalg.norm(out)
    if lift is None:
        for _ in range(12):
            x, up = frame(out)
            x = x / np.linalg.norm(x)
            d = s - at
            h, r = d @ out, np.hypot(d @ x, d @ up)
            near = np.nonzero((r < radius) & (np.abs(n @ out) > .25) & (h > -3) & (h < 4))[0]
            top = {}
            for i in near:                                      # of what lies on top of each other only the outermost counts
                c = (round(float(d[i] @ x) / .35), round(float(d[i] @ up) / .35))
                if c not in top or h[i] > h[top[c]]:
                    top[c] = i
            top = np.array(list(top.values()))
            fit = np.linalg.lstsq(np.c_[d[top] @ x, d[top] @ up, np.ones(len(top))], h[top], rcond=None)[0]
            out = out - fit[0] * x - fit[1] * up
            out /= np.linalg.norm(out)
            at = at + out * fit[2]
        h = (s[top] - at) @ out
        lift = max(0., float(h.max()) - .05 * radius + .02)     # the enamel lies .05 of the radius above the seat (Badge.cpp)
        print(f'{name:9s} the cloth under it: {h.min():+.2f} to {h.max():+.2f} cm, lifted by {lift:.2f}')
    else:
        top = np.nonzero(np.linalg.norm(s - at, axis=1) < 2.2)[0]
    at = at + out * lift
    _, up = frame(out)
    share = {}
    for i in top:
        for k in range(4):
            row = v[t[which[i], 0]]
            share[bones[int(row[16 + k])]] = share.get(bones[int(row[16 + k])], 0) + row[20 + k]
    most = sorted(share.items(), key=lambda z: -z[1])[:4]
    most = [(b, w) for b, w in most if w > .03 * sum(share.values())]
    total, lines = sum(w for _, w in most), []
    for b, w in most:
        r = np.array(sheet['rest'][b])
        axes = r[3:].reshape(3, 3)                              # x, y and z of the bone, one below the other
        lines.append('{TEXT("%s"),%.3ff,FVector(%s),FVector(%s),FVector(%s)}' % (b, w / total, *(','.join('%.4f' % c for c in axes @ k) for k in (at - r[:3], out, up))))
    print(f'{name:9s} at {at.round(2)} looks {out.round(3)} on', ', '.join(f'{b} {w / total:.0%}' for b, w in most))
    return '    {TEXT("%s"),%.2ff,%d,{%s}}' % (name, radius, len(lines), ',\n        '.join(lines))


def write():
    if not all((FORGE / s[1] / f'{s[2]}_0.fms').exists() for s in SPOTS):
        print('seats: the bodies are not here, nothing written')
        return
    (ROOT / 'Source/Dustwake/BadgeSeats.inl').write_text('// Written by Art/Milestone1/seats.py from the finished bodies. Change the body or the spot there, not this table.\n'
        '// For each bone that carries it: its share, and the place, the way it looks and the way up as that bone sees them.\nconst FSeat Seats[]={\n' + ',\n'.join(seat(*s) for s in SPOTS) + '};\n', 'utf-8', newline='\n')


if __name__ == '__main__':
    write()
