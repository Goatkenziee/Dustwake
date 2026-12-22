from forms import *
import struct
class Drape:
 def __init__(self):
  self.joints=[];self.verts=[];self.tris=[]
 def point(self,v,n,t,uv,weights):
  joints=[];vals=[]
  for name,val in sorted(weights.items(),key=lambda item:-item[1])[:4]:
   if val<=.001:continue
   if name not in self.joints:self.joints.append(name)
   joints.append(self.joints.index(name));vals.append(val)
  q=np.rint(np.pad(vals,(0,4-len(vals)))*255/sum(vals)).astype(int)
  q[0]+=255-sum(q)
  self.verts.append(struct.pack('<11f8B',*v,*n,*t,*uv,*joints,*([0]*(4-len(vals))),*q))
  return len(self.verts)-1
 def tri(self,abc,mat):
  self.tris.append(struct.pack('<4i',*abc,mat))
 def mesh(self,p,uv,faces,mats,bones):
  p=np.array(p,float);uv=np.array(uv,float)
  triangles=[([f[0],f[i],f[i+1]],m)for f,m in zip(faces,mats)for i in range(1,len(f)-1)]
  idx=np.array([[v for v,t in f]for f,m in triangles]);tex=np.array([[t for v,t in f]for f,m in triangles])
  a,b,c=p[idx].transpose(1,0,2)
  u,v,r=uv[tex].transpose(1,0,2)
  normal=np.cross(c-a,b-a)
  tan=(b-a)*(r-u)[:,1:2]-(c-a)*(v-u)[:,1:2]
  tan*=np.sign(((v-u)[:,0]*(r-u)[:,1]-(r-u)[:,0]*(v-u)[:,1]))[:,None]
  def avg(V):
   s=np.zeros_like(p)
   for x in range(3):np.add.at(s,idx[:,x],V)
   return s
  def unit(X):return X/np.maximum(np.linalg.norm(X,axis=1,keepdims=True),1e-12)
  N=unit(avg(normal));T=avg(tan)
  null=np.linalg.norm(N,axis=1)<.1;N[null]=[0,0,1]
  T=unit(T-N*(T*N).sum(1,keepdims=True));null=np.linalg.norm(T,axis=1)<.1
  T[null]=unit(np.cross(N[null],np.eye(3)[np.argmin(abs(N[null]),axis=1)]))
  mapping={}
  for f,m in triangles:
   tri=[]
   for k in f:
    i,j=k
    if k not in mapping:mapping[k]=self.point(p[i],N[i],T[i],uv[j],bones[i])
    tri.append(mapping[k])
   if len(set(tri))==3:self.tri(tri,m)
 def save(self,name):
  out=w.parent.parent/'Content'/'Wardrobe'
  out.mkdir(exist_ok=True,parents=True)
  print(name,len(self.joints),len(self.verts),len(self.tris))
  assert 0<len(self.verts)<=120000 and 0<len(self.tris)<=140000
  (out/(name+'.dwf')).write_bytes(struct.pack('<4siii',b'DWF9',len(self.joints),len(self.verts),len(self.tris))+b''.join(struct.pack('<32s',j.encode())for j in self.joints)+b''.join(self.verts)+b''.join(self.tris))
