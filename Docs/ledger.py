#!/usr/bin/env python3
"""Writes Docs/ASSET_LEDGER.tsv: one line for every asset the game uses, saying where it is from, on what terms and how big it is.

    python3 Docs/ledger.py            writes the ledger and counts it
    python3 Docs/ledger.py --check    writes nothing; exit 1 if something has no line or its licence is not allowed

'-' means not recorded anywhere: never guessed. Saved/ and Supply/ are not in Git; where one of their folders is missing,
the lines the ledger already has for it are kept. Dates come from the download ledgers or from git (the clone may be shallow).
"""
import ast, collections, functools, hashlib, json, re, struct, subprocess, sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
LEDGER = ROOT / 'Docs/ASSET_LEDGER.tsv'
COLS = 'asset kind path source plan date license author size_cm pivot triangles_L0_L1_L2 textures lods used_as'.split()
EPIC = 'Epic EULA (setup.ps1, not in Git)'
# 'OpenAI output' is here only because ASSET_MANIFEST.md lists the four ChatGPT pictures under "Made for this project".
ALLOWED = {'own work', 'CC0-1.0', 'Public Domain', 'CC BY 4.0', 'CC BY 3.0', 'MIT', 'OFL-1.1', EPIC, 'OpenAI output'}
FIREARMS = 'the-free-firearm-sound-library'


def text(p):
    p = ROOT / p
    return p.read_text('utf-8', 'replace') if p.exists() else ''


def load(p):
    return json.loads(text(p) or '{}')


def git(*a):
    return subprocess.run(['git', '-C', str(ROOT), *a], capture_output=True, text=True).stdout


@functools.lru_cache(None)
def tracked(under):
    return git('ls-files', '-z', under).split('\0')[:-1]


DATES = {}


def date(*paths):
    """Day of the last commit that touched the first of these that Git knows (a folder: anything in it)."""
    if not DATES:
        day = ''
        for l in git('log', '--format=@%as', '--name-only').splitlines():
            if l.startswith('@'):
                day = l[1:]
                continue
            parts = l.split('/')
            for i in range(len(parts)):
                DATES.setdefault('/'.join(parts[:i + 1]), day)
    return next((DATES[p] for p in paths if p in DATES), '-')


def row(asset, kind, path, source, license, **k):
    r = dict.fromkeys(COLS, '-')
    r.update(asset=asset, kind=kind, path=path, source=source, license=license, **k)
    return {c: ' '.join(str(r[c]).split()) or '-' for c in COLS}


def nums(v):
    return ','.join(f'{x:.1f}'.replace('-0.0', '0.0') for x in v)


def head(p):
    with open(p, 'rb') as f:
        return struct.unpack('<4i', f.read(16))


def pixels(p):
    with Image.open(p) as im:
        return im.size[0]


def quoted(s):
    return set(re.findall(r'''["']([A-Za-z0-9_\-]+)["']''', s))


# ------------------------------------------------------------------------------------------------ what the game uses
def forge_sets():
    a = re.search(r'^SETS=(\[.*?\])', text('Art/Milestone1/forged.py'), re.M)
    b = re.search(r"^SETS = os\.environ\.get\('SETS', '([^']+)'", text('Art/Milestone1/forge.py'), re.M)
    found = (ast.literal_eval(a[1]) if a else []) + (b[1].split() if b else []) + ['courier', 'plates', 'host', 'stoker', 'vielle']
    return list(dict.fromkeys(found))


def kit_names():
    return sorted(p.stem for p in (ROOT / 'Saved/Kit').glob('*.json'))


def scan_book():
    """name -> (kind, ledger file) for every download of supply.py."""
    out = {}
    for f in ('Art/World/supply.json', 'Art/World/supply_extra.json'):
        for kind, names in load(f).items():
            for n in names:
                out.setdefault(n, (kind, f))
    return out


