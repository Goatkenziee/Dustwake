import bpy as b,numpy as np
from pathlib import Path
p=Path(__file__).resolve().parent
f=p.parents[2]/'export'/'SKM_Manny_Simple.fbx'
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=str(f),use_anim=False)
arm=next(o for o in b.context.scene.objects if o.type=='ARMATURE')
body=next(o for o in b.context.scene.objects if o.type=='MESH')
v=np.array([list(body.matrix_world@z.co)for z in body.data.vertices])*[100,-100,100]
for j in arm.data.bones:
 if j.name.endswith('_l') and any(i in j.name for i in ['hand','thumb','index','pinky','middle','ring']):
  print(j.name, (np.array(arm.matrix_world@j.head_local)*[100,-100,100]).round(2))
indices=np.unique(np.load(p.parent/'Shift/gaunt.npz')['f'])
lite=[]
for i in indices:
 k=body.data.vertices[i]
 lite.append({body.vertex_groups[g.group].name:g.weight for g in k.groups if g.weight>.0005})
bones=sorted(set().union(*lite));print(bones)
weights=np.array([[d.get(k,0.)for k in bones]for d in lite],dtype='<f4')
np.savez(p/'fingers.npz',bones=bones,weights=weights)

