from pathlib import Path
import struct,numpy as np
src=Path(__file__).resolve().parents[2]/'Content/Wardrobe'
blob=(src/'Timmy.dwf').read_bytes()
magic,j,v,f=struct.unpack_from('<4I',blob)
ofs=16+32*j
raw=np.frombuffer(blob,'u1',offset=ofs,count=v*52).reshape(-1,52)
pos=raw.view('<f4')[:,:3]
tri=np.frombuffer(blob,'<i4',offset=ofs+52*v).reshape(-1,4)
# Recover each watertight island across UV and hard-edge seams.
parent=list(range(v))
def find(x):
 while parent[x]!=x:parent[x]=parent[parent[x]];x=parent[x]
 return x
by={}
for i,p in enumerate(pos.round(4)):
 k=tuple(p)
 parent[i]=by.setdefault(k,i)
for a,b,c,k in tri:
 root=find(a);parent[find(b)]=root;parent[find(c)]=root
islands={}
for i in range(v):islands.setdefault(find(i),[]).append(i)
mov=np.zeros(v,bool)
for indices in islands.values():
 p=pos[indices]
 low,high=p.min(0),p.max(0)
 x,y,z=(low+high)*.5
 if -2.8<x<10.5 and y< -6.38 and 1<z<5.9 and low[1]>-9.9 and high[0]<11.25:mov[indices]=True
sel=mov[tri[:,0]]
assert sel[tri[:,3]==11].all() and all(sel==mov[tri[:,1]])
for name,choose in [('FluxClip',sel),('TimmyBody',~sel)]:
 data=tri[choose].copy()
 ids,local=np.unique(data[:,:3],return_inverse=True)
 data[:,:3]=local.reshape(-1,3)
 (src/(name+'.dwf')).write_bytes(struct.pack('<4I',magic,j,len(ids),len(data))+blob[16:ofs]+raw[ids].tobytes()+data.tobytes())
 print(name,len(ids),len(data),pos[ids].min(0),pos[ids].max(0),np.unique(data[:,3]))

