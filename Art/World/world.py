"""Brings Saint Cecilia into Unreal: textures, materials, meshes, and the level itself.

  STAGES=tex,mat,mesh,map  Art/Milestone1/make.sh world      (any subset; ONLY=name,name limits meshes; FRESH=1 imports again)

Reads what the offline workshops wrote (Saved/World: picture, skin, scan, shell, light/out and the lists; Saved/Kit) and writes /Game/Cecilia.
The light of the building is finished before it gets here (cecilia.sh light, Art/World/light.py) and lies inside the materials: no lamps, no light build.
"""
import json
import math
import os
import time
import traceback
from pathlib import Path

import unreal as u

BASE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
exec((BASE / 'Art/Milestone1/materials.py').read_text('utf-8').split('def main')[0])
HERE, ROOT, SAVED, SUPPLY = BASE / 'Art' / 'World', '/Game/Cecilia', BASE / 'Saved', BASE / 'Supply' / 'scans'
STAGES, ONLY, FRESH = os.environ.get('STAGES', 'tex,mat,mesh,map').split(','), [n for n in os.environ.get('ONLY', '').split(',') if n], os.environ.get('FRESH') == '1'
SLOTS = 'Paint Steel Chrome Iron Brass Copper Enamel Rubber Linen Leather Oak Pine Glass Jar Bulb Stone Paper Mesh'.split()
BLEND, SHADE, GROUP = u.BlendMode, u.MaterialShadingModel, u.TextureGroup


NOTE = SAVED / 'World/imported.json'
MARKS = json.loads(NOTE.read_text('utf-8')) if NOTE.exists() and not FRESH else {}


def mark(files, *more):
    """What an asset was made from: the contents of its files, and the settings."""
    h = hashlib.sha256(repr(more).encode())
    for f in files:
        h.update(f.read_bytes())
    return h.hexdigest()[:24]


def newer(path, m):
    """True when the asset is missing or was made from something else."""
    return MARKS.get(path) != m or not A.does_asset_exist(path)


def made(path, m):
    MARKS[path] = m


def keep():
    NOTE.parent.mkdir(parents=True, exist_ok=True)
    NOTE.write_text(json.dumps(MARKS), 'utf-8')


def maybe(x, **kw):
    """Settings one can do without: an engine that does not know one of them must not stop the work."""
    for k, v in kw.items():
        try:
            x.set_editor_property(k, v)
        except Exception as e:
            print('WORLD without', type(x).__name__, k, str(e).splitlines()[0][:120])
    return x


# ---------------------------------------------------------------------------------------------------------------- textures
def bring(jobs):
    """jobs: (source file, asset name, folder, kind)"""
    todo = [(*j, mark([j[0]], j[3])) for j in jobs]
    todo = [j for j in todo if newer(f'{ROOT}/{j[2]}/{j[1]}', j[4])]
    C = u.TextureCompressionSettings
    for k in range(0, len(todo), 12):
        part = todo[k:k + 12]
        T.import_asset_tasks([put(u.AssetImportTask(), filename=str(s), destination_path=f'{ROOT}/{f}', destination_name=n, automated=True, save=False, replace_existing=True) for s, n, f, _, _ in part])
        for s, n, f, kind, m in part:
            path = f'{ROOT}/{f}/{n}'
            t = load(path)
            if not t:
                raise RuntimeError(f'No texture {s}')
            put(t, srgb=kind == 'colour', never_stream=False, lod_group=GROUP.TEXTUREGROUP_WORLD_NORMAL_MAP if kind == 'normal' else GROUP.TEXTUREGROUP_WORLD,
                compression_settings={'colour': C.TC_DEFAULT, 'pack': C.TC_BC7, 'normal': C.TC_NORMALMAP, 'mask': C.TC_MASKS, 'sky': C.TC_VECTOR_DISPLACEMENTMAP}[kind])
            if kind == 'colour':
                put(t, compression_no_alpha=True)
            if kind == 'normal':
                put(t, flip_green_channel=True)
            if kind == 'sky':   # the world outside: read bit by bit by sky.hlsl, all round without a seam
                put(t, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, never_stream=True, address_x=u.TextureAddress.TA_WRAP, address_y=u.TextureAddress.TA_CLAMP)
            A.save_loaded_asset(t, False)
            made(path, m)
        keep()
        u.SystemLibrary.collect_garbage()
        print('WORLD textures', min(k + 12, len(todo)), 'of', len(todo))


