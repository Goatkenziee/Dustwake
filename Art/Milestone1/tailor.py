"""Cuts the one body the workshop makes of a courier into the parts one can change: head, torso, sleeves, trousers, boots, harness, pack and what hangs on it.
Every corner of the body knows which of the hundred pieces it belongs to, so nothing is guessed and nothing is modelled twice. All parts keep the same bones, the
same pictures and their place in them. The uncut body moves to Saved/Forge/<set>/whole, the data sheet gets the new parts.
    python3 Art/Milestone1/tailor.py            after every run of forge.sh crew_courier with "mesh" in it (forged.py calls it by itself)"""
import array, json, pathlib, shutil, struct, sys

FORGE = pathlib.Path(__file__).resolve().parents[2] / 'Saved' / 'Forge'
MAGIC = 0x33544C46
# The first part carries the others in the game (leader pose), so it is the one that is always worn.
CUTS = {'courier': [
    ('torso', 'coat coat_lining shoulder'),
    ('head', 'hood hood_lining mask pane rim rim_screws valve filter blind cap scarf'),
    ('sleeves', 'left_sleeve right_sleeve left_glove left_strap left_buckle left_keeper right_glove right_strap right_buckle right_keeper'),
    ('trousers', 'trousers gaiters gaiter_'),
    ('boots', 'boots laces soles'),
    # The straps of the pack go under the hood, and what nobody sees there is cut away. So they stay with the harness: the pack alone is also what lies there when somebody has fallen.
    ('harness', 'belt belt_buckle rig mags medicine_ lamp lens mic lead satchel sash pack_straps low_straps chest_strap chest_buckle'),
    ('pack', 'sack lid strip tie_ pads frame tail tail_glass'),
    ('pockets', 'side_'),
    ('roll', 'blanket'),
    ('wireless', 'wireless whip'),
]}


def part_of(piece, cuts):
    """A name stands for itself, and with what follows for everything that begins like it (mags -> magsa_bag, tie_ -> tie_a)."""
    for name, words in cuts:
        if piece in words.split():
            return name
    best = max(((len(w), name) for name, words in cuts for w in words.split() if piece.startswith(w)), default=None)
    if best is None:
        raise SystemExit(f'tailor: nobody wears "{piece}". Give it to a part in CUTS.')
    return best[1]


def read(path):
    b = path.read_bytes()
    magic, nv, nt, slots, nb = struct.unpack_from('<5i', b)
    if magic != MAGIC:
        raise SystemExit(f'tailor: {path} is not a soft mesh')
    at = 20 + 32 * nb
    v, t = array.array('f'), array.array('i')
    v.frombytes(b[at:at + 96 * nv])
    t.frombytes(b[at + 96 * nv:at + 96 * nv + 16 * nt])
    return b[20:at], nb, v, t


def write(path, names, nb, v, t):
    slots = max([t[i + 3] for i in range(0, len(t), 4)], default=0) + 1
    path.write_bytes(struct.pack('<5i', MAGIC, len(v) // 24, len(t) // 4, slots, nb) + names + v.tobytes() + t.tobytes())


def cut(name):
    """Returns what was cut, or None if there is nothing new."""
    folder, cuts = FORGE / name, CUTS[name]
    whole = folder / 'whole'
    fresh = [folder / f'body_{k}.fms' for k in range(3)]
    if all(f.exists() for f in fresh):
        whole.mkdir(exist_ok=True)
        for f in [*folder.glob('body_*.fm[ds]')]:
            shutil.move(str(f), whole / f.name)
    source = [whole / f'body_{k}.fms' for k in range(3)]
    if not all(f.exists() for f in source):
        return None
    sheet = folder / 'info.json'
    info = json.loads(sheet.read_text('utf-8'))
    made = [folder / f'{part}_{k}.fms' for part, _ in cuts for k in range(3)]
    newest = max([f.stat().st_mtime for f in source] + [pathlib.Path(__file__).stat().st_mtime])
    if 'body' not in info['parts'] and all(f.exists() and f.stat().st_mtime >= newest for f in made):
        return None
    pieces = info['pieces']
    owner = [part_of(p, cuts) for p in pieces]
    told = {part: [] for part, _ in cuts}
    for k, path in enumerate(source):
        names, nb, v, t = read(path)
        seen = {part: ({}, array.array('f'), array.array('i')) for part, _ in cuts}
        for i in range(0, len(t), 4):
            a = t[i]
            piece = int(v[24 * a + 14] * 256)
            at, vs, ts = seen[owner[piece]]
            for c in t[i:i + 3]:
                if c not in at:
                    at[c] = len(at)
                    vs.extend(v[24 * c:24 * c + 24])
                ts.append(at[c])
            ts.append(t[i + 3])
        for part, (at, vs, ts) in seen.items():
            if not ts:
                raise SystemExit(f'tailor: level {k} of "{part}" is empty')
            write(folder / f'{part}_{k}.fms', names, nb, vs, ts)
            told[part].append(len(ts) // 4)
        if sum(n[k] for n in told.values()) != len(t) // 4:
            raise SystemExit('tailor: triangles got lost')
    seat = info['parts'].get('body') or info['whole']
    info['whole'] = seat
    info['parts'] = {part: seat for part, _ in cuts}
    info['worn'] = {part: [p for p, o in zip(pieces, owner) if o == part] for part, _ in cuts}
    sheet.write_text(json.dumps(info, indent=1), 'utf-8')
    return told


if __name__ == '__main__':
    for n in sys.argv[1:] or CUTS:
        r = cut(n)
        print(f'{n}: nothing new' if r is None else f'{n}: ' + ', '.join(f'{p} {"/".join(map(str, c))}' for p, c in r.items()))
