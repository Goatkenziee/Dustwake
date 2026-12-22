from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from weave import *
import bpy as b
from mathutils import Vector
obj=b.data.objects['TIMMY II']
assert len(obj.data.materials)==12
dg=b.context.evaluated_depsgraph_get()

mesh=obj.evaluated_get(dg).to_mesh()
mesh.calc_loop_triangles()
d=Drape();lookup={}
for f in mesh.loop_triangles:
 tri=[]
 for j in f.loops:
  i=mesh.loops[j].vertex_index;v=mesh.vertices[i].co
  normal=mesh.corner_normals[j].vector
  axis=max(range(3),key=lambda a:abs(normal[a]));other=1 if axis==0 else 0
  t=Vector((0,1,0))if other==1 else Vector((1,0,0))
  t=(t-normal*t.dot(normal)).normalized()
  uv=(v[other]*3,v[1 if axis==2 else 2]*3)
  key=(i,tuple(normal))
  if key not in lookup:lookup[key]=d.point(v*100,normal,t,uv,{'pelvis':1})
  tri.append(lookup[key])
 d.tri(tri[::-1],f.material_index)
d.save('Timmy')