def scans():
    return json.loads((SAVED / 'World/scan/pieces.json').read_text('utf-8'))


def tex():
    """The pictures Art/World/pictures.py packed: _C colour, _S slope and roughness, _H height; and the skins of the scanned furniture."""
    jobs = [(f, 'T_' + f.stem, 'Maps', 'colour' if f.stem.endswith('_C') else 'pack') for f in sorted((SAVED / 'World/picture').glob('*_?.jpg'))]
    skins = {}
    for p in scans().values():
        for m in p['materials']:
            for key, kind in (('color', 'colour'), ('normal', 'normal'), ('arm', 'mask'), ('glow', 'colour')):
                if m[key]:
                    n = Path(m[key]).stem.replace('_2k', '')
                    skins[n] = (SAVED / f'World/skin/{n}.jpg', 'T_' + n, 'Scan', kind)
    if len(jobs) < 100 or not skins:
        raise RuntimeError(f'only {len(jobs)} pictures and {len(skins)} skins: Saved/World is not complete')
    outside = SAVED / 'World/picture/Outside.png'
    if not outside.exists():
        raise RuntimeError('Saved/World/picture/Outside.png is missing: Art/World/outside.py')
    bring(jobs + [(outside, 'T_Outside', 'Maps', 'sky')] + list(skins.values()))


# --------------------------------------------------------------------------------------------------------------- materials
def cloud():
    return load('/Game/World/Maps/T_Cloud')


def detail(name):
    """The project's own fine structures: slope x, slope y, roughness, height."""
    return load(f'/Game/World/Maps/T_{name}')


def surf(name, half):
    return load(f'{ROOT}/Maps/T_{name}_{half}')


def means():
    return json.loads((SAVED / 'World/picture/means.json').read_text('utf-8'))


LUM = lambda c: .3 * c[0] + .6 * c[1] + .1 * c[2]


def four(g):
    """Red, green, blue and alpha of the points of a mesh in one wire."""
    vc, o = g.node('VertexColor'), g.node('AppendVector')
    g.link(vc, '', o, 'A')
    g.link(vc, 'A', o, 'B')
    return o, ''


def shine(g, *a, **kw):
    """The finished light of the building on a thing that never moves."""
    g.out(*g.daylight(False, *a, **kw), 'GLOW')


def wall():
    g = Graph('W_Wall')
    c = g.code('wall.hlsl', {
        **{f'{k}_{h}': g.image(f'{k}_{h}', surf(n, h), h != 'C') for k, n in (('A', 'long_white_tiles'), ('B', 'worn_plaster_wall')) for h in 'CSH'}, 'Cloud': g.image('Cloud', cloud(), True),
        'UV': (g.node('TextureCoordinate', coordinate_index=0), ''), 'V': four(g), 'N': g.facing(), 'ToneA': g.vector('ToneA', (.5, .5, .5, 1.), True), 'ToneB': g.vector('ToneB', (.3, .3, .3, 1.), True),
        'Mean': g.vector('Mean', (.5, .2, 1.5, 1.8), True), 'Turn': g.scalar('Turn', 0.), 'Rough': g.scalar('Rough', 1.)}, 3, [('Normal', 3), ('Rough_', 1), ('Spec', 1), ('Occ', 1)])
    for pin, prop in (('return', 'COLOR'), ('Normal', 'NORMAL'), ('Rough_', 'ROUGH'), ('Spec', 'SPEC'), ('Occ', 'OCC')):
        g.out(c, pin, prop)
    shine(g, (c, 'return'), g.world((c, 'Normal')), (c, 'Rough_'), occ=(c, 'Occ'), spec=(c, 'Spec'), wall=(g.node('TextureCoordinate', coordinate_index=1), ''), off=30., dark=0.)
    parent = g.finish()
    want = {'TileGreen': .19, 'TileWhite': .20, 'TileTeal': .22, 'Check': .30, 'Terrazzo': .26, 'FloorWhite': .32, 'Lino': .36, 'Quarry': .42, 'Marble': .34, 'PaintCream': .55, 'PaintGreen': .52, 'PaintBlue': .52, 'BrickPaint': .62}
    known = means()
    for line in (SAVED / 'World/surfaces.txt').read_text('utf-8').splitlines():
        q = line.split()
        name, a, b = q[1], q[2], q[9]
        sa, ta, ka, turn, sb, tb, kb = float(q[3]), list(map(float, q[4:7])), float(q[7]), int(q[8]), float(q[10]), list(map(float, q[11:14])), float(q[14])
        variant('L_' + name, parent, {f'{k}_{h}': surf(n, h) for k, n in (('A', a), ('B', b)) for h in 'CSH'},
                {'ToneA': ta + [ka], 'ToneB': tb + [kb], 'Mean': [LUM(known[a]), LUM(known[b]), sa, sb]}, {'Turn': turn, 'Rough': want.get(name, .8) / max(known[a][3], .05)})


