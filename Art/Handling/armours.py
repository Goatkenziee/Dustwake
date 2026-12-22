"""Rebuild the TIMMY II physical material atlas from original DWF geometry and Metal Plate 02.
Run from Art/Handling with Blender's bpy 4.3 module, Pillow and NumPy.
"""
from pathlib import Path
import numpy as np, math, struct, time
from PIL import Image
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
a=Path(__file__).resolve().parent
src=a.parents[1]/'Content/Wardrobe'
size=2048
def unit(x):return x/np.maximum(1.e-8,np.linalg.norm(x,axis=-1)[:,None])
t0=time.time()
chunks=[]
for mesh in ['TimmyBody','FluxClip']:
 b=(src/(mesh+'.dwf')).read_bytes()
 magic,j,n,m=struct.unpack_from('<4I',b)
 v=np.frombuffer(b,offset=16+j*32,count=n*13,dtype='<f4').reshape(n,13)
 f=np.frombuffer(b,offset=16+j*32+n*52,dtype='<i4').reshape(m,4)
 chunks.append((mesh,b[:16+j*32],v,f))
v=np.concatenate([i[2]for i in chunks])
f=np.concatenate([i[3]+np.array([0 if k==0 else len(chunks[0][2])]*3+[0]) for k,i in enumerate(chunks)])
pos=v[:,:3];ns=v[:,3:6]
xyz=pos[f[:,:3]]
normal=unit(np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0]))
normal*=np.where((normal*ns[f[:,0]]).sum(-1)<0,-1,1)[:,None]
# Connect faces only within a material and a common projection plane.
label=np.argmax(abs(normal),1)*2+(np.take_along_axis(normal,np.argmax(abs(normal),1)[:,None],axis=1).ravel()<0)
parent=np.arange(len(f))
def root(i):
 while parent[i]!=i:parent[i]=parent[parent[i]];i=parent[i]
 return i
edges={};wear=np.zeros((len(f),3))
weld=np.unique(pos.round(4),axis=0,return_inverse=True)[1].reshape(-1)
for i,t in enumerate(weld[f[:,:3]]):
 for k in range(3):
  x,y=sorted((t[k-2],t[k-1]))
  if (x,y) in edges:
   u,l=edges[x,y]
   dot=normal[i]@normal[u]
   if label[u]==label[i] and f[u,3]==f[i,3] and dot>.6:parent[root(u)]=root(i)
   # Only abrade raised edges, never the inside of a recess.
   if normal[i]@(xyz[u,l]-xyz[i,k-1])<-.0005 and dot<.985:
    wear[i,k]=wear[u,l]=min(1.,(1.-dot)*2.6)
  else:edges[x,y]=(i,k)
groups={}
for i in range(len(f)):groups.setdefault(root(i),[]).append(i)
charts=list(groups.values())
uv=np.zeros((len(f),3,2));tan=np.zeros((len(f),3))
for q in range(6):
 idx=label==q; axis=q//2
 u=np.eye(3)[(axis+1)%3]
 normalq=np.eye(3)[axis]*(-1 if q%2 else 1)
 uv[idx]=xyz[idx]@np.stack([u,np.cross(normalq,u)],axis=1)
 tan[idx]=u
boxes=[]
for inds in charts:
 a1=uv[inds].min((0,1));a2=uv[inds].max((0,1))
 uv[inds]-=a1
 boxes.append(a2-a1)
boxes=np.array(boxes)
big=boxes.min(1)>.135
order=np.argsort(-boxes[:,1])
order=order[big[order]]
def pack(scale):
 dims=np.ceil(boxes*scale).astype(int)+6
 x=h=0;y=18
 origin=np.zeros_like(dims)
 for i in order:
  w,d=dims[i]
  if x+w>size:x=0;y+=h;h=0
  if y+d>size or w>size:return None
  origin[i]=[x+3,y+3];h=max(h,d);x+=w
 return origin
