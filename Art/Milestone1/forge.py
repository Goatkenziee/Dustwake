"""Brings the forged things into Unreal: the guns, the hunter, everything with a skin of its own.

  make.sh script forge        SETS="timmy vielle" takes only those, FRESH=1 brings everything in again

Reads what the workshop wrote (Saved/Forge/<set>: meshes, pictures, info.json) and writes /Game/World/Forge.
The names are the ones Source/Dustwake/Forged.cpp asks for. A set that is missing is left out, and the game then shows the older mesh.
"""
import array
import hashlib
import itertools
import json
import math
import os
import struct
import time
import traceback
from pathlib import Path

import unreal as u

BASE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
exec((BASE / 'Art' / 'Milestone1' / 'materials.py').read_text('utf-8').split('def main')[0])
ROOT, FORGE = '/Game/World/Forge', BASE / 'Saved' / 'Forge'
SETS = os.environ.get('SETS', 'timmy arms courier plates meds cinder vespers knell wren rush oxide shrike tocsin litany prism vigil harrow compline vielle kettle diapason host stoker').split()
SKELETON = '/Game/Characters/Mannequins/Meshes/SK_Mannequin'
FRESH = os.environ.get('FRESH') == '1'
PICTURES = {'C': ('BC', 'colour'), 'N': ('N', 'normal'), 'S': ('ORM', 'pack'), 'E': ('E', 'pack')}
LIT = u.TranslucencyLightingMode
LINEAR, COLOUR, BUMP = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, u.MaterialSamplerType.SAMPLERTYPE_COLOR, u.MaterialSamplerType.SAMPLERTYPE_NORMAL


LEDGER = FORGE / 'imported.json'
DONE = json.loads(LEDGER.read_text('utf-8')) if LEDGER.exists() else {}
SUMS = {}
SEWN = 'every bone turned like its parent'     # how things with bones are fitted. Another word here brings them all in again.


def digest(sources, how=''):
    """What is in the files, not when they were written: they travel in archives and copies. how: a word for the way they are brought in, when that has changed."""
    for f in map(str, sources):
        if f not in SUMS:
            SUMS[f] = hashlib.sha1(Path(f).read_bytes()).hexdigest()
    return hashlib.sha1((''.join(SUMS[str(f)] for f in sources) + how).encode()).hexdigest()


def newer(sources, path, how=''):
    """True when the asset is missing or was made from other files."""
    return FRESH or not (BASE / 'Content' / (path.replace('/Game/', '') + '.uasset')).exists() or DONE.get(path) != digest(sources, how)


def made(sources, *paths, how=''):
    DONE.update({p: digest(sources, how) for p in paths})
    LEDGER.write_text(json.dumps(DONE, indent=0, sort_keys=True), 'utf-8')


def pictures(name):
    """The four pictures of a set, with the settings each kind needs."""
    folder, out, jobs = FORGE / name, {}, []
    for k, (stem, kind) in PICTURES.items():
        src = next((f for f in (folder / f'{stem}.png', folder / f'{stem}.jpg') if f.exists()), None)
        if not src:
            raise RuntimeError(f'{name} has no picture {stem}')
        jobs.append((k, src, f'T_{name.capitalize()}_{k}', kind))
    todo = [j for j in jobs if newer([j[1]], f'{ROOT}/Maps/{j[2]}')]
    if todo:
        T.import_asset_tasks([put(u.AssetImportTask(), filename=str(s), destination_path=f'{ROOT}/Maps', destination_name=n, automated=True, save=False, replace_existing=True) for _, s, n, _ in todo])
    for k, src, n, kind in jobs:
        t = out[k] = load(f'{ROOT}/Maps/{n}')
        if not t:
            raise RuntimeError(f'No texture {n}')
        if (k, src, n, kind) not in todo:
            continue
        C, G = u.TextureCompressionSettings, u.TextureGroup
        put(t, srgb=kind == 'colour', never_stream=False, compression_settings=C.TC_NORMALMAP if kind == 'normal' else C.TC_BC7,
            lod_group=G.TEXTUREGROUP_WORLD_NORMAL_MAP if kind == 'normal' else G.TEXTUREGROUP_WORLD)
        if kind == 'normal':
            put(t, flip_green_channel=False)
        if k == 'S':
            # Bumps too small to see from afar make the metal duller there instead of making it sparkle.
            try:
                put(t, composite_texture=out['N'], composite_texture_mode=u.CompositeTextureMode.CTM_NORMAL_ROUGHNESS_TO_GREEN)
            except Exception as e:
                print('WORLD note, no composite roughness:', str(e)[:120])
        A.save_loaded_asset(t, False)
        made([src], f'{ROOT}/Maps/{n}')
    return out