def scan_uses(names):
    """name -> the programs that name it."""
    label = {'surfaces.inl': 'building surfaces', 'photos.py': 'paint of guns and clothes', 'scans.py': 'props and surfaces', 'world.py': 'kit materials',
             'surfaces.py': 'world surfaces', 'outside.py': 'the view outside'}
    uses = collections.defaultdict(set)
    for f in tracked('Art') + tracked('Bench/web'):
        if not f.endswith(('.py', '.cpp', '.inl', '.h')) or f.endswith('/supply.py'):
            continue
        s = text(f)
        hit = quoted(s) & names
        if f.endswith('outside.py'):
            hit |= {n for n in names if f"'{n}.hdr'" in s}
        for n in hit:
            uses[n].add(label.get(Path(f).name, Path(f).name))
    return uses


def sound_uses():
    packs = load('Art/Milestone1/Sound/takes.json').get('packs', {})
    used = quoted(text('Art/Milestone1/Sound/shelf.py')) & set(packs)
    if FIREARMS in text('Art/Milestone1/Sound/tool_cut.cpp'):
        used.add(FIREARMS)
    return used


# ------------------------------------------------------------------------------------------------ one function per origin
def forge():
    maker = {'courier': 'crew_courier.cpp', 'plates': 'crew_plates.cpp', 'host': 'crew_host.cpp', 'stoker': 'crew_host.cpp', 'vielle': 'vielle.cpp', 'meds': 'meds.cpp', 'arms': 'crew_arms.cpp'}
    for s in forge_sets():
        d = ROOT / 'Saved/Forge' / s
        if not (d / 'info.json').exists():
            continue
        info = json.loads((d / 'info.json').read_text('utf-8'))
        prog = 'Art/Milestone1/Atelier/' + maker.get(s, f'arms_{s}.cpp')
        pics = sorted(p for p in d.iterdir() if p.suffix in ('.png', '.jpg'))
        tex = ','.join(p.stem for p in pics) + ' ' + '/'.join(map(str, sorted({pixels(p) for p in pics}))) + 'px (shared by the set)'
        base = ', MakeHuman CC0 body under it' if s in ('courier', 'arms', 'host', 'stoker') else ''
        parts = collections.defaultdict(list)
        for f in sorted(d.glob('*.fm[ds]')):                            # a soft part cut out of a larger one by tailor.py has no stiff twin
            if f.suffix == '.fmd' or not f.with_suffix('.fmd').exists():
                parts[f.stem.rsplit('_', 1)[0]].append(f)
        for part, files in sorted(parts.items()):
            _, nv, _, _, *bones = np.fromfile(files[0], '<i4', 5) if files[0].suffix == '.fms' else head(files[0])
            wide, at = (24, 20 + 32 * int(bones[0])) if files[0].suffix == '.fms' else (16, 16)
            v = np.fromfile(files[0], '<f4', int(nv) * wide, offset=at).reshape(int(nv), wide)[:, :3]
            joint = info['parts'].get(part)
            soft = (d / f'{part}_0.fms').exists()
            yield row(f'{s}/{part}', 'forge', f'Saved/Forge/{s}/{files[0].name}', f'the Forge, {prog}{base}', 'own work', plan='own tool', date=date(prog),
                      size_cm='x'.join(f'{x:.1f}' for x in np.ptp(v, 0)), pivot='joint at ' + nums(joint['at']) if joint else '-',
                      triangles_L0_L1_L2='/'.join(str(head(f)[2]) for f in files), textures=tex, lods=len(files), used_as='skinned mesh' if soft else 'mesh')
    if (ROOT / 'Saved/Forge/Torch.ies').exists():
        yield row('Torch.ies', 'forge', 'Saved/Forge/Torch.ies', 'computed by Art/Milestone1/torch.py', 'own work', plan='own tool',
                  date=date('Art/Milestone1/torch.py'), used_as='light profile of the shoulder lamp')


