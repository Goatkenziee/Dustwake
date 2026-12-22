from loftgeom import *
from collections import defaultdict
packs=defaultdict(list)
def put(asset,idx,point,angle=0,scale=(1,1,1),origin=(0,0,0)):
 rad=np.deg2rad(angle);c,s=np.cos(rad),np.sin(rad)
 mat=np.array([[c,-s,0],[s,c,0],[0,0,1]])@np.diag(scale)
 for i,tex,v,n,u,t in mesh(asset,idx):
  packs[tex].append(((v-origin)@mat.T+point,n@np.linalg.inv(mat),u,t))
def wall(x,y,length,height,yaw,variant):
 # Each 6m bay fits existing collision, no extra doors or invisible blockers.
 for i in range(4):
  kind=(variant+i)%3
  for number,offset in [([134,180],(100,0,0)) if kind==0 else ([135,181],(-1600,0,0))if kind==1 else ([103,22],(0,0,400))]:
   step=length/2400
   def slot(nodes,base,u,v):
    put(fac,nodes,(x+(-1 if yaw else 1)*step*(600*i+u-1200),y,v*height/600),yaw,(step,1.05,height/600),base)
   slot(number,offset,0,0)
   if kind==2:slot([118,16],(-1200,0,400),300,0)
   for j in [0,300]:
    if (kind+j//300)%2==0:slot([118,16],(-1200,0,400),j,300)
    else:slot([103,22],(0,0,400),j,300)
    slot([0],(-2000,0,500),j,294)
    slot([80],(-2000,0,600),j,580)
wall(-6900,1289,2440,898,180,0)
wall(-6900,-1254,2650,721,0,1)
# Span the two crane beds fixed above the disused production line.
put(cr,[2,0],(-6600,10,810),90,(2.26,1.28,1.14))
put(cr,[1],(-6600,321,810),90,(1.24,1.28,1.14))
for X,Y,r in [(-9640,-585,-13),(-8115,863,26),(-5800,-955,11)]:
 put(pole,range(76,103),(X,Y,-2),r,(1.2,1.2,1.16),(-250,0,0))
for where,ang in [((-9610,-585,1),-66),((-8141,833,1),-58),((-5851,-947,1),-88)]:
 put(box,None,where,ang)
def unit(v):return v/np.maximum(np.linalg.norm(v,axis=-1)[:,None],1e-8)
def encode(f,tex,items):
 pos=[];tri=[];start=0
 for pts,norm,uv,idx in items:
  norm=unit(norm)
  d1,d2=(pts[idx[:,x]]-pts[idx[:,0]]for x in (1,2))
  u,b=(uv[idx[:,x]]-uv[idx[:,0]]for x in (1,2))
  sign=np.where(u[:,0]*b[:,1]-u[:,1]*b[:,0]<0,-1,1)
  tan=np.zeros_like(pts)
  for j in range(3):np.add.at(tan,idx[:,j],(d1*b[:,1,None]-d2*u[:,1,None])*sign[:,None])
  tan=unit(tan-norm*(norm*tan).sum(axis=1)[:,None])
  tri.append(idx+start);pos.append(np.column_stack([pts,norm,tan,uv]));start+=len(pts)
 v=np.concatenate(pos);t=np.concatenate(tri)
 print(tex.stem,len(v),len(t))
 assert len(v)<240000 and len(t)<220000 and np.isfinite(v).all()and t.max()<len(v)
 f.write(struct.pack('<ii',len(v),len(t)));f.write(v.astype('<f4').tobytes());f.write(t.astype('<i4').tobytes())
 top=1024 if tex.stem.startswith(("modular_factory_facade_brick_","modular_factory_facade_windows_","modular_factory_facade_garage_","overhead_crane_diff")) else 512
 f.write(struct.pack("<i",top))
 for j,kind in enumerate(['diff','nor_gl','arm']):
  img=Image.open(str(tex).replace('_diff_',f'_{kind}_')).convert('RGB')
  # Supply the full mip chain to avoid aliasing on angled window reveals and brickwork.
  for size in [1024,512,256,128,64,32,16,8,4,2,1]:
   if size>top:continue
   rgb=np.array(img.resize((size,size),Image.Resampling.LANCZOS),dtype='u1')
   if j==1:rgb[:,:,1]=255-rgb[:,:,1]
   if j==2:rgb=rgb[:,:,[2,1,0]]
   f.write(np.concatenate((rgb[:,:,::-1],np.full((size,size,1),255,dtype='u1')),axis=2).tobytes())
with (a.parent.parent/'Content/Wardrobe/Loft.dws').open('wb') as f:
 f.write(b'RIG2');f.write(struct.pack('<i',len(packs)))
 for tex,items in packs.items():encode(f,tex,items)