scale=33
while pack(scale) is None:scale-=.5
origins=pack(scale)
for i,inds in enumerate(charts):
 if big[i]:uv[inds]=uv[inds]*scale+origins[i]
 else:uv[inds]=np.array([16+f[inds[0],3]*36,8])
print(len(f),len(charts),scale,'px/cm',len(v),pos.min(0),pos.max(0),flush=True)
# Preserve the split receiver and animated spine as independent components.
for k,(mesh,b,vo,fo) in enumerate(chunks):
 start=0 if k==0 else len(chunks[0][3])
 idx=slice(start,start+len(fo))
 mapping=np.column_stack((fo[:,:3].ravel(),uv[idx].reshape(-1,2),np.repeat(tan[idx],3,axis=0)))
 unique,rev=np.unique(mapping,axis=0,return_inverse=True)
 out=vo[unique[:,0].astype(int)].copy()
 out[:,9:11]=(unique[:,1:3]+.5)/size
 t=unique[:,3:]
 out[:,6:9]=unit(t-(t*out[:,3:6]).sum(1)[:,None]*out[:,3:6])
 faces=fo.copy();faces[:,:3]=rev.reshape(-1,3)
 faces[(faces[:,3]<7)&(faces[:,3]!=4),3]=0
 assert len(out)<120000
 (src/(mesh+'Fit.dwf')).write_bytes(b[:8]+struct.pack('<I',len(out))+b[12:]+out.tobytes()+faces.tobytes())
 print(mesh,len(out),flush=True)
# Low discrepancy cosine-weighted occlusion on the actual receiver, in centimetres.
tree=BVHTree.FromPolygons(pos.tolist(),f[:,:3].tolist(),all_triangles=True)
rays=[]
for k in range(28):
 z=math.sqrt((k+.5)/28)
 r=math.sqrt(1.-z*z)
 rays.append(Vector((r*math.cos(k*2.39996),r*math.sin(k*2.39996),z)))
occ=np.ones(len(pos))
for i,(p,n) in enumerate(zip(pos,ns)):
 n=Vector(n);rot=n.to_track_quat('Z','Y');o=Vector(p)+n*.013
 total=0
 for ray in rays:
  dist=tree.ray_cast(o,rot@ray,5.8)[3]
  if dist!=None:total+=1.-dist/5.8
 occ[i]=1.-.82*total/len(rays)
