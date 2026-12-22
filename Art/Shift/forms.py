from pathlib import Path
import numpy as np
w=Path(__file__).resolve().parent
def take(n):
 f=next((w/'atelier').rglob(n+'.obj'))
 ls=f.read_text('utf8',errors='ignore').splitlines()
 arr=lambda s:np.array([l.split()[1:]for l in ls if l.startswith(s+' ')],float)
 v=arr('v');uv=arr('vt')[:,:2]
 faces=[[(int(x.split('/')[0])-1,int(x.split('/')[1])-1) for x in l.split()[1:]]for l in ls if l.startswith('f ')]
 groups=np.arange(len(v))
 for face in faces:
  a=face[0][0]
  while groups[a]!=a:a=groups[a]
  for b,t in face:
   while groups[b]!=b:b=groups[b]
   groups[b]=a
 for i in range(16):groups=groups[groups]
 order=sorted(set(groups),key=lambda k:-sum(groups==k))
 if __name__=='__main__':
  print(n,len(order))
  for j,k in enumerate(order[:15]):
   p=v[groups==k]
   print(j,len(p),p.min(0).round(2),p.max(0).round(2))
 return v,uv,faces,np.array([order.index(k)for k in groups])
if __name__=='__main__':
 for name in ['rescueteam_jacket_male','rescueteam_pants_male','shoes_biker_boots_male']:take(name)