def kit():
    src = {f: quoted(text(f)) for f in tracked('Art/World/Kit') if f.endswith(('.cpp', '.inl'))}
    spots = collections.Counter(s[0] for s in load('Saved/World/cecilia.json').get('spots', []))
    letters = {'c': 'c_parts', 'd': 'd_parts', 'o': 'o_yard', 'w': 'own_props'}
    for n in kit_names():
        d = json.loads((ROOT / f'Saved/Kit/{n}.json').read_text('utf-8'))
        files = [p for p in (ROOT / f'Saved/Kit/{n}_{k}.kit' for k in range(3)) if p.exists()]
        prog = next((f for f, q in src.items() if n in q), None)
        if not prog:    # names the program puts together, like s_rack_end_ plus a number
            prog = max(((len(w), f) for f, q in src.items() for w in q if w.startswith(n[:2]) and w.endswith('_') and n.startswith(w)), default=(0, None))[1]
        if n.startswith('w_'):
            prog = None
        if not prog and n[0] in letters:
            prog = f'Art/World/Kit/{letters[n[0]]}.cpp'
        yield row(n, 'kit', f'Saved/Kit/{n}_0.kit', f'own generator, {prog or "Art/World/Kit"}', 'own work', plan='own tool',
                  date=date(prog or 'Art/World/Kit', 'Art/World/Kit'), size_cm='x'.join(f'{x:.1f}' for x in d['size']),
                  pivot='box starts at ' + nums(d['low']), triangles_L0_L1_L2='/'.join(str(head(p)[2]) for p in files) or '-',
                  textures='shared kit materials', lods=len(files) or '-',
                  used_as=f'hospital, placed {spots[n]}x' if spots[n] else 'stand-in for a scan (browser preview)' if n.startswith('w_') else 'imported by world.py, not placed')


@functools.lru_cache(None)
def authors():
    """Poly Haven authors as CREDITS.txt states them: 'Title  |  Author' or 'name  Author' or 'Author', then the address."""
    out, last = {}, ''
    for l in text('CREDITS.txt').splitlines():
        m = re.search(r'https://polyhaven\.com/a/(\w+)', l)
        if not m:
            last = l.strip()
            continue
        before = l[:m.start()].strip(' |')
        who = before or (last.split('|')[-1].strip() if '|' in last else re.split(r'\s{2,}', last)[-1])
        if who and len(who) < 60 and not who.startswith('http') and '.' not in who:
            out.setdefault(m[1], who)
    return out


def scans():
    book, who = scan_book(), authors()
    uses = scan_uses(set(book))
    kinds = {'tex': 'scan-texture', 'mod': 'scan-model', 'sky': 'scan-sky', 'amb': 'scan-texture'}
    for n, (kind, ledger) in sorted(book.items()):
        d = ROOT / 'Supply/scans' / n
        path = f'Supply/sky/{n}.hdr' if kind == 'sky' else f'Supply/scans/{n}'
        pics = sorted(p for p in d.rglob('*') if p.suffix.lower() in ('.jpg', '.png')) if kind != 'sky' else []
        here = (ROOT / path).exists()
        tex = f'{len(pics)} maps {max(map(pixels, pics))}px' if pics else '-'
        if kind == 'sky' and here:
            with open(ROOT / path, 'rb') as f:
                m = re.search(rb'[-+]Y (\d+) [-+]X (\d+)', f.read(2000))
            tex = f'HDR {int(m[2])}x{int(m[1])}' if m else '-'
        amb = kind == 'amb'
        yield row(n, kinds[kind], path, ('ambientcg.com' if amb else f'polyhaven.com/a/{n}') + f' ({ledger})', 'CC0-1.0', plan='CC0 mirror', date=date(ledger),
                  author='Lennart Demes' if amb else who.get(n, '-'), textures=tex,
                  used_as=', '.join(sorted(uses[n])) or 'downloaded, no program names it')