print('contact',round(time.time()-t0),flush=True)
# Rasterise texel centres and carry a real distance to the nearest convex edge.
layer=np.zeros((size,size,3),dtype=np.float32)
material=np.full((size,size),-1,dtype=np.int8)
lower=np.ceil(uv.min(1)).astype(int);upper=np.floor(uv.max(1)).astype(int)
dims=upper-lower+1
area=dims.prod(1)
ids=np.argsort(-area)
for ii in np.split(ids,np.where(np.diff(np.cumsum(area[ids])//320000))[0]+1):
 if len(ii)==0:continue
 ii=ii[area[ii]>0]
 if not len(ii):continue
 ind=np.repeat(ii,area[ii])
 rel=np.arange(len(ind))-np.repeat(np.cumsum(area[ii])-area[ii],area[ii])
 x=lower[ind,0]+rel%dims[ind,0];y=lower[ind,1]+rel//dims[ind,0]
 v0=uv[ind,0];v1=uv[ind,1]-v0;v2=uv[ind,2]-v0
 d=np.stack([x,y],1)-v0
 def cross(p,q):return p[:,0]*q[:,1]-p[:,1]*q[:,0]
 det=cross(v1,v2)
 det[abs(det)<1e-9]=1.e-8
 b1=cross(d,v2)/det;b2=cross(v1,d)/det
 bary=np.stack((1-b1-b2,b1,b2),1)
 mask=bary.min(1)>=-.00001
 if not mask.any():continue
 x=x[mask];y=y[mask];bary=bary[mask];ind=ind[mask]
 tri=uv[ind]
 h=abs(det[mask,None])/np.maximum(.001,np.linalg.norm(tri[:,[1,2,0]]-tri[:,[2,0,1]],axis=-1))
 scrape=(wear[ind]*np.exp(-bary*h/1.37)).max(-1)
 layer[y,x,0]=(bary*occ[f[ind,:3]]).sum(-1)
 layer[y,x,1]=scrape
 layer[y,x,2]=(bary*xyz[ind,:,0]).sum(-1)
 material[y,x]=f[ind,3]
maps=[np.asarray(Image.open(a/('metal_plate_02_'+k+'.jpg')).convert('RGB')) for k in ('Diffuse','nor_dx','arm')]
palette=np.array([[74,83,86],[150,47,32],[37,42,43],[159,110,60],[191,174,141],[50,99,102],[127,130,126]]+[[106,98,80]]*5)
target=np.zeros((size,size,9),dtype='u1')
for z in range(0,size,128):
 y,x=np.where(material[z:z+128]>=0);y=y+z
 if not len(y):continue
 m=material[y,x];ao,edge,front=layer[y,x].T
 dx=(x+11)%2048;dy=(y+57)%2048
 col,norm,arm=[arr[dy,dx].astype(float)for arr in maps]
 grit=col.mean(1)-72.
 scuff=np.clip(edge*(.85+grit*.039)+(np.maximum(0,grit-30)*.008),0,1)*np.clip(ao*1.6,0,1)
 metal=np.array([.66,.18,.21,.83,.12,.32,.79]+[.4]*5)[m]
 rough=np.array([.454,.485,.59,.342,.6,.46,.402]+[.51]*5)[m]
 # Maintenance contour around the cast lid and bluing at the hot end.
 base=palette[m]+grit[:,None]*.66
 base+=np.maximum(0,(front-40.)*.04)[:,None]*np.array([-18,-14,3])
 base=base*(1.-scuff[:,None])+scuff[:,None]*[183,172,149]
 base*=np.clip(.37+.76*ao,.37,1.08)[:,None]
 target[y,x,:3]=np.clip(base,7,245)
 target[y,x,3:6]=np.clip((norm-128)*[1.56,1.56,1]+128,0,255)
 target[y,x,6:]=np.clip(np.stack([metal*255+scuff*80,rough*255+(arm[:,1]-168)*.67-scuff*29,ao*252],1),16,255)
mask=material>=0
for _ in range(3):
 old=mask.copy()
 for shift in ((0,1),(0,-1),(1,0),(-1,0),(1,1),(1,-1),(-1,-1),(-1,1)):
  y,x=np.where(~mask&np.roll(old,shift,(0,1)))
  target[y,x]=target[y-shift[0],x-shift[1]];mask[y,x]=True
# Colour gutters for sub-texel details, including chamfered corners.
for k,rgb in enumerate(palette):
 target[1:16,6+k*36:28+k*36]=[*np.minimum(255,rgb+13),128,128,255,141,121,228]
# A residual polygon thinner than a texel gets its own parent coating.
for i in order:
 x,y=origins[i]
 w,h=np.ceil(boxes[i]*scale).astype(int)+1
 t=target[y:y+h,x:x+w]
 t[~mask[y:y+h,x:x+w]]=[*palette[f[charts[i][0],3]],128,128,255,112,135,235]
with (src/'FoundryCoat.dws').open('wb')as out:
 out.write(struct.pack('<4sI',b'FCT1',size))
 for k in [0,3,6]:
  im=target[:,:,k:k+3]
  tmp=np.full((size,size,4),255,dtype='u1');tmp[:,:,:3]=im[:,:,::-1]
  out.write(tmp.tobytes())
  if k==0:Image.fromarray(im).resize((512,512)).save(a/'UV.jpg',quality=92)
print('atlas ready',int(time.time()-t0),flush=True)

