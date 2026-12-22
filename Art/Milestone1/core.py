"""Exports modelling guides for the crew suits to Saved/Crew: a clean wrap of the base body, and the bare hands.

  make.sh script core
"""
import array
import struct
import time
import traceback
from pathlib import Path

import unreal as u

OUT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() / 'Saved' / 'Crew'
A, L, Q = u.EditorAssetLibrary, u.GeometryScript_List, u.GeometryScript_MeshQueries
E = u.GeometryScript_MeshEdits
BODY = '/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple'


def items(x, fn):
    return x if isinstance(x, (list, u.Array)) else fn(x)


def grid(cell):
    g = u.GeometryScript3DGridParameters()
    g.set_editor_property('size_method', u.GeometryScriptGridSizingMethod.GRID_CELL_SIZE)
    g.set_editor_property('grid_cell_size', cell)
    return g


def source(keep):
    m = u.new_object(u.DynamicMesh)
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(A.load_asset(BODY), m, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
    P = items(Q.get_all_vertex_positions(m, False)[1], L.convert_vector_list_to_array)
    T = items(Q.get_all_triangle_indices(m, False)[1], L.convert_triangle_list_to_array)
    drop = [i for i, t in enumerate(T) if not keep([P[k] for k in (t.x, t.y, t.z)])]
    E.delete_triangles_from_mesh(m, L.convert_array_to_index_list(drop, u.GeometryScriptIndexType.TRIANGLE))
    u.GeometryScript_MeshRepair.compact_mesh(m)
    return m


def write(name, m):
    n = u.GeometryScriptCalculateNormalsOptions()
    if name == 'core':
        u.GeometryScript_Normals.set_per_vertex_normals(m)
    P = items(Q.get_all_vertex_positions(m, False)[1], L.convert_vector_list_to_array)
    N = items(u.GeometryScript_Normals.get_mesh_per_vertex_normals(m, True)[1], L.convert_vector_list_to_array)
    T = items(Q.get_all_triangle_indices(m, False)[1], L.convert_triangle_list_to_array)
    p, t = array.array('f'), array.array('i')
    for a, b in zip(P, N):
        p.extend((a.x, a.y, a.z, b.x, b.y, b.z))
    for v in T:
        t.extend((v.x, v.y, v.z))
    with open(OUT / f'{name}.bin', 'wb') as f:
        f.write(struct.pack('<2i', len(P), len(T)))
        p.tofile(f)
        t.tofile(f)
    print(f'WORLD {name} verts {len(P)} tris {len(T)}')


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    write('hands', source(lambda q: all(abs(v.x) > 45.5 for v in q)))
    m = source(lambda q: sum(v.z for v in q) / 3 < 163.5)
    s = u.GeometryScriptSolidifyOptions()
    s.set_editor_property('grid_parameters', grid(.7))
    u.GeometryScript_MeshVoxelProcessing.apply_mesh_solidify(m, s)
    o = u.GeometryScriptMorphologyOptions()
    o.set_editor_property('operation', u.GeometryScriptMorphologicalOpType.CLOSE)
    o.set_editor_property('distance', 1.6)
    o.set_editor_property('sdf_grid_parameters', grid(.7))
    o.set_editor_property('mesh_grid_parameters', grid(.7))
    u.GeometryScript_MeshVoxelProcessing.apply_mesh_morphology(m, o)
    r = u.GeometryScriptUniformRemeshOptions()
    r.set_editor_property('target_type', u.GeometryScriptUniformRemeshTargetType.TARGET_EDGE_LENGTH)
    r.set_editor_property('target_edge_length', 1.35)
    k = u.GeometryScriptRemeshOptions()
    k.set_editor_property('discard_attributes', True)
    u.GeometryScript_Remeshing.apply_uniform_remesh(m, k, r)
    f = u.GeometryScriptIterativeMeshSmoothingOptions()
    f.set_editor_property('num_iterations', 14)
    f.set_editor_property('alpha', .35)
    u.GeometryScript_MeshDeformers.apply_iterative_smoothing_to_mesh(m, u.GeometryScriptMeshSelection(), f)
    write('core', m)
    print(f'WORLD complete {time.time() - t0:.1f}s')


try:
    main()
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
    raise
