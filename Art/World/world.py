"""Brings Saint Cecilia into Unreal: textures, materials, meshes, and the level itself.

  STAGES=tex,mat,mesh,map  Art/Milestone1/make.sh world      (any subset; ONLY=name,name limits meshes; FRESH=1 imports again)

Reads what the offline workshops wrote (Saved/World, Saved/Kit, Supply/scans) and writes /Game/Cecilia.
"""
import json
import math
import os
import struct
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


def newer(src, path):
    """True when the source file changed after the asset was written."""
    if FRESH:
        return True
    f = BASE / 'Content' / (path.replace('/Game/', '') + '.uasset')
    return not f.exists() or src.stat().st_mtime > f.stat().st_mtime


# ---------------------------------------------------------------------------------------------------------------- textures
def bring(jobs):
    """jobs: (source file, asset name, folder, kind, largest size)"""
    todo = [j for j in jobs if newer(j[0], f'{ROOT}/{j[2]}/{j[1]}')]
    for k in range(0, len(todo), 12):
        part = todo[k:k + 12]
        T.import_asset_tasks([put(u.AssetImportTask(), filename=str(s), destination_path=f'{ROOT}/{f}', destination_name=n, automated=True, save=False, replace_existing=True) for s, n, f, _, _ in part])
        for s, n, f, kind, size in part:
            t = load(f'{ROOT}/{f}/{n}')
            if not t:
                print('WORLD missing texture', s)
                continue
            C = u.TextureCompressionSettings
            put(t, srgb=kind == 'colour', never_stream=False, lod_group=GROUP.TEXTUREGROUP_WORLD_NORMAL_MAP if kind == 'normal' else GROUP.TEXTUREGROUP_WORLD, max_texture_size=size,
                compression_settings={'colour': C.TC_DEFAULT, 'pack': C.TC_BC7, 'normal': C.TC_NORMALMAP, 'mask': C.TC_MASKS}[kind])
            if kind == 'colour':
                put(t, compression_no_alpha=True)
            if kind == 'normal':
                put(t, flip_green_channel=True)
            A.save_loaded_asset(t, False)
        u.SystemLibrary.collect_garbage()
        print('WORLD textures', min(k + 12, len(todo)), 'of', len(todo))


def scans():
    return json.loads((SAVED / 'World/scan/pieces.json').read_text('utf-8'))


def tex():
    jobs = []
    for f in sorted((SAVED / 'World/surface').glob('*.png')):
        jobs.append((f, 'T_' + f.stem, 'Maps', 'colour' if f.stem.endswith('_C') else 'pack', 0))
    seen = {}
    for n, p in scans().items():
        big = max(p['high'][k] - p['low'][k] for k in range(3))
        size = 2048 if big > 150 else 1024 if big > 45 else 512
        for m in p['materials']:
            for key, kind in (('color', 'colour'), ('normal', 'normal'), ('arm', 'mask'), ('glow', 'colour')):
                if m[key]:
                    q = SUPPLY / m[key]
                    old = seen.get(q)
                    seen[q] = (q, 'T_' + q.stem.replace('_2k', ''), 'Scan', kind, max(size if key != 'glow' else 512, old[4] if old else 0))
    bring(jobs + list(seen.values()))


# --------------------------------------------------------------------------------------------------------------- materials
def cloud():
    return load('/Game/World/Maps/T_Cloud')


def surf(name, half):
    return load(f'{ROOT}/Maps/T_{name}_{half}')