# The workshop's 18 materials: fine structure, colour, coat, what lies under it, look; then the scan it is made of: name, metres (below 0: grain the other way), how strong, how much of its own colour.
# The same table is in the browser preview (Bench/web/page/render.js, KIT).
STUFF = {
    'Paint': ('Enamel', (1, 1, 1, 1), (.42, 0, .85, 1), (1, 1, 1, 1), (1.2, .55, 0, 1)),
    'Steel': ('Enamel', (.46, .45, .43, 0), (.38, 1, .85, 0), (1, 1, 1, .75), (.9, .5, 0, .9), ('steel', .9, .5, .15)),
    'Chrome': ('Enamel', (.62, .61, .58, 0), (.16, 1, .80, 0), (1, 1, 1, .5), (.5, .2, 0, .7), ('chrome', .8, .3, 0)),
    'Iron': ('chips', (.13, .125, .12, 0), (.62, .6, .90, 0), (1, 1, 1, .8), (.35, .9, 0, 1), ('iron', 1.2, .7, .25)),
    'Brass': ('Enamel', (.55, .40, .17, 0), (.34, 1, .72, 0), (.42, .62, .48, .55), (.7, .35, 0, .8), ('brass', .6, .5, .2)),
    'Copper': ('Enamel', (.60, .30, .17, 0), (.36, 1, .78, 0), (.34, .86, .68, .7), (.7, .35, 0, .8), ('copper', .6, .6, .2)),
    'Enamel': ('Enamel', (1, 1, 1, 1), (.13, 0, .80, .3), (.5, .45, .45, .8), (2.2, .12, 0, .9)),
    'Rubber': ('Hide', (.035, .034, .033, 0), (.70, 0, .90, 0), (0, 0, 0, 0), (.4, .5, 0, 1)),
    'Linen': ('Twill', (.55, .52, .45, 0), (.92, 0, .9, 0), (0, 0, 0, 0), (.11, .7, 0, 1.15), ('linen', .3, .9, 0)),
    'Leather': ('Hide', (.16, .07, .045, 0), (.50, 0, .85, 0), (.9, .7, .5, .55), (.16, .7, 0, .9), ('skin', .7, .9, .35)),
    'Oak': ('Enamel', (.20, .10, .045, 0), (.40, 0, .80, 0), (.9, .75, .6, .7), (.5, .3, 1, .9), ('oak', 1, .9, .35)),
    'Pine': ('Enamel', (.285, .235, .170, 0), (.85, 0, .90, 0), (0, 0, 0, 0), (.5, .3, 1, 1), ('pine', -1.2, .9, .15)),
    'Stone': ('worn_plaster_wall', (.50, .48, .44, 0), (.75, 0, .90, 0), (0, 0, 0, 0), (1.6, .9, .25, 1), ('concrete_wall_008', 2.2, .7, .2)),
    'Paper': ('grey_plaster_03', (.60, .54, .40, 0), (.90, 0, .90, 0), (0, 0, 0, 0), (.4, .4, 0, .9)),
    'Snow': ('grey_plaster_03', (.80, .83, .87, 0), (.62, 0, .90, 0), (0, 0, 0, 0), (1.4, .8, 0, .10), ('snow', 1.12, .8, 0)),
    'Ice': ('grey_plaster_03', (.44, .52, .58, 0), (.10, 0, .90, 0), (0, 0, 0, 0), (.6, .5, 0, .10)),
    'Plate': ('metal_plate', (.20, .19, .18, 0), (.46, 1, .85, 0), (1, 1, 1, .9), (1.0, 1.0, 0, 1))}