def pieces():
    placed = collections.Counter(s[0] for s in load('Saved/World/cecilia.json').get('spots', []))
    ours = (ROOT / 'Art/World/relabel.py').read_text().split('SIGNS = {')[1]
    for n, p in sorted(load('Saved/World/scan/pieces.json').items()):
        size = [b - a for a, b in zip(p['low'], p['high'])]
        tex = {Path(m[k]).name for m in p['materials'] for k in ('color', 'normal', 'arm', 'glow') if m[k]}
        px = sorted(set(re.findall(r'_(\dk)\.', ' '.join(tex))))
        yield row(n, 'scan-piece', f'Saved/World/scan/{n}.kit', f'cut by Art/World/scans.py from {p["scan"]} (polyhaven.com)' + (', our own lettering by Art/World/relabel.py' if f"'{p['scan']}_" in ours else ''), 'CC0-1.0', plan='CC0 mirror',
                  date=date('Art/World/scans.py'), author=authors().get(p['scan'], '-'), size_cm='x'.join(f'{x:.1f}' for x in size),
                  pivot='box starts at ' + nums(p['low']), triangles_L0_L1_L2=f'{p["triangles"]}/-/-', textures=f'{len(tex)} maps {"/".join(px)}'.strip(),
                  lods=1, used_as=f'hospital, placed {placed[n]}x' if placed[n] else 'imported, not placed')


def building():
    for f in sorted((ROOT / 'Saved/World/shell').glob('*.room')):
        yield row(f.stem, 'room', f'Saved/World/shell/{f.name}', 'own generator, Art/World/Cecilia', 'own work', plan='own tool',
                  date=date('Art/World/Cecilia'), used_as='hospital shell')
    for n in ('light/out/Light.png', 'light/out/Air.png', 'light/out/Ball.png', 'picture/Outside.png'):
        f = ROOT / 'Saved/World' / n
        if not f.exists():
            continue
        out = n.startswith('picture')
        yield row(f.stem, 'building-map', f'Saved/World/{n}', 'Art/World/outside.py from the snowy_cemetery sky (polyhaven.com)' if out else 'own light calculation, Art/World/light.py',
                  'CC0-1.0' if out else 'own work', plan='CC0 mirror' if out else 'own tool', date=date('Art/World/outside.py' if out else 'Art/World/light.py'),
                  textures=f'{pixels(f)}px', used_as='view from the windows' if out else 'baked light of the hospital')


def pack_licence(name, listed):
    """A pack's own licence file beats the label of its download page."""
    for f in (ROOT / 'Supply/sound' / name).rglob('*'):
        if f.suffix.lower() in ('.txt', '.md', '') and re.search('licen|creativecommons|readme|copying', f.name, re.I) and f.is_file():
            s = f.read_text('utf-8', 'replace')
            if re.search(r'by-nc|non-?commercial', s, re.I):
                return 'CC BY-NC', f.name
            if re.search(r'by-sa|share.?alike', s, re.I):
                return 'CC BY-SA', f.name
            if re.search(r'\bGPL\b|General Public License', s):
                return 'GPL', f.name
            m = re.search(r'licenses/by/(\d\.0)|Attribution (\d\.0)', s)
            if m:
                return f'CC BY {m[1] or m[2]}', f.name
    return listed, None


def sounds():
    j, used = load('Art/Milestone1/Sound/takes.json'), sound_uses()
    for n, p in sorted(j.get('packs', {}).items()):
        lic, own = pack_licence(n, p.get('license', '-'))
        firearms = n == FIREARMS
        note = f' (own file {own} says {lic}; takes.json says {p.get("license")})' if own and lic != p.get('license') else ''
        yield row(n, 'sound-pack', f'Supply/sound/{n}', p.get('page', '-') + note, lic, plan='CC0 mirror', date=j.get('fetched', '-'),
                  author='Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney' if firearms else '-',
                  used_as=f'{len(p["files"])} files, ' + ('cut into the sound bank' if n in used else 'in stock, not in the game'))
    bank = 'Art/Milestone1/Sound/foundry.cpp'
    groups = re.findall(r'FSet (\w+)\{(\d+),(\d+)\}', text('Source/Dustwake/Takes.h'))
    yield row('Foundry.dwr', 'sound-bank', 'Content/FieldTakes/Foundry.dwr', 'own sound foundry, CC0 recordings inside; built locally, ignored by Git', 'own work',
              plan='own tool', date=date('Source/Dustwake/Takes.h'), used_as=f'{sum(int(c) for _, _, c in groups)} takes in {len(groups)} groups')
    for n, first, count in groups:
        yield row(n, 'sound-group', 'Source/Dustwake/Takes.h', f'own sound foundry ({bank})', 'own work', plan='own tool', date=date('Source/Dustwake/Takes.h'),
                  used_as=f'{count} takes from number {first} of Foundry.dwr')