def wall():
    g = Graph('W_Wall')
    uv = g.node('TextureCoordinate', coordinate_index=0)
    vc = g.node('VertexColor')
    four = g.node('AppendVector')
    g.link(vc, '', four, 'A')
    g.link(vc, 'A', four, 'B')
    c = g.code('wall.hlsl', {
        'A_C': g.image('A_C', surf('long_white_tiles', 'C'), False), 'A_S': g.image('A_S', surf('long_white_tiles', 'S'), True),
        'B_C': g.image('B_C', surf('worn_plaster_wall', 'C'), False), 'B_S': g.image('B_S', surf('worn_plaster_wall', 'S'), True), 'Cloud': g.image('Cloud', cloud(), True),
        'UV': (uv, ''), 'V': (four, ''), 'N': g.facing(), 'ToneA': g.vector('ToneA', (.5, .5, .5, 1.), True), 'ToneB': g.vector('ToneB', (.3, .3, .3, 1.), True),
        'Mean': g.vector('Mean', (.5, .2, 1.5, 1.8), True), 'Turn': g.scalar('Turn', 0.), 'Rough': g.scalar('Rough', 1.)}, 3, [('Normal', 3), ('Rough_', 1), ('Spec', 1), ('Occ', 1)])
    for pin, prop in (('return', 'COLOR'), ('Normal', 'NORMAL'), ('Rough_', 'ROUGH'), ('Spec', 'SPEC'), ('Occ', 'OCC')):
        g.out(c, pin, prop)
    parent = g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
    means = {l.split()[0]: list(map(float, l.split()[1:])) for l in (SAVED / 'World/surface/means.txt').read_text('utf-8').splitlines()}
    want = {'TileGreen': .19, 'TileWhite': .20, 'TileTeal': .22, 'Check': .30, 'Terrazzo': .26, 'FloorWhite': .32, 'Lino': .36, 'Quarry': .42, 'Marble': .34, 'PaintCream': .55, 'PaintGreen': .52, 'PaintBlue': .52, 'BrickWhite': .62, 'Ceiling': .72, 'Concrete': .62, 'Screed': .58}
    lum = lambda c: .3 * c[0] + .6 * c[1] + .1 * c[2]
    for line in (SAVED / 'World/surfaces.txt').read_text('utf-8').splitlines():
        q = line.split()
        name, a, b = q[1], q[2], q[9]
        sa, ta, ka, turn, sb, tb, kb = float(q[3]), list(map(float, q[4:7])), float(q[7]), int(q[8]), float(q[10]), list(map(float, q[11:14])), float(q[14])
        variant('L_' + name, parent, {'A_C': surf(a, 'C'), 'A_S': surf(a, 'S'), 'B_C': surf(b, 'C'), 'B_S': surf(b, 'S')},
                {'ToneA': ta + [ka], 'ToneB': tb + [kb], 'Mean': [lum(means[a]), lum(means[b]), sa, sb]}, {'Turn': turn, 'Rough': want.get(name, .8) / max(means[a][3], .05)})


