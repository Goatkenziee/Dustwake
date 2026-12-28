"""A real human body for our clothes.

The base mesh of MakeHuman and its measurements are in the public domain (CC0 1.0, see LICENSE.ASSETS.md there); its program is not
used. The body is grown to a man of average build and then laid over the joints of the game's own skeleton, bone by bone, so that
gloves, sleeves and coats can be cut on real anatomy and still move with every animation.

    python3 Art/Milestone1/person.py            fetches the files into Supply/body (4 MB, checked) and writes Saved/Crew/person.body

It reads the joints from Saved/Crew/manny.body, so on a computer with Unreal the same call fits the body to the true skeleton.
Axes, as everywhere in the Atelier: x to the left hand, y ahead, z up, centimetres."""
import hashlib, json, pathlib, struct, sys, urllib.request
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
HOME = ROOT / 'Supply/body'
FROM = 'https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/'
FILES = {
    'base.obj': ('3dobjs/base.obj', 1),
    'default.mhskel': ('rigs/default.mhskel', 1),
    'default_weights.mhw': ('rigs/default_weights.mhw', 1),
    'man.target': ('targets/macrodetails/caucasian-male-young.target', 1.),
    'muscle.target': ('targets/macrodetails/universal-male-young-maxmuscle-averageweight.target', .22),
    'measure.target': ('targets/macrodetails/proportions/male-young-averagemuscle-averageweight-idealproportions.target', .5),
}


def fetch():
    book = json.loads((pathlib.Path(__file__).with_suffix('.json')).read_text('utf-8'))
    HOME.mkdir(parents=True, exist_ok=True)
    for name, (path, _) in FILES.items():
        p = HOME / name
        if not p.exists():
            with urllib.request.urlopen(FROM + path, timeout=60) as r:
                b = r.read()
            assert hashlib.sha256(b).hexdigest() == book[name], f'{name} is not the file it was'
            p.write_bytes(b)
        assert hashlib.sha256(p.read_bytes()).hexdigest() == book[name], f'{name} is not the file it was'


def unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-9)


def turned(a, axis, angle):
    """Rodrigues: a turned about a unit axis."""
    c, s = np.cos(angle), np.sin(angle)
    return a * c + np.cross(axis, a) * s + axis * np.dot(axis, a) * (1 - c)


class Human:
    """The grown body in our axes: points, four-cornered faces, joints and weights of its own skeleton."""

    def __init__(self):
        v, quads, group = [], [], None
        for l in (HOME / 'base.obj').read_text().split('\n'):
            if l.startswith('v '):
                v.append([float(x) for x in l.split()[1:4]])
            elif l.startswith('g '):
                group = l[2:].strip()
            elif l.startswith('f ') and group == 'body':
                q = [int(x.split('/')[0]) - 1 for x in l.split()[1:]]
                quads.append(q if len(q) == 4 else q + q[-1:])
        v = np.array(v)
        for name, (_, k) in FILES.items():
            if name.endswith('.target'):
                for l in (HOME / name).read_text().split('\n'):
                    if l and l[0] != '#':
                        i, x, y, z = l.split(); v[int(i)] += k * np.array([float(x), float(y), float(z)])
        rig = json.loads((HOME / 'default.mhskel').read_text())
        weights = json.loads((HOME / 'default_weights.mhw').read_text())['weights']
        low = v[sorted({i for q in quads for i in q}), 1].min()
        self.all = np.stack([v[:, 0], v[:, 2], v[:, 1] - low], 1) * 10
        self.joint = {k: self.all[i].mean(0) for k, i in rig['joints'].items()}
        used = np.array(sorted({i for q in quads for i in q})); new = np.full(len(v), -1); new[used] = np.arange(len(used))
        self.p = self.all[used]; self.q = new[np.array(quads)][:, ::-1]          # one axis pair changes places, so the faces turn round
        self.w = {}
        for bone, L in weights.items():
            a = np.array(L); i = new[a[:, 0].astype(int)]; ok = i >= 0
            if ok.any():
                w = np.zeros(len(used)); w[i[ok]] = a[ok, 1]; self.w[bone] = w

    def head(self, bone): return self.joint[bone + '____head']

    def tail(self, bone): return self.joint[bone + '____tail']


