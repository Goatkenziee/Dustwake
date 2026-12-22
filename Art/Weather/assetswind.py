from pathlib import Path
import json,struct,numpy as np
from PIL import Image
a=Path(__file__).resolve().parent
if a.name=='Production':a=a.parent/'Dustwake/Art/Weather'
def node_mtx(o):
 x,y,z,w=o.get('rotation',[0,0,0,1])
 m=np.eye(4)
 m[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(z*y+x*w),1-2*(x*x+y*y)]])@np.diag(o.get('scale',[1,1,1]))
 m[:3,3]=o.get('translation',[0,0,0])
 return m
def unit(v):return v/np.maximum(np.linalg.norm(v,axis=-1)[:,None],1e-8)
def encode(k,f):
 p=a/k
 doc=json.loads((p/(k+'.gltf')).read_bytes())
 blob=(p/doc['buffers'][0]['uri']).read_bytes()
 def read(i):
  r=doc['accessors'][i]; b=doc['bufferViews'][r['bufferView']]
  assert 'byteStride' not in b
  n=r['count'];d={'VEC2':2,'VEC3':3,'SCALAR':1}[r['type']]
  return np.frombuffer(blob,{5126:'<f4',5125:'<u4',5123:'<u2'}[r['componentType']],n*d,b.get('byteOffset',0)+r.get('byteOffset',0)).reshape(n,d)
 v=[];faces=[]
 def visit(idx,parent):
  o=doc['nodes'][idx];m=parent@node_mtx(o)
  if 'mesh' in o:
   for prim in doc['meshes'][o['mesh']]['primitives']:
    g=prim['attributes']
    pts=(read(g['POSITION'])@m[:3,:3].T+m[:3,3])[:,[0,2,1]]*100
    norm=unit((read(g['NORMAL'])@np.linalg.inv(m[:3,:3]))[:,[0,2,1]])
    uv=read(g['TEXCOORD_0'])
    tri=read(prim['indices']).reshape((-1,3)).astype(int)
    d1,d2=(pts[tri[:,x]]-pts[tri[:,0]]for x in [1,2])
    u,b=(uv[tri[:,x]]-uv[tri[:,0]]for x in [1,2])
    sign=np.where(u[:,0]*b[:,1]-u[:,1]*b[:,0]<0,-1,1)
    tan=np.zeros_like(pts)
    for j in range(3):np.add.at(tan,tri[:,j],(d1*b[:,1,None]-d2*u[:,1,None])*sign[:,None])
    tan=unit(tan-norm*(norm*tan).sum(axis=1)[:,None])
    faces.append(tri+sum(map(len,v)));v.append(np.column_stack([pts,norm,tan,uv]))
  for j in o.get('children',[]):visit(j,m)
 for i in doc['scenes'][doc.get('scene',0)]['nodes']:visit(i,np.eye(4))
 data=np.concatenate(v);tri=np.concatenate(faces)
 lo,hi=data[:,:3].min(0),data[:,:3].max(0)
 data[:,:3]-=[(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]]
 print(k,len(data),len(tri),(hi-lo).round())
 assert np.isfinite(data).all() and tri.max()<len(data)
 f.write(struct.pack('<ii',len(data),len(tri)));f.write(data.astype('<f4').tobytes());f.write(tri.astype('<i4').tobytes())
 def tex(x):
  return np.array(Image.open(p/f'textures/{k}_{x}_1k.jpg').convert('RGB').resize((512,512),Image.Resampling.LANCZOS),dtype='u1')
 for j,kind in enumerate(['diff','nor_gl','arm']):
  rgb=tex(kind)
  if j==1:rgb[:,:,1]=255-rgb[:,:,1]
  if j==2:rgb=rgb[:,:,[2,1,0]]
  f.write(np.concatenate((rgb[:,:,::-1],np.full((512,512,1),255,dtype='u1')),axis=2).tobytes())
with (a.parent.parent/'Content/Wardrobe/Station.dws').open('wb') as f:
 f.write(b'RIG1')
 for k in ['portable_generator','barrel_03','industrial_storage_cart','power_box_01','concrete_road_barrier_02']:encode(k,f)