def kit():
    g = Graph('W_Kit')
    uv, vc, four = g.node('TextureCoordinate'), g.node('VertexColor'), g.node('AppendVector')
    g.link(vc, '', four, 'A')
    g.link(vc, 'A', four, 'B')
    c = g.code('kit.hlsl', {
        'D_S': g.image('D_S', surf('green_metal_rust', 'S'), True), 'U_C': g.image('U_C', surf('rusty_metal_04', 'C'), False), 'U_S': g.image('U_S', surf('rusty_metal_04', 'S'), True), 'Cloud': g.image('Cloud', cloud(), True),
        'UV': (uv, ''), 'V': (four, ''), 'N': g.facing(), 'Where': g.place(), 'Tone': g.vector('Tone', (1, 1, 1, 1.), True), 'Coat': g.vector('Coat', (.42, 0, .85, 1.), True),
        'Under': g.vector('Under', (1, 1, 1, 1.), True), 'Look': g.vector('Look', (1.2, .5, 0, 1.), True)}, 3, [('Normal', 3), ('Rough_', 1), ('Metal', 1), ('Occ', 1)])
    for pin, prop in (('return', 'COLOR'), ('Normal', 'NORMAL'), ('Rough_', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        g.out(c, pin, prop)
    p = g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
    table = {
        'Paint': ('green_metal_rust', (1, 1, 1, 1), (.42, 0, .85, 1), (1, 1, 1, 1), (1.2, .55, 0, 1)),
        'Steel': ('green_metal_rust', (.46, .45, .43, 0), (.38, 1, .85, 0), (1, 1, 1, .75), (.9, .5, 0, .9)),
        'Chrome': ('green_metal_rust', (.62, .61, .58, 0), (.16, 1, .80, 0), (1, 1, 1, .5), (.5, .2, 0, .7)),
        'Iron': ('rusty_metal_04', (.13, .125, .12, 0), (.62, .6, .90, 0), (1, 1, 1, .8), (.35, .9, 0, 1)),
        'Brass': ('green_metal_rust', (.55, .40, .17, 0), (.34, 1, .72, 0), (.42, .62, .48, .55), (.7, .35, 0, .8)),
        'Copper': ('green_metal_rust', (.60, .30, .17, 0), (.36, 1, .78, 0), (.34, .86, .68, .7), (.7, .35, 0, .8)),
        'Enamel': ('green_metal_rust', (1, 1, 1, 1), (.13, 0, .80, .3), (.5, .45, .45, .8), (2.2, .12, 0, .9)),
        'Rubber': ('linoleum_brown', (.035, .034, .033, 0), (.70, 0, .90, 0), (0, 0, 0, 0), (.4, .5, 0, 1)),
        'Linen': ('grey_plaster_03', (.55, .52, .45, 0), (.92, 0, .9, 0), (0, 0, 0, 0), (.7, .9, 0, 1.15)),
        'Leather': ('worn_cracked_plaster', (.16, .07, .045, 0), (.50, 0, .85, 0), (.9, .7, .5, .55), (.7, .7, 0, .9)),
        'Oak': ('green_metal_rust', (.20, .10, .045, 0), (.40, 0, .80, 0), (.9, .75, .6, .7), (.5, .3, 1, .9)),
        'Pine': ('green_metal_rust', (.42, .30, .18, 0), (.85, 0, .90, 0), (0, 0, 0, 0), (.5, .3, 1, 1)),
        'Stone': ('worn_plaster_wall', (.50, .48, .44, 0), (.75, 0, .90, 0), (0, 0, 0, 0), (1.6, .9, 0, 1)),
        'Paper': ('grey_plaster_03', (.60, .54, .40, 0), (.90, 0, .90, 0), (0, 0, 0, 0), (.4, .4, 0, .9)),
        'Snow': ('grey_plaster_03', (.74, .78, .84, 0), (.82, 0, .90, 0), (0, 0, 0, 0), (1.4, .8, 0, .10)),
        'Ice': ('grey_plaster_03', (.44, .52, .58, 0), (.10, 0, .90, 0), (0, 0, 0, 0), (.6, .5, 0, .10)),
        'Plate': ('metal_plate', (.20, .19, .18, 0), (.46, 1, .85, 0), (1, 1, 1, .9), (1.0, 1.0, 0, 1))}
    for n, (d, tone, coat, under, look) in table.items():
        variant('K_' + n, p, {'D_S': surf(d, 'S')}, {'Tone': tone, 'Coat': coat, 'Under': under, 'Look': look})
    # window glass
    g = Graph('W_Pane', blend_mode=BLEND.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    uv, vc = g.node('TextureCoordinate'), g.node('VertexColor')
    c = g.code('pane.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (uv, ''), 'V': (vc, ''), 'Where': g.place(), 'Back': g.vector('Back', (.70, .84, 1., .35), True), 'Dirt': g.scalar('Dirt', 1.)}, 3, [('Glow', 3), ('Rough_', 1), ('Fade', 1)])
    for pin, prop in (('return', 'COLOR'), ('Glow', 'GLOW'), ('Rough_', 'ROUGH'), ('Fade', 'FADE')):
        g.out(c, pin, prop)
    p = g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
    variant('K_Glass', p, {}, {'Back': (.70, .84, 1., .35)}, {'Dirt': 1.})
    variant('K_GlassIn', p, {}, {'Back': (.70, .84, 1., .015)}, {'Dirt': .75})
    # voice jars
    g = Graph('W_Jar')
    uv, vc = g.node('TextureCoordinate'), g.node('VertexColor')
    c = g.code('jar.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (uv, ''), 'V': (vc, ''), 'N': g.facing(), 'Where': g.place(), 'Eye': (g.node('CameraVectorWS'), ''), 'Time': (g.node('Time'), ''),
                            'Core': g.vector('Core', (1., .42, .07, 1.)), 'Rim': g.vector('Rim', (.9, .20, .03, 1.)), 'Power': g.scalar('Power', 14.), 'Dead': g.scalar('Dead', .07)}, 3, [('Glow', 3), ('Rough_', 1)])
    for pin, prop in (('return', 'COLOR'), ('Glow', 'GLOW'), ('Rough_', 'ROUGH')):
        g.out(c, pin, prop)
    p = g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
    variant('K_Jar', p, {}, {}, {'Power': 14.})
    # lamps
    g = Graph('W_Bulb', shading_model=SHADE.MSM_UNLIT)
    a, b, m = g.vector('Tone', (.80, 1., .72, 1.)), g.scalar('Power', 60.), g.node('Multiply')
    g.link(*a, m, 'A')
    g.link(*b, m, 'B')
    g.out(m, '', 'GLOW')
    p = g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
    for n, tone, power in (('Bulb', (.80, 1., .72), 60.), ('BulbWarm', (1., .66, .34), 60.), ('BulbCold', (.78, .95, 1.), 40.), ('BulbRed', (1., .06, .03), 30.), ('BulbOff', (.6, .62, .6), .05)):
        variant('K_' + n, p, {}, {'Tone': tone}, {'Power': power})
    # grating
    g = Graph('W_Mesh', blend_mode=BLEND.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=.45, dithered_lod_transition=False)
    uv = g.node('TextureCoordinate')
    c = g.code('mesh.hlsl', {'Cloud': g.image('Cloud', cloud(), True), 'UV': (uv, ''), 'Where': g.place()}, 3, [('Mask', 1), ('Rough_', 1), ('Metal', 1)])
    for pin, prop in (('return', 'COLOR'), ('Mask', 'MASK'), ('Rough_', 'ROUGH'), ('Metal', 'METAL')):
        g.out(c, pin, prop)
    variant('K_Mesh', g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES'), {}, {})


def scan_materials():
    def master(name, see):
        g = Graph(name, **({'blend_mode': BLEND.BLEND_TRANSLUCENT, 'translucency_lighting_mode': u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL} if see else {}))
        uv = g.node('TextureCoordinate')
        any_c, any_n, any_a = (load(f'{ROOT}/Scan/T_old_bed_frame_{k}') for k in ('diff', 'nor_gl', 'arm'))
        n = g.node('TextureSampleParameter2D', parameter_name='Normal', texture=any_n, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        g.link(uv, '', n, 'UVs')
        arm = g.node('TextureObjectParameter', parameter_name='Arm', texture=any_a, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        c = g.code('scan.hlsl', {'Base': g.image('Base', any_c, False), 'Arm': (arm, ''), 'Light': g.image('Light', any_c, False), 'Cloud': g.image('Cloud', cloud(), True), 'UV': (uv, ''), 'N': g.facing(), 'Where': g.place(),
                                 'Tone': g.vector('Tone', (1, 1, 1, 1)), 'GlowTone': g.vector('GlowTone', (.8, 1., .72, 1.)), 'Lit': g.scalar('Lit', 0.), 'Dust': g.scalar('Dust', 1.)}, 3, [('Glow', 3), ('Rough_', 1), ('Metal', 1), ('Occ', 1)])
        for pin, prop in (('return', 'COLOR'), ('Glow', 'GLOW'), ('Rough_', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
            g.out(c, pin, prop)
        if see:
            g.out(*g.scalar('Fade', .22), 'FADE')
        else:
            g.out(n, 'RGB', 'NORMAL')
        return g.finish('STATIC_LIGHTING', 'INSTANCED_STATIC_MESHES')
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
                variant(name + '_On', solid, t, {'Tone': m['factor'][:3], 'GlowTone': (1., .70, .38) if warm else (.80, 1., .72)}, {'Lit': 55.})


# ------------------------------------------------------------------------------------------------------------------ meshes
def levels(low, high):
    """Screen sizes at which the simpler levels take over, for a field of view of 66 degrees."""
    d = math.sqrt(sum((high[k] - low[k]) ** 2 for k in range(3))) / 100
    return [2.] + [min(1.9, 1.37 * d / far) for far in (7 + 1.2 * d, 17 + 2.2 * d)]


SNOWY = ('d_snow_a', 'd_snow_b', 'd_snow_c', 'c_lantern', 'c_glassroof_a', 'c_glassroof_b', 's_ridge')


def mesh():
    K = u.WorldKit
    want = lambda n: not ONLY or n in ONLY
    skins = [load(f'{ROOT}/L_{l.split()[1]}') for l in (SAVED / 'World/surfaces.txt').read_text('utf-8').splitlines()]
    level = json.loads((SAVED / 'World/cecilia.json').read_text('utf-8'))
    done = 0
    points = 0
    for r in level['rooms']:
        f = SAVED / 'World/shell' / f"{r['name']}.room"
        path = f"{ROOT}/Room/SM_{r['name']}"
        if want('rooms') and newer(f, path):
            # The room file itself knows how large its light map is: int32 magic, vertices, triangles, side.
            side = max(32, min(2048, int(struct.unpack('<4i', f.open('rb').read(16))[3] * float(os.environ.get('TEXEL', '1'))) // 4 * 4))
            m = K.mesh(path, [str(f)], skins, [], [2.], side, 0)
            points += side * side
            A.save_loaded_asset(m, False)
            done += 1
    print('WORLD rooms', done, 'with', round(points / 1e6, 1), 'million light map points')
    slots = [load(f'{ROOT}/K_{s}') for s in SLOTS]
    done = 0
    for f in sorted((SAVED / 'Kit').glob('*_0.kit')):
        n = f.name[:-6]
        path = f'{ROOT}/Kit/SM_{n}'
        if n[:2] not in ('c_', 'd_', 'h_', 's_') or not want(n) or not newer(f, path):
            continue
        info = json.loads((SAVED / 'Kit' / f'{n}.json').read_text('utf-8'))
        s = list(slots)
        if n in SNOWY:
            s[15] = load(f'{ROOT}/K_Snow')
        if n.startswith('d_ice'):
            s = [load(f'{ROOT}/K_Ice')] * len(s)
        files = [str(q) for q in (SAVED / 'Kit' / f'{n}_{k}.kit' for k in range(3)) if q.exists()]
        size = info['size']
        m = K.mesh(path, files, s, [], levels((0, 0, 0), size), 0, min(1, len(files) - 1))
        if not m:
            print('WORLD failed mesh', n)
            continue
        A.save_loaded_asset(m, False)
        done += 1
    print('WORLD kit', done)
    done = 0
    for n, p in scans().items():
        f = SAVED / 'World/scan' / f'{n}.kit'
        path = f'{ROOT}/Scan/SM_{n}'
        if not want(n) or not newer(f, path):
            continue
        t = p['triangles']
        first = min(1., 16000 / t)
        m = K.mesh(path, [str(f)], [load(f"{ROOT}/V_{x['name']}") for x in p['materials']], [min(.5, 4200 / t), min(.2, 900 / t)], levels(p['low'], p['high']), 0, 2, first)
        if not m:
            print('WORLD failed mesh', n)
            continue
        A.save_loaded_asset(m, False)
        done += 1
    print('WORLD scans', done)


# --------------------------------------------------------------------------------------------------------------------- map
SOFT = ('d_', 'c_lantern', 'c_glassroof', 'c_tiers', 'h_curtain', 'h_drip', 'h_mobile', 'h_oplamp', 'h_tube', 's_truss', 's_purlin', 's_ridge', 's_lamp', 's_crane', 's_main', 's_brace')
SMALL = ('binder', 'binder_open', 'clipboard', 'books', 'radio', 'desklamp', 'microscope', 'medbox', 'tape', 'bleach', 'stool_b', 'gasmask', 'alarm', 'clock_a', 'clock_b', 'camera', 'extinguisher', 'fan', 'tube_a', 'tube_b', 'tube_c', 'lamp_cage', 'fusebox', 'switchbox_a', 'switchbox_b')


def level_():
    d = json.loads((SAVED / 'World/cecilia.json').read_text('utf-8'))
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
    def turn(q):
        return u.Quat(*q).rotator()
    # rooms
    for r in d['rooms']:
        m = load(f"{ROOT}/Room/SM_{r['name']}")
        a = spawn(u.StaticMeshActor, label='Room ' + r['name'], folder='Rooms')
        c = a.static_mesh_component
        c.set_static_mesh(m)
        put(c, mobility=u.ComponentMobility.STATIC, cast_shadow_as_two_sided=True, lightmap_type=u.LightmapType.FORCE_SURFACE)
    # pieces, one component for each kind in each room
    group, missing = {}, {}
    for s in d['spots']:
        group.setdefault((s[1], s[0], s[12]), []).append(s)
    owners, count, comps = {}, 0, 0
    skins = {}
    for (room, piece, on), many in sorted(group.items()):
        path = f'{ROOT}/Kit/SM_{piece}' if A.does_asset_exist(f'{ROOT}/Kit/SM_{piece}') else f'{ROOT}/Scan/SM_{piece}'
        m = load(path)
        if not m:
            missing[piece] = missing.get(piece, 0) + len(many)
            continue
        where = d['rooms'][room]['name'] if room >= 0 else 'Outside'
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
        c = u.WorldKit.stand(owners[where], m, at, not piece.startswith(SOFT) and piece not in SMALL, not piece.startswith(('d_paper', 'd_leaves', 'd_glass', 'd_plaster', 'd_tiles', 'd_snow')) and size > 18, far)
        if on:
            for i, slot in enumerate(m.static_materials):
                mi = slot.material_interface
                lit = mi and load(mi.get_path_name().split('.')[0] + '_On')
                if lit:
                    c.set_material(i, lit)
                    if on == 2:
                        c.component_tags = ['Flicker']
        elif piece[:2] in ('s_', 'c_', 'h_'):
            i = c.get_material_index('S14')
            if i >= 0:
                c.set_material(i, load(f'{ROOT}/K_BulbOff'))
        count += len(at)
        comps += 1
    print('WORLD pieces', count, 'in', comps, 'components; missing', json.dumps(missing))
    # lamps and daylight
    kinds = {}
    for l in d['lights']:
        kind, room, at, q, w, h, col, cd, reach, moving = l[0], l[1], l[2:5], l[5:9], l[9], l[10], l[11:14], l[14], l[15], l[16]
        a = spawn(u.RectLight, at, turn(q), f'{kind} {kinds.setdefault(kind, 0)}', 'Light/' + kind)
        kinds[kind] += 1
        c = a.rect_light_component if hasattr(a, 'rect_light_component') else a.get_component_by_class(u.RectLightComponent)
        put(c, mobility=u.ComponentMobility.MOVABLE if moving else u.ComponentMobility.STATIC, intensity_units=u.LightUnits.CANDELAS, intensity=cd, source_width=w, source_height=h, barn_door_angle=88., barn_door_length=0.,
            attenuation_radius=reach, cast_shadows=not moving)
        c.set_light_color(u.LinearColor(*col, 1), True)
        if moving:
            c.component_tags = ['Flicker']
    print('WORLD lights', json.dumps(kinds))
    s = d['sun']
    down = u.Vector(-s[0], -s[1], -s[2])
    a = spawn(u.DirectionalLight, (0, 0, 4000), u.MathLibrary.conv_vector_to_rotator(down), 'Winter sun', 'Light')
    c = a.get_component_by_class(u.DirectionalLightComponent)
    put(c, mobility=u.ComponentMobility.STATIONARY, intensity=95., dynamic_shadow_distance_stationary_light=3200., dynamic_shadow_cascades=2, light_source_angle=1.2, volumetric_scattering_intensity=1.6, atmosphere_sun_light=False)
    c.set_light_color(u.LinearColor(1., .93, .80, 1), True)
    # captures: a box every dozen metres
    n = 0
    for r in d['rooms']:
        lo, hi = r['lo'], r['hi']
        span = [hi[k] - lo[k] for k in range(3)]
        nx, ny = (max(1, round(span[k] / max(1300, min(span[0], span[1]) * 1.3))) for k in (0, 1))
        for i in range(nx):
            for j in range(ny):
                sx, sy = span[0] / nx, span[1] / ny
                a = spawn(u.BoxReflectionCapture, (lo[0] + sx * (i + .5), lo[1] + sy * (j + .5), lo[2] + min(span[2] * .5, 230)), label=f"Mirror {r['name']} {i}{j}", folder='Mirrors', scale=((sx / 2 + 90), (sy / 2 + 90), (span[2] / 2 + 120)))
                a.get_component_by_class(u.BoxReflectionCaptureComponent).set_editor_property('box_transition_distance', 80.)
                n += 1
    print('WORLD captures', n)
    # air, sky, exposure
    a = spawn(u.ExponentialHeightFog, (0, 0, 0), label='Air', folder='Light')
    c = a.component if hasattr(a, 'component') else a.get_component_by_class(u.ExponentialHeightFogComponent)
    put(c, fog_density=.012, fog_height_falloff=.02, start_distance=0., fog_max_opacity=.96, enable_volumetric_fog=True, volumetric_fog_extinction_scale=1.0, volumetric_fog_scattering_distribution=.45, volumetric_fog_distance=5200.)
    sky = spawn(u.StaticMeshActor, (0, 0, 0), label='Sky', folder='Light', scale=(900, 900, 900))
    c = sky.static_mesh_component
    c.set_static_mesh(load('/Engine/BasicShapes/Sphere'))
    c.set_material(0, load(f'{ROOT}/W_Sky'))
    put(c, cast_shadow=False, lightmap_type=u.LightmapType.FORCE_VOLUMETRIC)
    c.set_collision_profile_name('NoCollision')
    a = spawn(u.PostProcessVolume, label='Lens', folder='Light')
    put(a, unbound=True, priority=1.)
    s = a.settings
    for k, v in dict(auto_exposure_method=u.AutoExposureMethod.AEM_HISTOGRAM, auto_exposure_bias=float(os.environ.get('BIAS', '0.6')), auto_exposure_min_brightness=.35, auto_exposure_max_brightness=6., auto_exposure_speed_up=2.2, auto_exposure_speed_down=1.1,
                     bloom_intensity=.55, vignette_intensity=.42, film_grain_intensity=.12, ambient_occlusion_intensity=.55, ambient_occlusion_radius=70., scene_fringe_intensity=.25).items():
        put(s, **{'override_' + k: True, k: v})
    a.set_editor_property('settings', s)
    # where light and people can be
    lo, hi = (-11000, -5200, -150), (11000, 6100, 2350)
    mid, half = [(lo[k] + hi[k]) / 2 for k in range(3)], [(hi[k] - lo[k]) / 200 for k in range(3)]
    for cls, label in ((u.LightmassImportanceVolume, 'Bake bounds'), (u.NavMeshBoundsVolume, 'Nav bounds')):
        a = spawn(cls, mid, label=label, folder='Bounds', scale=half)
        o, e = a.get_actor_bounds(False)
        print('WORLD bounds', label, [round(v) for v in (e.x, e.y, e.z)])
    ws = world.get_world_settings()
    lm = ws.get_editor_property('lightmass_settings')
    put(lm, num_indirect_lighting_bounces=6, num_sky_lighting_bounces=3, indirect_lighting_quality=1., indirect_lighting_smoothness=.85, environment_color=u.Color(200, 218, 245, 255), environment_intensity=5.5, volumetric_lightmap_detail_cell_size=170., volumetric_lightmap_maximum_brick_memory_mb=110., diffuse_boost=1.)
    ws.set_editor_property('lightmass_settings', lm)
    if not E.save_map(world, '/Game/Cecilia/Cecilia'):
        raise RuntimeError('the map was not saved')
    print('WORLD map saved')


def sky():
    g = Graph('W_Sky', shading_model=SHADE.MSM_UNLIT, two_sided=True)
    g_ = g.node('Custom', -350)
    put(g_, code='float3 d=normalize(Where);float4 a=Texture2DSample(Cloud,CloudSampler,d.xy/(abs(d.z)+.22)*.21+.3),b=Texture2DSample(Cloud,CloudSampler,d.xy/(abs(d.z)+.22)*.61);float h=sqrt(saturate(d.z));float3 c=lerp(float3(.80,.85,.92),float3(.56,.68,.90),h);c*=.80+.42*a.r+.18*(b.g-.5);float s=saturate(dot(d,normalize(Sun)));c+=float3(1,.86,.62)*(pow(s,6)*.22+pow(s,90)*1.2);return c*Power;',
        output_type=OUTS.CMOT_FLOAT3, description='sky', inputs=[put(u.CustomInput(), input_name=k) for k in ('Cloud', 'Where', 'Sun', 'Power')])
    for k, (src, pin) in {'Cloud': g.image('Cloud', cloud(), True), 'Where': g.place(), 'Sun': g.vector('Sun', (-.366, -.785, .52, 1.)), 'Power': g.scalar('Power', 6.)}.items():
        g.link(src, pin, g_, k)
    g.out(g_, '', 'GLOW')
    g.finish('STATIC_LIGHTING')


for stage in STAGES:
    t0 = time.time()
    try:
        for f in {'tex': (tex,), 'mat': (wall, kit, scan_materials, sky), 'mesh': (mesh,), 'map': (level_,)}[stage]:
            f()
        print(f'WORLD {stage} finished in {time.time() - t0:.0f}s')
    except Exception:
        for line in traceback.format_exc().splitlines():
            print('WORLD trace', line)
        print('WORLD failed', stage)
        break
print('WORLD complete')