def read_skeleton(path):
    b = path.read_bytes(); _, _, n, _ = struct.unpack_from('<4i', b); at = 16; names, up, P, R = [], [], [], []
    for _ in range(n):
        names.append(b[at:at + 32].split(b'\0')[0].decode()); up.append(struct.unpack_from('<i', b, at + 32)[0]); q = struct.unpack_from('<10f', b, at + 36); at += 76
        P.append(q[:3]); x, y, z, w = q[3:7]
        R.append([[1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)], [2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)], [2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)]])
    return names, np.array(up), np.array(P, float), np.array(R, float)


def subdivide(p, q, W):
    """One step of Catmull and Clark, weights carried along."""
    n = len(p); X = np.concatenate([p, W], 1); F = X[q].mean(1)
    e = np.concatenate([q[:, [0, 1]], q[:, [1, 2]], q[:, [2, 3]], q[:, [3, 0]]]); f = np.tile(np.arange(len(q)), 4); s = np.sort(e, 1)
    key, first, inv, many = np.unique(s[:, 0] * n + s[:, 1], return_index=True, return_inverse=True, return_counts=True); inv = inv.reshape(-1)
    E = s[first]; mid = X[E].mean(1); Fsum = np.zeros((len(key), X.shape[1])); np.add.at(Fsum, inv, F[f]); inner = many == 2
    edge = np.where(inner[:, None], (mid * 2 + Fsum) / 4, mid)
    val = np.zeros(n); Q = np.zeros_like(X); np.add.at(Q, q.reshape(-1), np.repeat(F, 4, 0)); cf = np.bincount(q.reshape(-1), minlength=n)
    R = np.zeros_like(X); np.add.at(R, E.reshape(-1), np.repeat(mid, 2, 0)); val = np.bincount(E.reshape(-1), minlength=n)
    k = np.maximum(val, 1)[:, None]; point = (Q / np.maximum(cf, 1)[:, None] + 2 * R / k + (k - 3) * X) / k
    rim = np.zeros(n, bool); rim[E[~inner].reshape(-1)] = True; B = np.zeros_like(X); bn = np.zeros(n); b = E[~inner]
    if len(b): np.add.at(B, b.reshape(-1), np.repeat(X[b].mean(1), 2, 0)); np.add.at(bn, b.reshape(-1), 1)
    point = np.where(rim[:, None], (X * 2 + B) / (2 + np.maximum(bn, 1))[:, None], point)
    ne, m = n + len(q), len(q); e4 = inv.reshape(4, m) + ne; c = np.arange(m) + n
    quads = np.concatenate([np.stack([q[:, i], e4[i], c, e4[(i + 3) % 4]], 1) for i in range(4)])
    X = np.concatenate([point, F, edge]); return X[:, :3], quads, X[:, 3:]


