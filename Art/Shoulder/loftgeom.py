from pathlib import Path
import json,struct,numpy as np
from PIL import Image
a=Path(__file__).resolve().parent
if a.name=='Production':a=a.parent/'Dustwake/Art/Shoulder'
def mesh(k,indices=None):
 p=a/k
 doc=json.loads((p/(k+'.gltf')).read_bytes())
 blob=(p/doc['buffers'][0]['uri']).read_bytes()
 def read(i):
  r=doc['accessors'][i]; b=doc['bufferViews'][r['bufferView']]
  assert 'byteStride' not in b
  n=r['count'];d={'VEC2':2,'VEC3':3,'SCALAR':1}[r['type']]
  return np.frombuffer(blob,{5126:'<f4',5125:'<u4',5123:'<u2'}[r['componentType']],n*d,b.get('byteOffset',0)+r.get('byteOffset',0)).reshape(n,d)
 for i in (indices if indices!=None else doc['scenes'][0]['nodes']):
  o=doc['nodes'][i]
  assert not o.get('children')and not o.get('matrix')
  x,y,z,w=o.get('rotation',[0,0,0,1])
  mat=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])@np.diag(o.get('scale',[1,1,1]))
  for prim in doc['meshes'][o['mesh']]['primitives']:
   g=prim['attributes']
   pts=(read(g['POSITION'])@mat.T+o.get('translation',[0,0,0]))[:,[0,2,1]]*100
   norm=(read(g['NORMAL'])@np.linalg.inv(mat))[:,[0,2,1]]
   uv=read(g['TEXCOORD_0'])
   tri=read(prim['indices']).reshape((-1,3)).astype(int)
   if np.linalg.det(mat)<0:tri=tri[:,[0,2,1]]
   m=doc['materials'][prim['material']]
   base=m['pbrMetallicRoughness']['baseColorTexture']['index']
   tex=p/doc['images'][doc['textures'][base]['source']]['uri']
   yield i,tex,pts,norm,uv,tri
cr='overhead_crane';fac='modular_factory_facade';pole='modular_electricity_poles';box='utility_box_01'
if __name__=='__main__' and a.parent.name=='Art':
 for asset,idx in [(cr,None),(pole,[x for x in range(103)if x>=75]),(fac,[0,16,22,53,56,57,75,80,90,103,118,134,135,173,180,181]),(box,None)]:
  for i,tex,v,n,u,t in mesh(asset,idx):
   if asset==pole and i!=95:continue
   print(i,tex.stem.replace(asset,'').replace('_diff_1k',''),len(t),v.min(0).round(),v.max(0).round())