def sample(g, name, texture, kind, uv):
    n = g.node('TextureSampleParameter2D', parameter_name=name, texture=texture, sampler_type=kind)
    g.link(uv, '', n, 'UVs')
    return n


BUILT = []


def masters(p):
    """M_Forge for everything solid, M_ForgeGlass for the glass in it. Built once, and again when the code of a shader has changed."""
    if not BUILT:
        lit = light_pictures()
        code = [HERE / 'Shaders' / 'forge.hlsl', HERE / 'Shaders' / 'forge_glass.hlsl', HERE / 'forge.py', HERE / 'materials.py'] + ([HERE / 'Shaders' / f'{k}.hlsl' for k in ('light', 'light_here', 'light_give', 'blob', 'badge')] + [BASE / 'Saved/World/light/out/rooms.json'] if lit else [])
        fresh = newer(code, f'{ROOT}/M_Forge') or newer(code, f'{ROOT}/M_ForgeGlass')
        BUILT.extend(build(p, lit) if fresh else (load(f'{ROOT}/M_Forge'), load(f'{ROOT}/M_ForgeGlass')))
        made(code, f'{ROOT}/M_Forge', f'{ROOT}/M_ForgeGlass')
    return BUILT


def build(p, lit):
    g = Graph('M_Forge')
    uv = g.node('TextureCoordinate')
    c, n = sample(g, 'Colour', p['C'], COLOUR, uv), sample(g, 'Normal', p['N'], BUMP, uv)
    s, e = sample(g, 'Pack', p['S'], LINEAR, uv), sample(g, 'Light', p['E'], LINEAR, uv)
    k = g.code('forge.hlsl', {'C': (c, 'RGB'), 'S': (s, 'RGB'), 'E': (e, 'RGB'), 'N': g.facing(), 'V': (g.node('CameraVectorWS'), ''),
                              'Core': g.vector('Core', (1., .4, .07)), 'Dye': g.vector('Dye', (1., 1., 1.)), 'Band': g.vector('Band', (1., 1., 1.)), 'Power': g.scalar('Power', 0.), 'Heat': g.scalar('Heat', 0.)}, 3,
               [('Fuel', 3), ('Rough', 1), ('Metal', 1), ('Occ', 1)])
    for pin, prop in (('return', 'COLOR'), ('Fuel', 'GLOW'), ('Rough', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        if prop != 'GLOW' or not lit:
            g.out(k, pin, prop)
    if lit:
        g.out(*g.daylight(True, (k, 'return'), g.world((n, 'RGB')), (k, 'Rough'), (k, 'Metal'), (k, 'Occ'), glow=(k, 'Fuel'), dark=.28), 'GLOW')
    g.out(n, 'RGB', 'NORMAL')
    solid = g.finish('SKELETAL_MESH', 'INSTANCED_STATIC_MESHES')
    g = Graph('M_ForgeGlass', blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=getattr(LIT, 'TLM_SURFACE_PER_PIXEL_LIGHTING', LIT.TLM_VOLUMETRIC_NON_DIRECTIONAL))
    e = sample(g, 'Light', p['E'], LINEAR, g.node('TextureCoordinate'))
    k = g.code('forge_glass.hlsl', {'E': (e, 'RGB'), 'N': g.facing(), 'V': (g.node('CameraVectorWS'), ''), 'Core': g.vector('Core', (1., .4, .07)), 'Power': g.scalar('Power', 0.)}, 3,
               [('Glow', 3), ('Rough', 1), ('Fade', 1)])
    for pin, prop in (('return', 'COLOR'), ('Glow', 'GLOW'), ('Rough', 'ROUGH'), ('Fade', 'FADE')):
        g.out(k, pin, prop)
    glass = g.finish('INSTANCED_STATIC_MESHES')
    if lit:
        plain()
    return solid, glass


def plain():
    """Only for the hospital. M_Plain: chips, splinters, small parts of one colour (DW::Surface in Palette.h). M_Badge: the enamel badges people wear (Enamel.cpp).
    M_Blob: the soft shadow under people (RoomLight.cpp)."""
    g = Graph('M_Plain')
    c, r, m = g.vector('Tint', (.2, .2, .2)), g.scalar('Rough', .7), g.scalar('Metal', 0.)
    for a, prop in ((c, 'COLOR'), (r, 'ROUGH'), (m, 'METAL')):
        g.out(*a, prop)
    g.out(*g.daylight(True, c, g.facing(), r, m), 'GLOW')
    g.finish('INSTANCED_STATIC_MESHES')
    g = Graph('M_Badge')
    paint = g.node('VertexColor')
    k = g.code('badge.hlsl', {'Paint': (paint, ''), 'Kind': (paint, 'A')}, 3, [('Rough', 1), ('Metal', 1)])
    for pin, prop in (('return', 'COLOR'), ('Rough', 'ROUGH'), ('Metal', 'METAL')):
        g.out(k, pin, prop)
    g.out(*g.daylight(True, (k, 'return'), g.facing(), (k, 'Rough'), (k, 'Metal')), 'GLOW')
    g.finish('INSTANCED_STATIC_MESHES')
    g = Graph('M_Blob', blend_mode=u.BlendMode.BLEND_MODULATE, shading_model=u.MaterialShadingModel.MSM_UNLIT)
    k = g.code('blob.hlsl', {'UV': (g.node('TextureCoordinate'), ''), 'Much': g.scalar('Much', .62)}, 3)
    g.out(k, 'return', 'GLOW')
    g.finish('INSTANCED_STATIC_MESHES')


def span(path):
    """The diagonal of a mesh in metres."""
    raw = path.read_bytes()
    v = array.array('f')
    v.frombytes(raw[16:16 + struct.unpack_from('<4i', raw, 0)[1] * 64])
    return math.sqrt(sum((max(v[k::16]) - min(v[k::16])) ** 2 for k in range(3))) / 100


def full(path):
    with open(path, 'rb') as f:
        return struct.unpack('<4i', f.read(16))[2] > 0


def soft(path):
    """A mesh with bones. 24 numbers a point: place, normal, tangent and its sign, picture, four spare, four bones, their shares."""
    raw = path.read_bytes()
    magic, nv, nt, _, nb = struct.unpack_from('<5i', raw, 0)
    if magic != 0x33544C46:
        raise RuntimeError(f'{path} is no soft mesh')
    bones, o = [raw[20 + 32 * i:52 + 32 * i].split(b'\0')[0].decode() for i in range(nb)], 20 + 32 * nb
    v, t = array.array('f'), array.array('i')
    v.frombytes(raw[o:o + nv * 96])
    t.frombytes(raw[o + nv * 96:o + nv * 96 + nt * 16])
    return v, t, bones


def axes(t):
    """Place and axes of a bone, the way the workshop writes them down."""
    p, (x, y, z, w) = t.translation, (t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w)
    return [p.x, p.y, p.z, 1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y), 2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x),
            2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)]