def body():
    for n in load('Art/Milestone1/person.json'):
        yield row(n, 'body', f'Supply/body/{n}', 'MakeHuman bundled asset (Art/Milestone1/person.json)', 'CC0-1.0', plan='bundled asset',
                  date=date('Art/Milestone1/person.json'), author='The MakeHuman team', used_as='base of courier, arms and guards')


def epic():
    for l in text('Config/EpicFiles.txt').splitlines():
        if l.count('|') == 2 and not l.startswith('#'):
            path = l.split('|')[1]
            yield row(Path(path).stem, 'epic', path, 'Unreal Engine 5.8 template (Config/EpicFiles.txt)', EPIC, plan='Epic EULA', author='Epic Games',
                      used_as='mannequin, animation or effect')


# What Art/Milestone1/surfaces.py makes its maps of, and the pictures Docs/History/ImportScripts/forge.py names.
MAPS = {'Plaster': 'cracked_concrete_wall', 'Paint': 'rusty_painted_metal', 'Sheet': 'corrugated_iron_03', 'Gravel': 'concrete_debris', 'Dirt': 'road_damaged_2',
        'Weave': 'denim_fabric_04'}
OLDMAPS = {'Slab': 'cracked_concrete_wall', 'Rust': 'rusty_painted_metal', 'Tarmac': 'road_damaged_2', 'Rubble': 'concrete_debris', 'Zinc': 'corrugated_iron_03',
           'Jacket': 'denim_fabric_04'}
# The banks of older takes, each with its program and the strictest licence CREDITS.txt states for what went into it.
BANKS = {'Choir': ('Art/Field/pack.py', 'CC BY 4.0'), 'Feel': ('Art/Feel/takes.py', 'CC BY 4.0'), 'Handling': ('Art/Handling/receiver.py', 'CC0-1.0'),
         'Hunt': ('Art/Shift/iron.py', 'CC BY 4.0'), 'Resonance': ('Art/Reclaim/echo.py', 'CC BY 4.0'), 'Studio': ('Art/Production/session.py', 'CC BY 4.0'),
         'Switchyard': ('Art/Switchyard/timbre.py', 'CC BY 4.0'), 'Weather': ('Art/Weather/weatherbank.py', 'CC0-1.0'),
         'Works': ('Art/Works/reports.py', 'CC0-1.0'), 'Wren': ('Art/Wren Session/Pack Wren.py', 'CC BY 4.0')}


