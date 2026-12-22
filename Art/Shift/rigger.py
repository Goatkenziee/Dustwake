from weave import *
from math import pi,cos,sin
def smooth(a,b,x):
 u=min(1,max(0,(x-a)/(b-a)))
 return u*u*(3-2*u)
def lerp(a,b,k):return a*(1-k)+b*k
def blend(a,b,k):return {joint:lerp(a.get(joint,0),b.get(joint,0),k)for joint in sorted(set(a)|set(b))}
def bone(name):return {name:1.}
def spine(h):
 nodes=[(98,'pelvis'),(103,'spine_01'),(110,'spine_02'),(117,'spine_03'),(130,'spine_04'),(144,'spine_05')]
 for (l,a),(r,b) in zip(nodes,nodes[1:]):
  if h<=r:return blend(bone(a),bone(b),smooth(l,r,h))
 return bone('spine_05')
def sew(data,name,k):
 v,uv,faces,groups=take(name)
 pos=[];weights=[];mats=[]
 for i,(x,y,z) in enumerate(v):
  side=1 if x>0 else -1
  suffix='_l' if side>0 else '_r'
  limb=lambda n:bone(n+suffix)
  a=abs(x)
  if k==0:
   h=90.5+y*9.36;forward=z*9.65;u=x*9
   t=smooth(3.3,5.8,y);arm=smooth(lerp(2.3,1.48,t),lerp(2.94,2.64,t),a)*(1-smooth(6.1,6.9,y))
   if y<2.32 and a<3:arm=0
   w=spine(h)
   if arm>0:
    xs=[1.2,2.45,3.9,5.62,6.8]
    def prof(*d):return float(np.interp(y,xs,d))
    u=lerp(u,side*(a*9.5+prof(2,2,.9,1,0)),arm)
    forward=lerp(forward,z*9.6+prof(-1,-2.4,-5.7,-3.9,-.8),arm)
    h=lerp(h,h+prof(-5,-6,-6,-3,0),arm)
    sleeve=blend(limb('lowerarm'),limb('upperarm'),smooth(3.48,4.44,y))
    sleeve=blend(sleeve,limb('clavicle'),smooth(5.71,6.74,y)*smooth(3.5,1.6,a))
    w=blend(w,sleeve,arm)
  elif k==1:
   h=(y+8.4)*11.17;v0=smooth(41,26,h)
   u=lerp(x*9.1-side*2.85*smooth(0,5,-y),side*14+(x-side*1.85)*6.4,v0)
   forward=lerp(z*10,z*6-1,v0)
   w=blend(limb('calf'),limb('thigh'),smooth(42,59,h))
   w=blend(w,bone('pelvis'),max(smooth(83,101,h),smooth(.95,0,a)*smooth(69,86,h)))
  else:
   h=(y+8.43)*10.4;u=side*14+(x-side*1.85)*10.5;forward=10*z-3
   w=blend(limb('foot'),limb('calf'),smooth(10,23,h))
  pos.append((u,forward,h));weights.append(w)
 for face in faces:
  g=groups[face[0][0]]
  x,y,z=v[[i for i,t in face]].mean(0);a=abs(x)
  if k==0:
   mat=0
   if g==0:
    if y>5.76 or y<.03 or (a>3 and y<2.28):mat=1
    if 5.24<y<5.43 or (a>3.15 and 2.78<y<3):mat=2
    if a<.115 and z>1:mat=9
    if a>3 and y<2.11:mat=9
   elif g<=12:mat=8
   elif g in (13,14,16,18):mat=11
   elif g in (15,17):mat=3
   else:mat=1 if g<36 else 8
  elif k==1:mat=5 if g>0 or (-4.16<y<-2.72 and z>.4)else 4
  else:mat=6 if g<2 and y>-8.07 else 8 if 2<=g<10 else 9
  mats.append(mat)
 uv[:,1]=1-uv[:,1]
 data.mesh(pos,uv,faces,mats,weights)
d=Drape()
for k,n in enumerate(['rescueteam_jacket_male','rescueteam_pants_male','shoes_biker_boots_male']):sew(d,n,k)
a=np.load(w/'gaunt.npz');v,f=a['v'],a['f']
idx,f=np.unique(f,return_inverse=True);v=v[idx];f=f.reshape(-1,3)
weights=[blend(bone('lowerarm'+('_l' if x>0 else '_r')),bone('hand'+('_l' if x>0 else '_r')),smooth(110,103,z))for x,y,z in v]
d.mesh(v,v[:,1:]*.04,[[(i,i)for i in face] for face in f],[9]*len(f),weights)
# Padded shoulder yokes, continuous from the tool harness around to the waist.
for side in [-1,1]:
 p=[];uv=[];weights=[];faces=[];mats=[]
 nodes=[(12,-11,102),(13,-14,118),(15,-14,137),(15,-10,146),(14,-6,151),(13,-1,153),(13,5,151),(13,10,148),(12,15,141),(12,17,133),(13,16,122),(16,13,109),(19,8,101)]
 for j,(x,y,z) in enumerate(nodes):
  a,b=nodes[max(0,j-1)],nodes[min(len(nodes)-1,j+1)]
  dy=b[1]-a[1];dz=b[2]-a[2];r=np.hypot(dy,dz)
  for i in range(12):
   angle=2*pi*i/12;u=cos(angle);t=sin(angle)
   p.append((x*side+3.25*np.sign(u)*abs(u)**.45,y-dz*t*1.32/r,z+dy*t*1.32/r))
   uv.append((i/12,j/12));weights.append(spine(z))
   if j:
    k=12*j+i;n=12*j+(i+1)%12
    faces.append([(q,q)for q in [k-12,k,n,n-12]]);mats.append(8 if j==9 else 7 if i in (0,5,6,11) else 9)
 d.mesh(p,uv,faces,mats,weights)
d.save('Rigger')