def kit():
    fine = lambda n: detail(n) if n[0].isupper() else surf(n, 'S')
    # Stone alone can have holes: snow frays where it lies thin. Everything else stays opaque, which is cheaper.
    whole = {cut: kit_(cut, fine) for cut in (False, True)}
    known = means()
    for n, (d, tone, coat, under, look, *real) in STUFF.items():
        s = real[0] if real else None
        variant('K_' + n, whole[n == 'Stone'], {'D_S': fine(d), **({'Q_C': surf(s[0], 'C'), 'Q_S': surf(s[0], 'S')} if s else {})},
                {'Tone': tone, 'Coat': coat, 'Under': under, 'Look': look, 'Real': (*s[1:], 1.) if s else (1., 0., 0., 0.),
                 'Mean': (LUM(known[s[0]]) if s else .5, known[s[0]][3] if s else .5, known['scratch'][3], known['smear'][3])})
    panes()


def kit_(cut, fine):
    g = Graph('W_KitCut', blend_mode=BLEND.BLEND_MASKED, opacity_mask_clip_value=.45, dithered_lod_transition=False) if cut else Graph('W_Kit')
    c = g.code('kit.hlsl', {
        'D_S': g.image('D_S', detail('Enamel'), True), 'U_C': g.image('U_C', surf('chips', 'C'), False), 'U_S': g.image('U_S', surf('chips', 'S'), True), 'Q_C': g.image('Q_C', surf('steel', 'C'), False), 'Q_S': g.image('Q_S', surf('steel', 'S'), True),
        'Cuts': g.image('Cuts', surf('scratch', 'S'), True), 'Smears': g.image('Smears', surf('smear', 'S'), True), 'Cloud': g.image('Cloud', cloud(), True),
        'UV': (g.node('TextureCoordinate'), ''), 'V': four(g), 'N': g.facing(), 'Id': (g.node('PerInstanceRandom'), ''), 'Tone': g.vector('Tone', (1, 1, 1, 1.), True), 'Coat': g.vector('Coat', (.42, 0, .85, 1.), True),
        'Under': g.vector('Under', (1, 1, 1, 1.), True), 'Look': g.vector('Look', (1.2, .5, 0, 1.), True), 'Real': g.vector('Real', (1., 0., 0., 0.), True), 'Mean': g.vector('Mean', (.5, .5, .5, .5), True)}, 3, [('Normal', 3), ('Rough_', 1), ('Metal', 1), ('Occ', 1), ('Hold', 1)])
    for pin, prop in (('return', 'COLOR'), ('Normal', 'NORMAL'), ('Rough_', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')) + ((('Hold', 'MASK'),) if cut else ()):
        g.out(c, pin, prop)
    shine(g, (c, 'return'), g.world((c, 'Normal')), (c, 'Rough_'), (c, 'Metal'), (c, 'Occ'), dark=.3)
    return g.finish('INSTANCED_STATIC_MESHES')


def panes():
    # window glass
    g = Graph('W_Pane', blend_mode=BLEND.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    c = g.code('pane.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (g.node('TextureCoordinate'), ''), 'V': (g.node('VertexColor'), ''), 'N': g.facing(), 'Eye': (g.node('CameraVectorWS'), ''), 'Id': (g.node('PerInstanceRandom'), ''),
                             'Dirt': g.scalar('Dirt', 1.)}, 1, [('Film', 1), ('Rough_', 1)])
    dark = g.vector('Glass', (.004, .005, .005))
    milk = g.lit_by('pane_give.hlsl', {'N': g.facing(), 'V': (g.node('CameraVectorWS'), ''), 'Film': (c, 'Film')})
    g.out(*dark, 'COLOR')
    g.out(c, 'Rough_', 'ROUGH')
    g.out(c, 'return', 'FADE')
    shine(g, dark, g.facing(), (c, 'Rough_'), glow=milk)
    p = g.finish('INSTANCED_STATIC_MESHES')
    variant('K_Glass', p, {}, {}, {'Dirt': 1.})
    variant('K_GlassIn', p, {}, {}, {'Dirt': .75})
    # voice jars
    g = Graph('W_Jar')
    c = g.code('jar.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (g.node('TextureCoordinate'), ''), 'V': (g.node('VertexColor'), ''), 'N': g.facing(), 'Where': g.place(), 'Eye': (g.node('CameraVectorWS'), ''), 'Time': (g.node('Time'), ''),
                            'Core': g.vector('Core', (1., .42, .07, 1.)), 'Rim': g.vector('Rim', (.9, .20, .03, 1.)), 'Power': g.scalar('Power', 3.2), 'Dead': g.scalar('Dead', .07)}, 3, [('Glow', 3), ('Rough_', 1)])
    g.out(c, 'return', 'COLOR')
    g.out(c, 'Rough_', 'ROUGH')
    shine(g, (c, 'return'), g.facing(), (c, 'Rough_'), glow=(c, 'Glow'))
    p = g.finish('INSTANCED_STATIC_MESHES')
    variant('K_Jar', p, {}, {}, {'Power': 3.2})
    # lamps: as bright as the calculated light says they are
    g = Graph('W_Bulb', shading_model=SHADE.MSM_UNLIT)
    c = g.code('bulb.hlsl', {'Tone': g.vector('Tone', (.82, 1., .76, 1.)), 'Power': g.scalar('Power', 13.4), 'V': four(g)}, 3)
    g.out(c, '', 'GLOW')
    p = g.finish('INSTANCED_STATIC_MESHES')
    for n, tone, power in (('Bulb', (.82, 1., .76), 13.4), ('BulbWarm', (1., .66, .34), 13.4), ('BulbCold', (.78, .95, 1.), 11.), ('BulbRed', (1., .06, .03), 7.), ('BulbOff', (.6, .62, .6), .05)):
        variant('K_' + n, p, {}, {'Tone': tone}, {'Power': power})
    # grating
    g = Graph('W_Mesh', blend_mode=BLEND.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=.45, dithered_lod_transition=False)
    c = g.code('mesh.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (g.node('TextureCoordinate'), ''), 'Where': g.place()}, 3, [('Mask', 1), ('Rough_', 1), ('Metal', 1)])
    for pin, prop in (('return', 'COLOR'), ('Mask', 'MASK'), ('Rough_', 'ROUGH'), ('Metal', 'METAL')):
        g.out(c, pin, prop)
    shine(g, (c, 'return'), g.facing(), (c, 'Rough_'), (c, 'Metal'))
    variant('K_Mesh', g.finish('INSTANCED_STATIC_MESHES'), {}, {})


def scan_materials():
    def master(name, see):
        g = Graph(name, **({'blend_mode': BLEND.BLEND_TRANSLUCENT, 'translucency_lighting_mode': u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL} if see else {}))
        uv = g.node('TextureCoordinate')
        any_c, any_n, any_a = (load(f'{ROOT}/Scan/T_old_bed_frame_{k}') for k in ('diff', 'nor_gl', 'arm'))
        n = g.node('TextureSampleParameter2D', parameter_name='Normal', texture=any_n, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        g.link(uv, '', n, 'UVs')
        arm = g.node('TextureObjectParameter', parameter_name='Arm', texture=any_a, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        up = g.node('VertexInterpolator')
        g.link(g.node('LocalPosition', local_origin=u.LocalPositionOrigin.INSTANCE), '', up, '')
        c = g.code('scan.hlsl', {'Base': g.image('Base', any_c, False), 'Arm': (arm, ''), 'Light': g.image('Light', any_c, False), 'Cloud': g.image('Cloud', cloud(), True), 'UV': (uv, ''), 'N': g.facing(), 'Where': g.place(), 'Up': (up, ''), 'Id': (g.node('PerInstanceRandom'), ''),
                                 'Tone': g.vector('Tone', (1, 1, 1, 1)), 'GlowTone': g.vector('GlowTone', (.8, 1., .72, 1.)), 'Lit': g.scalar('Lit', 0.), 'Dust': g.scalar('Dust', 1.)}, 3, [('Glow', 3), ('Rough_', 1), ('Metal', 1), ('Occ', 1)])
        for pin, prop in (('return', 'COLOR'), ('Rough_', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
            g.out(c, pin, prop)
        if see:
            g.out(*g.scalar('Fade', .22), 'FADE')
        else:
            g.out(n, 'RGB', 'NORMAL')
        shine(g, (c, 'return'), g.facing() if see else g.world((n, 'RGB')), (c, 'Rough_'), (c, 'Metal'), (c, 'Occ'), glow=(c, 'Glow'), dark=.5)
        return g.finish('INSTANCED_STATIC_MESHES')
    solid, clear = master('W_Scan', False), master('W_ScanGlass', True)
    stem = lambda p: load(f"{ROOT}/Scan/T_{Path(p).stem.replace('_2k', '')}") if p else None
    seen = set()
    for piece, p in scans().items():
        for m in p['materials']:
            name = 'V_' + m['name']
            if name in seen:
                continue
            seen.add(name)
            t = {k: v for k, v in (('Base', stem(m['color'])), ('Normal', stem(m['normal'])), ('Arm', stem(m['arm'])), ('Light', stem(m['glow']) or stem(m['color']))) if v and not (m['see'] and k == 'Normal')}
            glows = bool(m['glow'])
            variant(name, clear if m['see'] else solid, t, {'Tone': m['factor'][:3]}, {'Lit': 0.})
            if glows:
                warm = 'fluorescent' not in m['name']
                variant(name + '_On', solid, t, {'Tone': m['factor'][:3], 'GlowTone': (1., .70, .38) if warm else (.82, 1., .76)}, {'Lit': 13.4})


# ------------------------------------------------------------------------------------------------------------------ meshes
def levels(low, high):
    """Screen sizes at which the simpler levels take over, for a field of view of 66 degrees."""
    d = math.sqrt(sum((high[k] - low[k]) ** 2 for k in range(3))) / 100
    return [2.] + [min(1.9, 1.37 * d / far) for far in (7 + 1.2 * d, 17 + 2.2 * d)]


SNOWY = ('d_snow_a', 'd_snow_b', 'd_snow_c', 'c_lantern', 'c_glassroof_a', 'c_glassroof_b', 's_ridge')


def mesh():
    K = u.WorldKit
    want = lambda n: not ONLY or n in ONLY

    def build(kind, jobs):
        """jobs: (name, asset, files, settings that decide about it, call)"""
        n = 0
        for name, path, files, what, call in jobs:
            m = mark(files, what)
            if not want(name) or not newer(path, m):
                continue
            x = call(path, [str(f) for f in files])
            if not x:
                raise RuntimeError(f'No mesh {name}')
            A.save_loaded_asset(x, False)
            made(path, m)
            n += 1
            if n % 40 == 0:
                keep()
                u.SystemLibrary.collect_garbage()
                print(f'WORLD {kind}', n)
        keep()
        print(f'WORLD {kind}', n)

    skins = [load(f'{ROOT}/L_{l.split()[1]}') for l in (SAVED / 'World/surfaces.txt').read_text('utf-8').splitlines()]
    level = json.loads((SAVED / 'World/cecilia.json').read_text('utf-8'))
    build('rooms', [(r['name'], f"{ROOT}/Room/SM_{r['name']}", [SAVED / 'World/shell' / f"{r['name']}.room"], 'room 2', lambda p, f: K.mesh(p, f, skins, [], [2.], 0, 0)) for r in level['rooms']])
    slots, jobs = [load(f'{ROOT}/K_{s}') for s in SLOTS], []
    for f in sorted((SAVED / 'Kit').glob('*_0.kit')):
        n = f.name[:-6]
        if n[:2] not in ('c_', 'd_', 'h_', 'o_', 's_'):
            continue
        size = json.loads((SAVED / 'Kit' / f'{n}.json').read_text('utf-8'))['size']
        s = list(slots)
        if n in SNOWY:
            s[15] = load(f'{ROOT}/K_Snow')
        if n.startswith('d_ice'):
            s = [load(f'{ROOT}/K_Ice')] * len(s)
        files = [q for q in (SAVED / 'Kit' / f'{n}_{k}.kit' for k in range(3)) if q.exists()]
        jobs.append((n, f'{ROOT}/Kit/SM_{n}', files, ('kit 2', size), lambda p, f, s=s, size=size: K.mesh(p, f, s, [], levels((0, 0, 0), size), 0, min(1, len(f) - 1))))
    build('kit', jobs)
    jobs = []
    for n, p in scans().items():
        t = p['triangles']
        jobs.append((n, f'{ROOT}/Scan/SM_{n}', [SAVED / 'World/scan' / f'{n}.kit'], ('scan 2', p['low'], p['high']), lambda q, f, p=p, t=t: K.mesh(
            q, f, [load(f"{ROOT}/V_{x['name']}") for x in p['materials']], [min(.5, 4200 / t), min(.2, 900 / t)], levels(p['low'], p['high']), 0, 2, min(1., 16000 / t))))
    build('scans', jobs)


# --------------------------------------------------------------------------------------------------------------------- map
SOFT = ('d_', 'c_lantern', 'c_glassroof', 'c_tiers', 'h_curtain', 'h_drip', 'h_mobile', 'h_oplamp', 'h_tube', 's_truss', 's_purlin', 's_ridge', 's_lamp', 's_crane', 's_main', 's_brace', 's_ropeline', 's_ropecar', 's_hoistcage', 's_liftcage', 's_patercab', 's_hatchleaf')
SMALL = ('binder', 'binder_open', 'clipboard', 'books', 'radio', 'desklamp', 'microscope', 'medbox', 'tape', 'bleach', 'stool_b', 'gasmask', 'alarm', 'clock_a', 'clock_b', 'camera', 'extinguisher', 'fan', 'tube_a', 'tube_b', 'tube_c', 'lamp_cage', 'fusebox', 'switchbox_a', 'switchbox_b')


def level_():
    d = json.loads((SAVED / 'World/cecilia.json').read_text('utf-8'))
    light = json.loads((SAVED / 'World/light/out/rooms.json').read_text('utf-8'))['rooms']
    if [r['name'] for r in light] != [r['name'] for r in d['rooms']]:
        raise RuntimeError('the light belongs to another building')
    E = u.EditorLoadingAndSavingUtils
    world = E.new_blank_map(False)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)

    def spawn(cls, at=(0, 0, 0), rot=None, label=None, folder=None, scale=None):
        a = actors.spawn_actor_from_class(cls, u.Vector(*at), rot or u.Rotator())
        if label:
            a.set_actor_label(label)
        if folder:
            a.set_folder_path(folder)
        if scale:
            a.set_actor_scale3d(u.Vector(*scale))
        return a

    def lit(c, room):
        """Tells a thing where its light lies in the pictures (Shaders/light_room.hlsl)."""
        for k in range(0, 24, 4):
            c.set_default_custom_primitive_data_vector4(k, u.Vector4(*light[room]['own'][k:k + 4]))

    def near(p):
        """What stands outside every room takes the light of the nearest one."""
        gap = lambda r: sum(max(r['lo'][k] - p[k], 0, p[k] - r['hi'][k]) ** 2 for k in range(3))
        return min(range(len(d['rooms'])), key=lambda i: gap(d['rooms'][i]))
    # rooms
    for i, r in enumerate(d['rooms']):
        a = spawn(u.StaticMeshActor, label='Room ' + r['name'], folder='Rooms')
        c = a.static_mesh_component
        c.set_static_mesh(load(f"{ROOT}/Room/SM_{r['name']}"))
        put(c, mobility=u.ComponentMobility.STATIC, cast_shadow_as_two_sided=True)
        lit(c, i)
    # pieces, one component for each kind in each room
    group, missing = {}, {}
    for s in d['spots']:
        group.setdefault((s[1] if s[1] >= 0 else near(s[2:5]), s[0], s[12]), []).append(s)
    owners, count, comps, bulbs = {}, 0, 0, 0
    for (room, piece, on), many in sorted(group.items()):
        path = f'{ROOT}/Kit/SM_{piece}' if A.does_asset_exist(f'{ROOT}/Kit/SM_{piece}') else f'{ROOT}/Scan/SM_{piece}'
        m = load(path)
        if not m:
            missing[piece] = missing.get(piece, 0) + len(many)
            continue
        where = d['rooms'][room]['name']
        if where not in owners:
            owners[where] = spawn(u.Actor, label='Pieces ' + where, folder='Pieces')
        at = []
        for s in many:
            t = u.Transform()
            t.translation, t.rotation, t.scale3d = u.Vector(*s[2:5]), u.Quat(*s[5:9]), u.Vector(*s[9:12])
            at.append(t)
        box = m.get_bounds().box_extent
        size = 2 * max(box.x, box.y, box.z)
        far = 0 if size > 500 else max(2600, size * 42)
        # a tube that flickers stands alone, so that the game can turn it down by itself
        for part in ([[t] for t in at] if on == 2 else [at]):
            c = u.WorldKit.stand(owners[where], m, part, not piece.startswith(SOFT) and piece not in SMALL, not piece.startswith(('d_paper', 'd_leaves', 'd_glass', 'd_plaster', 'd_tiles', 'd_snow')) and size > 18, far)
            lit(c, room)
            if on:
                for i, slot in enumerate(m.static_materials):
                    mi = slot.material_interface
                    glows = mi and load(mi.get_path_name().split('.')[0] + '_On')
                    if glows:
                        c.set_material(i, glows)
                        bulbs += len(part)
                        if on == 2:
                            c.component_tags = ['Flicker']
            elif piece[:2] in ('s_', 'c_', 'h_', 'o_'):
                i = c.get_material_index('S14')
                if i >= 0:
                    c.set_material(i, load(f'{ROOT}/K_BulbOff'))
            comps += 1
        count += len(at)
    print('WORLD pieces', count, 'in', comps, 'components,', bulbs, 'of them shine; missing', json.dumps(missing))
    if count < .95 * len(d['spots']):
        raise RuntimeError('too many pieces are missing')
    # All steady light is already in the materials. Only the tubes that flicker are lamps of the engine: a tenth of a candela is one of the bake's units.
    n = 0
    for l in d['lights']:
        if not l[16]:
            continue
        a = spawn(u.RectLight, l[2:5], u.Quat(*l[5:9]).rotator(), f'{l[0]} {n}', 'Light')
        c = a.get_component_by_class(u.RectLightComponent)
        put(c, mobility=u.ComponentMobility.MOVABLE, intensity_units=u.LightUnits.CANDELAS, intensity=l[14] * .1, source_width=l[9], source_height=l[10], attenuation_radius=l[15], cast_shadows=False)
        c.set_light_color(u.LinearColor(*l[11:14], 1), True)
        c.component_tags = ['Flicker']
        n += 1
    print('WORLD lamps that flicker', n)
    # air: thin, and black until a torch or the game lights it (RoomLight.cpp)
    a = spawn(u.ExponentialHeightFog, (0, 0, 0), label='Air', folder='Light')
    c = a.get_component_by_class(u.ExponentialHeightFogComponent)
    put(c, fog_density=.012, fog_height_falloff=.02, start_distance=0., fog_max_opacity=.96, enable_volumetric_fog=True, volumetric_fog_extinction_scale=1.0, volumetric_fog_scattering_distribution=.45, volumetric_fog_distance=5200.)
    c.set_fog_inscattering_color(u.LinearColor(0., 0., 0., 1.))
    c.set_directional_inscattering_color(u.LinearColor(0., 0., 0., 1.))
    a = spawn(u.StaticMeshActor, (0, 0, 0), label='Sky', folder='Light', scale=(900, 900, 900))
    c = a.static_mesh_component
    c.set_static_mesh(load('/Engine/BasicShapes/Sphere'))
    c.set_material(0, load(f'{ROOT}/W_Sky'))
    put(c, cast_shadow=False)
    c.set_collision_profile_name('NoCollision')
    a = spawn(u.PostProcessVolume, label='Lens', folder='Light')
    put(a, unbound=True, priority=1.)
    s = a.settings
    for k, v in dict(auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=float(os.environ.get('BIAS', '0')), auto_exposure_apply_physical_camera_exposure=False, bloom_intensity=.45, vignette_intensity=.34, film_grain_intensity=.10,
                     ambient_occlusion_intensity=.55, ambient_occlusion_radius=70., scene_fringe_intensity=.15, screen_space_reflection_intensity=70., dynamic_global_illumination_method=getattr(getattr(u, 'DynamicGlobalIlluminationMethod', None), 'NONE', None)).items():
        maybe(s, **{'override_' + k: True, k: v})
    a.set_editor_property('settings', s)
    if not E.save_map(world, '/Game/Cecilia/Cecilia'):
        raise RuntimeError('the map was not saved')
    print('WORLD map saved')


def sky():
    g = Graph('W_Sky', shading_model=SHADE.MSM_UNLIT, two_sided=True)
    c = g.code('sky.hlsl', {'Where': g.place(), 'Sun': g.vector('Sun', (-.3623, -.777, .5147, 1.)), 'Power': g.scalar('Power', 1.),
                            'Pano': g.image('Pano', load(f'{ROOT}/Maps/T_Outside'), True), 'PanoSize': g.vector('PanoSize', (2048., 1024., 0., 0.), True)}, 3)
    g.out(c, 'return', 'GLOW')
    g.finish('INSTANCED_STATIC_MESHES')


def light():
    if not light_pictures():
        raise RuntimeError('Saved/World/light/out is missing: Art/World/light.py')


for stage in STAGES:
    t0 = time.time()
    try:
        for f in {'tex': (light, tex), 'mat': (light, wall, kit, scan_materials, sky), 'mesh': (mesh,), 'map': (level_,)}[stage]:
            f()
        print(f'WORLD {stage} finished in {time.time() - t0:.0f}s')
    except Exception:
        for line in traceback.format_exc().splitlines():
            print('WORLD trace', line)
        print('WORLD failed', stage)
        break
else:
    print('WORLD complete')                                             # setup.ps1 waits for this line, so only when every stage went through