def content_line(f):
    p, who = Path(f), authors()
    stem, top = p.stem, f.split('/')[1]

    def line(source, license='own work', **k):
        k.setdefault('plan', {'own work': 'own tool', '-': '-'}.get(license, 'free download'))
        k.setdefault('used_as', top.lower())
        return row(p.name, 'content', f, source, license, date=date(f), **k)

    def scan(name, how):
        return line(f'polyhaven.com/a/{name}, {how}', 'CC0-1.0', author=who.get(name, '-'))

    if top == 'Type':
        name = 'Barlow Condensed' if stem.startswith('Barlow') else 'Courier Prime'
        return line(f'{name}, licence file beside it', 'OFL-1.1', author=f'The {name.split()[0] if name.startswith("Barlow") else name} Project Authors',
                    used_as='licence text' if p.suffix == '.txt' else 'typeface')
    if stem in BANKS and p.suffix == '.dwpcm':
        prog, lic = BANKS[stem]
        return line(f'own edit of the recordings in CREDITS.txt, {prog}', lic, used_as='older selectable sound bank')
    if f.startswith('Content/Relay/Audio/'):
        if stem in ('Drift', 'Surge'):
            return line('music excerpt, played as the score (ASSET_MANIFEST.md, which of the two pieces is not recorded)', 'CC BY 4.0',
                        author='Scott Buckley', used_as='music')
        return line('older sound set: own edits of CC0 recordings, some with the OpenAIR kiln echo (CREDITS.txt); which in which file is not recorded',
                    'CC BY 4.0', used_as='older sound')
    if f == 'Content/Wardrobe/Kitbag.dwm':
        return line('the Forge, packed by Art/Milestone1/kitbag.py', used_as='small sculpted pieces')
    if f == 'Content/Wardrobe/Depot.dws':
        return line('Poly Haven models batched by Art/Works/dock.py (CREDITS.txt, LOADING BAY)', 'CC0-1.0', used_as='loading bay')
    if f == 'Content/Wardrobe/Station.dws':
        return line('five Poly Haven models packed by Art/Weather/assetswind.py', 'CC0-1.0', used_as='street station')
    if f == 'Content/Choir.umap':
        return line('own map, refers to Epic template files', used_as='map')
    base = re.sub(r'^(SM|SK|T|M)_', '', stem)
    if not stem.startswith(('smoke_', 'spark_', 'star_')):
        base = re.sub(r'_[ADNMEGOCS]$', '', base)
    base = re.sub(r'^T_', '', base)
    if base in ('cement', 'road', 'sky', 'courier') and top == 'Relay':
        return line(f'picture generated with ChatGPT (Art/{base}.png, ASSET_MANIFEST.md)', 'OpenAI output', plan='-')
    if f.startswith('Content/World/Maps/'):
        if base in MAPS:
            return scan(MAPS[base], 'packed by Art/Milestone1/surfaces.py')
        if base in ('Form', 'Road'):
            return line('relief of a ChatGPT picture (Art/cement.png, road.png) by surfaces.py', 'OpenAI output', plan='-')
        return line('computed, Art/Milestone1/weather.py and surfaces.py')
    if top == 'World':
        return line('own, Art/Milestone1 (materials.py, kit.py, cast.py)')
    if base in ('smoke_05', 'spark_04', 'star_07', 'Plume', 'Soot', 'Sunburst', 'Flake'):
        return line('Kenney Particle Pack 1.1', 'CC0-1.0', author='Kenney')
    if base in ('Ruck', 'Rucksack'):
        return line('Sketchfab "Survival Guitar Backpack"', 'CC BY 4.0', author='Berk Gedik', used_as='older backpack')
    if base in OLDMAPS and not stem.startswith('SM_'):
        return scan(OLDMAPS[base], 'per Docs/History/ImportScripts/forge.py')
    if base.startswith('Nettle'):
        return scan('weed_plant_02', 'per Docs/History/ImportScripts/forge.py')
    if base == 'SteelNight':        # its occlusion and roughness picture is the same as that scan's (match .9993 of 1)
        return scan('metal_plate_02', 'found by comparing it with every Poly Haven scan')
    if base == 'SteelCream' and stem.startswith('M_'):
        return line('own material: three pictures and a few numbers (Art/Foundry)')
    if base == 'SteelCream':        # three pictures nobody wrote down an origin for. The first import on a PC puts ours in their place: then their sums change
        old = {'316d2e2a20f6', '9da531fb85f7', 'c74502143e31'}
        text = (ROOT / f).read_bytes()[:200].decode('latin1')
        if any(k in text for k in old) or hashlib.sha256((ROOT / f).read_bytes()).hexdigest()[:12] in old:
            return line('origin of the picture not recorded. Art/Milestone1/forge.py replaces it with Art/Foundry/steel.py', '-')
        return line('ambientCG PaintedMetal012 with own stripes, Art/Foundry/steel.py', 'CC0-1.0', author='ambientCG')
    skins = {re.sub(r'Skin\d.*', '', Path(x).stem[2:]) for x in tracked('Art/Foundry/Maps') if 'Skin' in x}
    if 'Skin' in base or base in skins:
        return line('Blender import with its own skin: a Poly Haven model (CREDITS.txt), which one is not recorded', 'CC0-1.0')
    return line('own Blender model or material (Art/Foundry, ASSET_MANIFEST.md)')