# The 24 ways to name the axes of a box: which axis of the workshop's bone is axis 0, 1, 2 of the real one, and whether it points the other way.
NAMES = [(p, s) for p in itertools.permutations(range(3)) for s in itertools.product((1, -1), repeat=3) if s[0] * s[1] * s[2] * (1 if p in ((0, 1, 2), (1, 2, 0), (2, 0, 1)) else -1) == 1]


def turns(mine, real, up):
    """How every bone has to turn to lie as in the real skeleton. The workshop does not always name the axes of a bone the way Unreal's mannequin does: the x of a leg points
    down there and up here, and an arm is rolled by a quarter. Taken at its word that puts the boots on upside down. But a bone turns about as its parent does, and that tells which axes are the same ones."""
    got = {}

    def way(b):
        if b in got:
            return got[b]
        like = way(up[b]) if up.get(b) in mine and up.get(b) in real else [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
        a, c = mine[b][3:], real[b][3:]
        each = [[[sum(s[k] * c[3 * k + r] * a[3 * p[k] + q] for k in range(3)) for q in range(3)] for r in range(3)] for p, s in NAMES]
        got[b] = max(each, key=lambda m: sum(m[r][q] * like[r][q] for r in range(3) for q in range(3)))
        return got[b]

    return {b: way(b) for b in mine if b in real}


def fit(v, bones, mine, real, up):
    """The workshop sews on a body of its own. Every point goes with its bones to where this skeleton has them. Returns the farthest a joint had to move."""
    move, far, turn = [], (0., ''), turns(mine, real, up)
    used = {int(v[24 * i + 16 + k]) for i in range(len(v) // 24) for k in range(4) if v[24 * i + 20 + k] > .002}
    for i, b in enumerate(bones):
        if i not in used:
            move.append(None)
            continue
        a, c = mine[b], real[b]
        m = turn[b]
        move.append((m, [c[r] - sum(m[r][q] * a[q] for q in range(3)) for r in range(3)]))
        far = max(far, (math.dist(a[:3], c[:3]), b))
    for i in range(0, len(v), 24):
        s = [(move[int(v[i + 16 + k])], v[i + 20 + k]) for k in range(4) if v[i + 20 + k] > .002]
        n = sum(w for _, w in s)
        m = [[sum(q[0][r][c] * w for q, w in s) / n for c in range(3)] for r in range(3)]
        for at, turn in ((0, False), (3, True), (6, True)):
            x, y, z = v[i + at:i + at + 3]
            o = [m[r][0] * x + m[r][1] * y + m[r][2] * z + (0 if turn else sum(q[1][r] * w for q, w in s) / n) for r in range(3)]
            long = math.sqrt(sum(c * c for c in o)) or 1. if turn else 1.
            v[i + at], v[i + at + 1], v[i + at + 2] = o[0] / long, o[1] / long, o[2] / long
    return far


def limbs(path, files, skin, rest):
    """Gloves and sleeves: one skeletal mesh with levels, on the skeleton everybody in this game has."""
    W, E, L = u.GeometryScript_BoneWeights, u.GeometryScript_MeshEdits, u.GeometryScript_List
    sk = load(SKELETON)
    if not sk:
        raise RuntimeError('no skeleton, run setup.ps1 first')
    if A.does_asset_exist(path):
        A.delete_asset(path)
    ms, exact, far = [], True, (0., '')
    for f in files:
        v, t, bones = soft(f)
        m = u.new_object(u.DynamicMesh)
        W.copy_bones_from_skeleton(sk, m)
        info = next(x for x in W.get_all_bones_info(m) if not isinstance(x, u.DynamicMesh))
        at, real = {str(x.name): x.index for x in info}, {str(x.name): axes(x.world_transform) for x in info}
        named = {x.index: str(x.name) for x in info}
        far = fit(v, bones, rest, real, {str(x.name): named.get(x.parent_index) for x in info})
        n = range(0, len(v), 24)
        b = u.GeometryScriptSimpleMeshBuffers()
        put(b, vertices=[u.Vector(*v[i:i + 3]) for i in n], normals=[u.Vector(*v[i + 3:i + 6]) for i in n], uv0=[u.Vector2D(*v[i + 10:i + 12]) for i in n],
            triangles=[u.IntVector(*t[i:i + 3]) for i in range(0, len(t), 4)])
        E.append_buffers_to_mesh(m, b, 0)
        try:
            along = [v[i + 6:i + 9] for i in n]
            over = [[v[i + 9] * c for c in (v[i + 4] * v[i + 8] - v[i + 5] * v[i + 7], v[i + 5] * v[i + 6] - v[i + 3] * v[i + 8], v[i + 3] * v[i + 7] - v[i + 4] * v[i + 6])] for i in n]
            u.GeometryScript_Normals.set_mesh_per_vertex_tangents(m, L.convert_array_to_vector_list([u.Vector(*q) for q in along]), L.convert_array_to_vector_list([u.Vector(*q) for q in over]))
        except Exception as e:
            exact = False
            print('WORLD note, the engine works out the tangents itself:', str(e)[:120])
        W.mesh_create_bone_weights(m, True)
        for k, i in enumerate(n):
            w = []
            for q in range(4):
                if v[i + 20 + q] > .002:
                    w.append(put(u.GeometryScriptBoneWeight(), bone_index=at[bones[int(v[i + 16 + q])]], weight=v[i + 20 + q]))
            W.set_vertex_bone_weights(m, k, w)
        ms.append(m)
    o = u.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    put(o, enable_recompute_normals=False, enable_recompute_tangents=not exact, materials={'Set': skin})
    r = u.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh_lods(ms, sk, path, o)
    mesh = next((x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, u.SkeletalMesh)), None)
    if not mesh:
        raise RuntimeError(f'{path} could not be built')
    A.save_loaded_asset(mesh, False)
    print(f'WORLD limbs {path.split("/")[-1]}: {len(ms)} levels, farthest joint moved {far[0]:.1f} cm ({far[1]})')


def forge(name):
    t0, folder, title = time.time(), FORGE / name, name.capitalize()
    info = json.loads((folder / 'info.json').read_text('utf-8'))
    p = pictures(name)
    solid, clear = masters(p)
    flame = info.get('flame', [1., .4, .07])
    skins = [variant(f'MI_Forge_{title}', solid, {'Colour': p['C'], 'Normal': p['N'], 'Pack': p['S'], 'Light': p['E']}, {'Core': flame}),
             variant(f'MI_ForgeGlass_{title}', clear, {'Light': p['E']}, {'Core': flame})]
    big, count, kept = name == 'vielle', 0, 0
    for part in info['parts']:
        bent = [f for f in (folder / f'{part}_{k}.fms' for k in range(3)) if f.exists()]
        if bent:
            path = f'{ROOT}/SK_{title}_{part.capitalize()}'
            if newer(bent, path, SEWN):
                limbs(path, bent, skins[0], info['rest'])
                made(bent, path, how=SEWN)
                count += 1
            else:
                kept += 1
            continue
        files = [f for f in (folder / f'{part}_{k}.fmd' for k in range(3)) if f.exists() and full(f)]
        if not files:
            continue
        d = span(files[0])
        # When the simpler levels take over: metres from the eye, turned into the share of the screen the part fills there.
        sizes = [2.] + [min(1.9, 1.37 * d / far) for far in ((9., 23.) if big else (4.2, 11.))]
        for left in ('', '|L') if big else ('',):
            path = f'{ROOT}/SM_{title}_{part.capitalize()}' + ('_L' if left else '')
            if not newer(files, path):
                kept += 1
                continue
            m = u.WorldKit.mesh(path, [str(f) + left for f in files], skins, [], sizes[:len(files)], 0, -1)
            if not m:
                raise RuntimeError(f'{path} could not be built')
            A.save_loaded_asset(m, False)
            made(files, path)
            count += 1
    u.SystemLibrary.collect_garbage()
    print(f'WORLD forged {name}: {count} parts, {kept} unchanged, {time.time() - t0:.0f}s')


def torch():
    """The reflector of the shoulder lamp. The game takes a plain cone when this is not there, so nothing stops because of it."""
    path, src = f'{ROOT}/IES_Torch', FORGE / 'Torch.ies'
    space = {'__name__': 'torch_', '__file__': str(BASE / 'Art' / 'Milestone1' / 'torch.py')}
    exec((BASE / 'Art' / 'Milestone1' / 'torch.py').read_text('utf-8'), space)
    FORGE.mkdir(parents=True, exist_ok=True)
    space['write'](src)
    if not newer([src], path):
        return
    T.import_asset_tasks([put(u.AssetImportTask(), filename=str(src), destination_path=ROOT, destination_name='IES_Torch', automated=True, save=False, replace_existing=True)])
    t = load(path)
    if not t or t.get_class().get_name() != 'TextureLightProfile':
        raise RuntimeError('the light profile came out as ' + (t.get_class().get_name() if t else 'nothing'))
    A.save_loaded_asset(t, False)
    made([src], path)
    print('WORLD torch profile imported')


def fire():
    """M_Flame, the tongues of every jet, blast and flare (Cinders.cpp). Without it the game shows the older soft flames."""
    code = [HERE / 'Shaders' / 'flame.hlsl', HERE / 'forge.py']
    if not newer(code, f'{ROOT}/M_Flame'):
        return
    g = Graph('M_Flame', shading_model=u.MaterialShadingModel.MSM_UNLIT, blend_mode=u.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True)
    out, up = g.node('Constant3Vector', -1300, constant=u.LinearColor(0, 0, 1, 0)), g.node('Transform', -1100, transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                                                                                         transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.link(out, '', up, '')
    hold = g.node('VertexInterpolator', -950)   # an instance knows its own size only where its corners are placed
    g.link(up, '', hold, '')
    k = g.code('flame.hlsl', {'UV': (g.node('TextureCoordinate'), ''), 'T': (g.node('Time'), ''), 'Up': (hold, ''), 'Tint': g.vector('Tint', (1., .23, .02)),
                              'Soft': (g.node('DepthFade', opacity_default=1., fade_distance_default=26.), '')}, 3, [('Fade', 1)])
    g.out(k, 'return', 'GLOW')
    g.out(k, 'Fade', 'FADE')
    g.finish('INSTANCED_STATIC_MESHES')
    made(code, f'{ROOT}/M_Flame')


def steel():
    """The striped plate of the old street machines (Art/Foundry/steel.py). It takes the place of three pictures whose origin nobody wrote down."""
    home, maps = '/Game/Relay/Foundry', BASE / 'Art' / 'Foundry' / 'Maps'
    for k in ('A', 'D', 'N'):
        src, name = maps / f'T_SteelCream_{k}.jpg', f'T_SteelCream_{k}'
        if not src.exists() or not newer([src], f'{home}/{name}'):
            continue
        T.import_asset_tasks([put(u.AssetImportTask(), filename=str(src), destination_path=home, destination_name=name, automated=True, save=False, replace_existing=True)])
        t, C = load(f'{home}/{name}'), u.TextureCompressionSettings
        if not t:
            raise RuntimeError(f'No texture {name}')
        put(t, srgb=k == 'D', compression_settings={'A': C.TC_MASKS, 'D': C.TC_DEFAULT, 'N': C.TC_NORMALMAP}[k])
        if k == 'N':
            put(t, flip_green_channel=False)
        A.save_loaded_asset(t, False)
        made([src], f'{home}/{name}')
        print('WORLD', name, 'is ours now')


try:
    steel()
except Exception as e:
    print('WORLD note, the street machines keep their old plate:', str(e)[:200])
try:
    fire()
except Exception as e:
    print('WORLD note, fire keeps its older look:', str(e)[:200])
try:
    torch()
except Exception as e:
    print('WORLD note, the lamp keeps a plain cone:', str(e)[:200])
missing = [s for s in SETS if not (FORGE / s / 'info.json').exists()]
if missing:
    print('WORLD note, not here:', ' '.join(missing))
bad = 0
for s in SETS:
    if s in missing:
        continue
    try:
        forge(s)
    except Exception:
        bad += 1
        print('WORLD failed ' + s + ' ' + traceback.format_exc().replace('\n', ' | '))
print('WORLD complete' if not bad else f'WORLD failed {bad} sets')
