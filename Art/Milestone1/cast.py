"""Turns the workshop's .mdl files into game meshes with levels of detail.

  CAST="courier host mother_bell" make.sh script cast
  Saved/Atelier/NAME_0..2.mdl becomes /Game/World/Cast/SK_Name when it has bones, SM_Name (about its own joint) when it has none.
"""
import array
import os
import struct
import time
import traceback
from pathlib import Path

import unreal as u

SRC = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() / 'Saved' / 'Atelier'
A, W, E = u.EditorAssetLibrary, u.GeometryScript_BoneWeights, u.GeometryScript_MeshEdits
SKELETON = '/Game/Characters/Mannequins/Meshes/SK_Mannequin'
SLOTS = ['Canvas', 'Trouser', 'Enamel', 'Brass', 'Web', 'Leather', 'Rubber', 'Visor', 'Lamp', 'Jar', 'Steel', 'Paint', 'Glove', 'Rag', 'Bone', 'Oxide', 'Gunmetal', 'Walnut', 'Ember']


def read(path):
    raw = path.read_bytes()
    _, nv, nt, nb = struct.unpack_from('<4i', raw, 0)
    o = 16
    bones = [raw[o + 32 * i:o + 32 * i + 32].split(b'\0')[0].decode() for i in range(nb)]
    o += 32 * nb
    v = array.array('f')
    v.frombytes(raw[o:o + nv * 72])
    b = array.array('i')
    b.frombytes(raw[o:o + nv * 72])
    o += nv * 72
    t = array.array('i')
    t.frombytes(raw[o:o + nt * 16])
    return v, b, t, bones


def dynamic(path, skeleton):
    v, bi, t, bones = read(path)
    m = u.new_object(u.DynamicMesh)
    by = {}
    for i in range(0, len(t), 4):
        by.setdefault(t[i + 3], []).append((t[i], t[i + 1], t[i + 2]))
    used, order = sorted(by), []
    for k, s in enumerate(used):
        ids, tris = {}, []
        for f in by[s]:
            for c in f:
                if c not in ids:
                    ids[c] = len(ids)
            tris.append(u.IntVector(ids[f[0]], ids[f[1]], ids[f[2]]))
        b = u.GeometryScriptSimpleMeshBuffers()
        rows = [v[18 * c:18 * c + 10] for c in ids]
        b.set_editor_property('vertices', [u.Vector(r[0], r[1], r[2]) for r in rows])
        b.set_editor_property('normals', [u.Vector(r[3], r[4], r[5]) for r in rows])
        b.set_editor_property('uv0', [u.Vector2D(r[0] * .01 + r[1] * .013, r[2] * .01 + r[1] * .007) for r in rows])
        b.set_editor_property('vertex_colors', [u.LinearColor(r[6], r[7], r[8], r[9]) for r in rows])
        b.set_editor_property('triangles', tris)
        E.append_buffers_to_mesh(m, b, k)
        order += list(ids)
    if skeleton:
        W.copy_bones_from_skeleton(skeleton, m)
        info = next(x for x in W.get_all_bones_info(m) if not isinstance(x, u.DynamicMesh))
        at = {str(x.name): x.index for x in info}
        W.mesh_create_bone_weights(m, True)
        make, put = u.GeometryScriptBoneWeight, W.set_vertex_bone_weights
        for i, c in enumerate(order):
            w = []
            for k in range(4):
                g = v[18 * c + 14 + k]
                if g > .002:
                    x = make()
                    x.set_editor_property('bone_index', at[bones[bi[18 * c + 10 + k]]])
                    x.set_editor_property('weight', g)
                    w.append(x)
            put(m, i, w)
    return m, used, len(order), len(t) // 4


def skinned(name):
    t0 = time.time()
    sk = A.load_asset(SKELETON)
    path = f'/Game/World/Cast/SK_{name.capitalize()}'
    if A.does_asset_exist(path):
        A.delete_asset(path)
    ms, note, slots = [], [], None
    for l in range(3):
        m, used, nv, nt = dynamic(SRC / f'{name}_{l}.mdl', sk)
        slots = slots or used
        if used != slots:
            raise RuntimeError(f'{name} level {l} uses other materials')
        ms.append(m)
        note.append(f'{nv}/{nt}')
    o = u.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    o.set_editor_property('enable_recompute_normals', False)
    o.set_editor_property('materials', {SLOTS[s]: A.load_asset(f'/Game/World/S_{SLOTS[s]}') for s in slots})
    r = u.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh_lods(ms, sk, path, o)
    mesh = next(x for x in r if isinstance(x, u.SkeletalMesh))
    A.save_loaded_asset(mesh, False)
    print(f'WORLD cast {name} levels {" ".join(note)} slots {[SLOTS[s] for s in slots]} {time.time() - t0:.0f}s')


def fixed(name):
    t0 = time.time()
    path = '/Game/World/Cast/SM_' + ''.join(w.capitalize() for w in name.split('_'))
    if A.does_asset_exist(path):
        A.delete_asset(path)
    ms, note, slots = [], [], None
    for l in range(3):
        m, used, nv, nt = dynamic(SRC / f'{name}_{l}.mdl', None)
        slots = slots or used
        if used != slots:
            raise RuntimeError(f'{name} level {l} uses other materials')
        ms.append(m)
        note.append(f'{nt}')
    o = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    for k, v in (('enable_recompute_normals', False), ('enable_recompute_tangents', False), ('enable_nanite', False), ('enable_collision', False)):
        o.set_editor_property(k, v)
    r = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(ms, path, o)
    mesh = next(x for x in r if isinstance(x, u.StaticMesh))
    glow = {'Lamp', 'Jar', 'Ember'}
    for i, s in enumerate(slots):
        n = SLOTS[s]
        mesh.set_material(i, A.load_asset(f'/Game/World/S_{n}' + ('' if n in glow else '_N')))
    A.save_loaded_asset(mesh, False)
    print(f'WORLD piece {name} tris {" ".join(note)} lods {mesh.get_num_lods()} slots {[SLOTS[s] for s in slots]} {time.time() - t0:.0f}s')


try:
    for n in os.environ.get('CAST', 'courier').split():
        with open(SRC / f'{n}_0.mdl', 'rb') as f:
            bones = struct.unpack('<4i', f.read(16))[3]
        (skinned if bones else fixed)(n)
    print('WORLD complete')
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