def content():
    for f in tracked('Content'):
        yield content_line(f)


# ------------------------------------------------------------------------------------------------ write and check
def key(r):
    return r['kind'], r['asset'], r['path']


def old_lines():
    lines = LEDGER.read_text('utf-8').splitlines()[1:] if LEDGER.exists() else []
    return [dict(zip(COLS, l.split('\t'))) for l in lines]


def hidden(r):
    """A line about a folder outside Git that this machine does not have."""
    parts = r['path'].split('/')
    return parts[0] in ('Saved', 'Supply') and not (ROOT / parts[0] / parts[1]).exists()


def build():
    new = [r for f in (forge, kit, scans, pieces, building, sounds, body, epic, content) for r in f()]
    old = {key(r): r for r in old_lines()}
    kept = {k: r for k, r in old.items() if hidden(r)}
    out = [kept.pop(key(r), r) for r in new] + list(kept.values())
    gone = sorted(d for d in ('Saved/Forge', 'Saved/Kit', 'Saved/World', 'Supply/scans', 'Supply/sky', 'Supply/sound', 'Supply/body') if not (ROOT / d).exists())
    if gone:
        print('not on this machine, old lines kept:', ', '.join(gone))
    return sorted(out, key=key)


def bad(rows):
    return [r for r in rows if r['license'] not in ALLOWED]


def shout(rows):
    wrong = bad(rows)
    if wrong:
        print(f'\n!!! {len(wrong)} LINES WITHOUT AN ALLOWED LICENCE (unknown, NC, SA, GPL or other):')
        for r in wrong:
            print(f'!!!   {r["license"]:10} {r["path"]}  [{r["used_as"]}]')


def check():
    rows = old_lines()
    paths = {r['path'] for r in rows}
    have = collections.defaultdict(set)
    for r in rows:
        have[r['kind']].add(r['asset'])
    missing = [('content', f) for f in tracked('Content') if f not in paths]
    sets = {a.split('/')[0] for a in have['forge']}
    missing += [('forge set', s) for s in forge_sets() if s not in sets]
    missing += [('kit piece', n) for n in kit_names() if n not in have['kit']]
    book = scan_book()
    listed = have['scan-texture'] | have['scan-model'] | have['scan-sky']
    in_use = set(scan_uses(set(book)))
    if (ROOT / 'Supply/scans').exists():
        in_use |= {p.name for p in (ROOT / 'Supply/scans').iterdir() if p.is_dir()}
    missing += [('scan', n) for n in sorted(in_use - listed)]
    missing += [('scan piece', n) for n in load('Saved/World/scan/pieces.json') if n not in have['scan-piece']]
    missing += [('sound pack', n) for n in sorted(sound_uses() - have['sound-pack'])]
    if missing:
        print(f'{len(missing)} without a line:')
        for kind, n in missing[:20]:
            print(f'  {kind}: {n}')
    shout(rows)
    ok = rows and not missing and not bad(rows)
    print(f'check {"passed" if ok else "FAILED"}: {len(rows)} lines, {len(missing)} missing, {len(bad(rows))} licence problems')
    return 0 if ok else 1


def main():
    if '--check' in sys.argv[1:]:
        sys.exit(check())
    rows = build()
    LEDGER.write_text(''.join('\t'.join(l) + '\n' for l in [COLS] + [[r[c] for c in COLS] for r in rows]), 'utf-8', newline='\n')
    print(f'{LEDGER.relative_to(ROOT)}: {len(rows)} lines')
    for col in ('kind', 'license'):
        print(f'per {col}: ' + ', '.join(f'{k} {v}' for k, v in sorted(collections.Counter(r[col] for r in rows).items())))
    shout(rows)


if __name__ == '__main__':
    main()
