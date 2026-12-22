"""Turns the generators in Kit/ into static meshes under /Game/World/Kit, with occlusion baked per vertex.

  make.sh script kit            every piece
  KIT=Works,Cooling make.sh script kit    only these
"""
import hashlib
import importlib
import json
import os
import sys
import time
import traceback
from pathlib import Path

import unreal as u

HERE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() / 'Art' / 'Milestone1'
sys.path.insert(0, str(HERE / 'Kit'))
A = u.EditorAssetLibrary
ID = u.Transform()
SEEN = HERE.parents[1] / 'Saved' / 'kit.json'


def lists(solid):
    b = u.GeometryScriptSimpleMeshBuffers()
    b.set_editor_property('vertices', [u.Vector(*p) for p in solid.p])
    b.set_editor_property('normals', [u.Vector(*n) for n in solid.n])
    b.set_editor_property('uv0', [u.Vector2D(p[0] * .01, p[2] * .01) for p in solid.p])
    b.set_editor_property('vertex_colors', [u.LinearColor(c[0], c[1], c[2], 1) for c in solid.c])
    b.set_editor_property('triangles', [u.IntVector(*t) for t in solid.t])
    return b


def inset(solid, share=.16):
    """The same faces pulled in from their corners, so no sample sits where two parts touch."""
    group = {}
    for a, b, c in solid.t:
        group.setdefault(a, {a}).update((b, c))
    p = list(solid.p)
    for ring in group.values():
        m = [sum(solid.p[i][k] for i in ring) / len(ring) for k in range(3)]
        for i in ring:
            q = solid.p[i]
            p[i] = tuple(q[k] + (m[k] - q[k]) * share for k in range(3))
    return p


def openness(solid, mesh, reach, rays):
    """Share of the hemisphere above each vertex that is open within reach."""
    B = u.GeometryScript_Bake
    kind = u.GeometryScriptBakeOutputType()
    kind.set_editor_property('output_mode', u.GeometryScriptBakeOutputMode.RGBA)
    kind.set_editor_property('rgba', B.make_bake_type_ambient_occlusion(rays, reach, 180., 8.))
    copy = u.new_object(u.DynamicMesh)
    b = lists(solid)
    b.set_editor_property('vertices', [u.Vector(*q) for q in inset(solid)])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(copy, b, 0)
    B.bake_vertex(copy, ID, u.GeometryScriptBakeTargetMeshOptions(), mesh, ID, u.GeometryScriptBakeSourceMeshOptions(), kind, u.GeometryScriptBakeVertexOptions())
    got = u.GeometryScript_VertexColors.get_mesh_per_vertex_colors(copy, True)
    return [c.r for c in u.GeometryScript_List.convert_color_list_to_array(got[1])]


def build(name, solid, reach, material, rays=32, folder='/Game/World/Kit'):
    t0 = time.time()
    path = f'{folder}/SM_{name}'
    seen = json.loads(SEEN.read_text()) if SEEN.exists() else {}
    key = hashlib.md5(repr((solid.p, solid.c, solid.t, reach, material, rays)).encode()).hexdigest()
    if seen.get(path) == key and A.does_asset_exist(path):
        return print(f'WORLD kit {name} unchanged')
    mesh = u.new_object(u.DynamicMesh)
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, lists(solid), 0)
    shade = openness(solid, mesh, reach, rays)
    if len(shade) != len(solid.p):
        raise RuntimeError(f'{name}: {len(shade)} shades for {len(solid.p)} vertices')
    done = u.GeometryScript_List.convert_array_to_color_list([u.LinearColor(c[0], c[1], c[2], a) for c, a in zip(solid.c, shade)])
    u.GeometryScript_VertexColors.set_mesh_per_vertex_colors(mesh, done)
    if A.does_asset_exist(path):
        A.delete_asset(path)
    o = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.set_editor_property('enable_recompute_normals', False)
    o.set_editor_property('enable_recompute_tangents', False)
    o.set_editor_property('enable_nanite', False)
    o.set_editor_property('enable_collision', False)
    asset, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, o)
    if not asset:
        raise RuntimeError(f'{name}: {outcome}')
    m = A.load_asset(material)
    if not m:
        raise RuntimeError('No material ' + material)
    asset.set_material(0, m)
    A.save_loaded_asset(asset, False)
    SEEN.write_text(json.dumps({**seen, path: key}, indent=1))
    lo, hi = min(shade), max(shade)
    print(f'WORLD kit {name} tris {asset.get_num_triangles(0)} verts {len(solid.p)} open {lo:.2f}..{hi:.2f} mean {sum(shade) / len(shade):.2f} in {time.time() - t0:.1f}s')


def main():
    only = [k for k in os.environ.get('KIT', '').split(',') if k]
    for module, reach, material in (('ruins', 1300., '/Game/World/M_Hulk'), ('yard', 130., '/Game/World/K_Rubble')):
        if not (HERE / 'Kit' / f'{module}.py').exists():
            continue
        mod = importlib.import_module(module)
        for name, make in mod.KIT.items():
            if not only or name in only:
                build(name, make(), getattr(mod, 'REACH', {}).get(name, reach), getattr(mod, 'SKIN', {}).get(name, material))
    print('WORLD complete')


try:
    main()
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
    raise