def main():
    fetch(); H = Human(); names, up, P, R = read_skeleton(ROOT / 'Saved/Crew/manny.body'); at = {n: i for i, n in enumerate(names)}
    here = lambda n: P[at[n]]
    print(f'grown: {len(H.p)} points, {H.p[:, 2].max():.1f} cm tall')
    tall = here('head')[2] / H.head('head')[2]                  # how much larger everything is than the body we got

    # --- which bone of ours follows which bones of the body
    side = lambda n, s: n + s
    follow = {'root': 'pelvis', 'spine05': 'pelvis', 'spine04': 'spine_01', 'spine03': 'spine_02', 'spine02': 'spine_04', 'spine01': 'spine_05', 'neck01': 'neck_01', 'neck02': 'neck_01', 'neck03': 'neck_02'}
    for s, t in (('.L', '_l'), ('.R', '_r')):
        follow.update({'breast' + s: 'spine_05', 'clavicle' + s: 'clavicle' + t, 'shoulder01' + s: 'clavicle' + t, 'upperarm01' + s: 'upperarm' + t, 'upperarm02' + s: 'upperarm' + t, 'lowerarm01' + s: 'lowerarm' + t, 'lowerarm02' + s: 'lowerarm' + t, 'wrist' + s: 'hand' + t,
                       'pelvis' + s: 'pelvis', 'upperleg01' + s: 'thigh' + t, 'upperleg02' + s: 'thigh' + t, 'lowerleg01' + s: 'calf' + t, 'lowerleg02' + s: 'calf' + t, 'foot' + s: 'foot' + t})
        for i, f in enumerate(('index', 'middle', 'ring', 'pinky')):
            follow[f'metacarpal{i + 1}{s}'] = f'{f}_metacarpal{t}'
            for k in (1, 2, 3): follow[f'finger{i + 2}-{k}{s}'] = f'{f}_0{k}{t}'
        for k in (1, 2, 3): follow[f'finger1-{k}{s}'] = f'thumb_0{k}{t}'
        for a in range(1, 6):
            for k in (1, 2, 3): follow[f'toe{a}-{k}{s}'] = 'ball' + t
    W = np.zeros((len(H.p), len(names)))
    for bone, w in H.w.items(): W[:, at[follow.get(bone, 'head')]] += w
    W /= np.maximum(W.sum(1, keepdims=True), 1e-9)

    # --- where every one of our bones finds itself in the body: an origin, a direction with a length, and a second direction that stops it from rolling
    seat = {}

    def lay(ours, a0, a1, ra, b0, b1, rb, thick):
        """a: in the body, b: on our skeleton. ra, rb: second directions."""
        def frame(o, e, r):
            x = unit(e - o); y = unit(r - x * np.dot(r, x)); return np.stack([x, y, np.cross(x, y)])
        A, B = frame(a0, a1, ra), frame(b0, b1, rb); k = np.linalg.norm(b1 - b0) / np.linalg.norm(a1 - a0)
        seat[ours] = (B.T @ np.diag([k, thick, thick]) @ A, a0, b0)

    ahead, upward = np.array([0, 1., 0]), np.array([0, 0, 1.])
    trunk = [('pelvis', 'spine05', 'spine_01'), ('spine_01', 'spine04', 'spine_02'), ('spine_02', 'spine03', 'spine_04'), ('spine_04', 'spine02', 'spine_05'), ('spine_05', 'spine01', 'neck_01')]
    broad = np.linalg.norm(here('upperarm_l') - here('upperarm_r')) / np.linalg.norm(H.head('upperarm01.L') - H.head('upperarm01.R'))
    # The trunk is one shape: it is stretched as a whole between hip and neck, and moved slice by slice to lie round our spine.
    zA = np.array([0, H.head('upperleg01.L')[2], H.head('spine03')[2], H.head('spine02')[2], H.head('clavicle.L')[2], H.head('neck01')[2], H.head('head')[2]])
    zB = np.array([0, here('thigh_l')[2], here('spine_02')[2] + 1.5, here('spine_04')[2] - .5, here('clavicle_l')[2], here('neck_01')[2] + 1, here('head')[2]])
    yA = np.array([H.head('upperleg01.L')[1], H.head('upperleg01.L')[1], H.head('spine03')[1], H.head('spine02')[1], H.head('neck01')[1] - 3, H.head('neck01')[1], H.head('head')[1]])
    yB = np.array([here('thigh_l')[1], here('thigh_l')[1], here('spine_02')[1], here('spine_04')[1], here('neck_01')[1] - 1, here('neck_01')[1] + 1.4, here('head')[1] + 1.2])
    # The spine of the skeleton runs where the bones are, 6 to 8 cm in front of the skin of the back; the body's own joints lie in the same place.
    head_k = tall * 1.0

    def body_part(p):
        z = p[:, 2]; nz = np.interp(z, zA, zB); nz = np.where(z > zA[-1], zB[-1] + (z - zA[-1]) * head_k, nz)
        y0, y1 = np.interp(z, zA, yA), np.interp(z, zA, yB); wide = np.interp(z, [zA[1], zA[3], zA[4], zA[5], zA[6]], [tall, tall, min(broad * 1.02, tall * 1.03), tall, head_k])
        return np.stack([p[:, 0] * wide, y1 + (p[:, 1] - y0) * np.interp(z, [zA[1], zA[4], zA[5], zA[6]], [tall, tall, tall, head_k]), nz], 1)

    out = np.zeros_like(H.p); T = body_part(H.p); middle = [n for n in names if n in ('pelvis', 'head') or n.startswith(('spine', 'neck'))]
    for n in middle: out += W[:, [at[n]]] * T

    for s, t, m in (('.L', '_l', 1), ('.R', '_r', -1)):
        sh, el, wr = H.head('upperarm01' + s), H.head('lowerarm01' + s), H.head('wrist' + s); Sh, El, Wr = here('upperarm' + t), here('lowerarm' + t), here('hand' + t)
        na, nb = np.cross(el - sh, wr - el) * m, np.cross(El - Sh, Wr - El) * m
        # collar bone: the shoulder joint goes home, the rest follows the trunk
        c0, c1 = H.head('clavicle' + s), sh; C0, C1 = body_part(c0[None])[0], Sh
        lay('clavicle' + t, c0, c1, upward, C0, C1, upward, tall)
        lay('upperarm' + t, sh, el, na, Sh, El, nb, tall * 1.02); lay('lowerarm' + t, el, wr, na, El, Wr, nb, tall)
        # hand: from the wrist to the knuckle of the middle finger, flat like the row of knuckles
        ka = {f: H.head(f'finger{i + 2}-1{s}') for i, f in enumerate(('index', 'middle', 'ring', 'pinky'))}; kb = {f: here(f'{f}_01{t}') for f in ka}
        ca, cb = ka['index'] - ka['pinky'], kb['index'] - kb['pinky']; palm = np.linalg.norm(cb) / np.linalg.norm(ca)
        lay('hand' + t, wr, ka['middle'], ca, Wr, kb['middle'], cb, tall * 1.04)
        hand = seat['hand' + t]
        for i, f in enumerate(('index', 'middle', 'ring', 'pinky')):
            chain = [H.head(f'finger{i + 2}-{k}{s}') for k in (1, 2, 3)] + [H.tail(f'finger{i + 2}-3{s}')]; bones = [here(f'{f}_0{k}{t}') for k in (1, 2, 3)]
            tip = np.linalg.norm(chain[3] - chain[2]) * np.linalg.norm(bones[2] - bones[1]) / np.linalg.norm(chain[2] - chain[1]); tip = max(tip, np.linalg.norm(bones[2] - bones[1]) * .80)
            bones.append(bones[2] + R[at[f'{f}_03{t}']][0] * m * tip)
            # knuckles: the bone in the palm moves with its finger
            lay(f'{f}_metacarpal{t}', wr, chain[0], ca, Wr, bones[0], cb, tall * 1.04)
            for k in range(3): lay(f'{f}_0{k + 1}{t}', chain[k], chain[k + 1], ca, bones[k], bones[k + 1], cb, tall * 1.06)
        chain = [H.head(f'finger1-{k}{s}') for k in (1, 2, 3)] + [H.tail(f'finger1-3{s}')]; bones = [here(f'thumb_0{k}{t}') for k in (1, 2, 3)]
        bones.append(bones[2] + R[at[f'thumb_03{t}']][0] * m * np.linalg.norm(bones[2] - bones[1]) * .92)
        # the nail of the thumb looks away from the palm and up; on our skeleton that is the second axis of the bone
        nail = np.cross(ca, ka['middle'] - wr) * m; nail = unit(unit(nail) * .75 + unit(ca) * .55)
        for k in range(3): lay(f'thumb_0{k + 1}{t}', chain[k], chain[k + 1], nail, bones[k], bones[k + 1], R[at[f'thumb_0{k + 1}{t}']][1] * m, tall * 1.06)
        # legs
        hp, kn, an = H.head('upperleg01' + s), H.head('lowerleg01' + s), H.head('foot' + s); Hp, Kn, An = here('thigh' + t), here('calf' + t), here('foot' + t)
        lay('thigh' + t, hp, kn, ahead, Hp, Kn, ahead, tall); lay('calf' + t, kn, an, ahead, Kn, An, ahead, tall)
        toe = np.mean([H.head(f'toe{a}-1{s}') for a in range(1, 6)], 0); Toe = here('ball' + t)
        lay('foot' + t, an, toe, upward, An, Toe, upward, tall); lay('ball' + t, toe, toe + ahead * 6, upward, Toe, Toe + ahead * 6 * tall, upward, tall)

    for n, (M, a, b) in seat.items():
        w = W[:, [at[n]]]
        if w.any(): out += w * (b + (H.p - a) @ M.T)

    # --- the turning of the forearm is shared out over its twist bones, as the skeleton does it
    for t in ('_l', '_r'):
        for limb, end, twists in (('lowerarm', 'hand', ('lowerarm_twist_02', 'lowerarm_twist_01')), ('upperarm', 'lowerarm', ('upperarm_twist_01', 'upperarm_twist_02')), ('thigh', 'calf', ('thigh_twist_01', 'thigh_twist_02')), ('calf', 'foot', ('calf_twist_02', 'calf_twist_01'))):
            a, b = here(limb + t), here(end + t); d = b - a; L = np.linalg.norm(d); x = np.clip((out - a) @ d / L / L, 0, 1); knots = [(0., limb + t)] + sorted((float(np.dot(here(k + t) - a, d) / L / L), k + t) for k in twists if k + t in at)
            w = W[:, at[limb + t]].copy(); W[:, at[limb + t]] = 0
            for i, (k0, n) in enumerate(knots):
                k1 = knots[i + 1][0] if i + 1 < len(knots) else 9; km = knots[i - 1][0] if i else -9
                W[:, at[n]] += w * np.where(x < k0, np.clip((x - km) / max(k0 - km, 1e-6), 0, 1) if i else 1, np.clip((k1 - x) / max(k1 - k0, 1e-6), 0, 1))

    p, q, W = subdivide(out, H.q, W); p, q, W = subdivide(p, q, W) if '-fine' in sys.argv else (p, q, W)
    t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
    vol = np.einsum('ij,ij->i', p[t[:, 0]], np.cross(p[t[:, 1]], p[t[:, 2]])).sum() / 6000
    order = np.argsort(-W, 1)[:, :8]; w8 = np.take_along_axis(W, order, 1); w8 /= w8.sum(1, keepdims=True)
    f = open(ROOT / 'Saved/Crew/person.body', 'wb'); head = (ROOT / 'Saved/Crew/manny.body').read_bytes()[16:16 + 76 * len(names)]
    f.write(struct.pack('<4i', len(p), len(t), len(names), 1)); f.write(head)
    rec = np.zeros(len(p), np.dtype([('p', '<f4', 3), ('b', '<i4', 8), ('w', '<f4', 8)])); rec['p'] = p; rec['b'] = order; rec['w'] = w8; f.write(rec.tobytes())
    tri = np.zeros(len(t), np.dtype([('t', '<i4', 3), ('m', '<i4'), ('uv', '<f4', 6)])); tri['t'] = t; f.write(tri.tobytes()); f.close()
    print(f'person: {len(p)} points, {len(t)} triangles, {p[:, 2].max():.1f} cm tall, {vol:.1f} litres, every joint of {len(names)} kept')


if __name__ == '__main__':
    main()
