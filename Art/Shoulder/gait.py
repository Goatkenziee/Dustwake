import numpy as np,re
from pathlib import Path
a=Path(__file__).resolve().parent
def rot(axis,t):
 i='xyz'.index(axis)
 r=np.eye(3);s=np.sin(np.radians(t));c=np.cos(np.radians(t))
 r[(i+1)%3,(i+1)%3]=r[(i+2)%3,(i+2)%3]=c
 r[(i+1)%3,(i+2)%3]=-s;r[(i+2)%3,(i+1)%3]=s
 return r
def xyz(angles,order='xyz'):
 r=np.eye(3)
 for t,k in zip(angles,order):r=rot(k,t)@r
 return r
s=(a/'09.asf').read_text()
bones,tree=s.split(':hierarchy'); info={}
for part in bones.split(':bonedata')[1].split('begin')[1:]:
 b={j.split()[0]:j.split()[1:] for j in part.split('end')[0].splitlines() if j.strip()}
 info[b['name'][0]]=np.array(b['direction'],float),float(b['length'][0]),xyz(np.array(b['axis'][:3],float)),[v[-1] for v in b.get('dof',[])]
pairs=[(row.split()[0],kid) for row in tree.splitlines() if row.strip() for kid in row.split()[1:]]
def read(k):
 frames=[]
 for l in (a/f'09_{k:02}.amc').read_text().splitlines():
  if not l or l[0] in '#:':continue
  if l.strip().isdigit():frames.append({});continue
  key,*values=l.split();frames[-1][key]=np.array(values,float)
 seq=[]
 for f in frames:
  pos={'root':f['root'][:3]*2.54/.45};q={'root':xyz(f['root'][3:])}
  for par,n in pairs:
   vec,length,cs,order=info[n]
   q[n]=q[par]@cs@xyz(f.get(n,[]),order)@cs.T
   pos[n]=pos[par]+q[n]@vec*length*2.54/.45
  seq.append((pos,q))
 return seq
if __name__=='__main__':
 seq=read(8)
 for i,(p,q) in enumerate(seq):
  if i%4==0:print(i, np.rint([p['root'][2],p['root'][1],*[v for k in ['l','r']for v in [p[k+'foot'][1],p[k+'toes'][1],p[k+'tibia'][2]-p['root'][2]]]]).astype(int))

