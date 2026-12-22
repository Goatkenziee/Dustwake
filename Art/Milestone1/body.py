"""Exports measuring data for the character workshop to Saved/Crew: the animation body with its skin weights, and a human head.

  make.sh script body      (needs the engine's MetaHumanCharacter plugin; it is only switched on for this run)

.body format: '<4i' vertices, triangles, bones, corners-have-uv | bones: 32s name, i parent, 10f (position, quaternion, scale)
            | vertices: 3f position, 8i bone, 8f weight | triangles: 3i, i material, 6f uv
"""
import array
import struct
import time
import traceback
from pathlib import Path

import unreal as u

OUT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() / 'Saved' / 'Crew'
A, L, Q, W = u.EditorAssetLibrary, u.GeometryScript_List, u.GeometryScript_MeshQueries, u.GeometryScript_BoneWeights


def items(x, fn):
    return x if isinstance(x, (list, u.Array)) else fn(x)


def export(name, path, lod):
    mesh = u.load_asset(f'{path}.{path.split("/")[-1]}')
    if not mesh:
        print(f'WORLD absent {path}')
        return
    m = u.new_object(u.DynamicMesh)
    r = u.GeometryScriptMeshReadLOD()
    r.set_editor_property('lod_index', lod)
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(mesh, m, u.GeometryScriptCopyMeshFromAssetOptions(), r)
    u.GeometryScript_MeshRepair.compact_mesh(m)
    P = items(Q.get_all_vertex_positions(m, False)[1], L.convert_vector_list_to_array)
    T = items(Q.get_all_triangle_indices(m, False)[1], L.convert_triangle_list_to_array)
    M = u.GeometryScript_Materials.get_all_triangle_material_i_ds(m)
    M = next(x for x in M if not isinstance(x, (bool, u.DynamicMesh))) if isinstance(M, tuple) else M
    M = items(M, L.convert_index_list_to_array)
    B = next(x for x in W.get_all_bones_info(m) if not isinstance(x, u.DynamicMesh))
    out = bytearray(struct.pack('<4i', len(P), len(T), len(B), 1))
    for b in B:
        t = b.world_transform
        out += struct.pack('<32si10f', str(b.name).encode()[:31], b.parent_index, t.translation.x, t.translation.y, t.translation.z,
                           t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w, t.scale3d.x, t.scale3d.y, t.scale3d.z)
    for i, p in enumerate(P):
        w = next(x for x in W.get_vertex_bone_weights(m, i) if isinstance(x, (list, u.Array)))
        w = sorted(((x.bone_index, x.weight) for x in w), key=lambda q: -q[1])[:8]
        w += [(0, 0.)] * (8 - len(w))
        out += struct.pack('<3f8i8f', p.x, p.y, p.z, *(x[0] for x in w), *(x[1] for x in w))
    for i, t in enumerate(T):
        uv = [x for x in Q.get_triangle_u_vs(m, 0, i) if isinstance(x, u.Vector2D)]
        uv = [c for x in uv for c in (x.x, x.y)] if len(uv) == 3 else [0.] * 6
        out += struct.pack('<4i6f', t.x, t.y, t.z, M[i], *uv)
    (OUT / f'{name}.body').write_bytes(out)
    slots = [str(s.material_slot_name) for s in mesh.get_editor_property('materials')]
    print(f'WORLD body {name} lod {lod} verts {len(P)} tris {len(T)} bones {len(B)} slots {slots}')


def main():
    t0 = time.time()
    if not (OUT / 'manny.body').exists():
        export('manny', '/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple', 0)
    for lod in (0, 1, 2, 3):
        export(f'face{lod}', '/MetaHumanCharacter/Face/SKM_Face', lod)
    export('human', '/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body', 1)
    print(f'WORLD body complete in {time.time() - t0:.0f}s')


try:
    main()
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
