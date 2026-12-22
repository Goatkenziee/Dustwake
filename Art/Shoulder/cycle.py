from gait import *
# CMU 09, two complete cycles. Fit the longitudinal axis to the recorded trajectory.
# Store component orientation deltas in mannequin mesh space. Leave the rifle IK chain alone.
def bake(number,start,span,sprint):
 s=read(number)
 hip=np.array([p['root']for p,q in s])
 x,z=np.polyfit(np.arange(len(s)),hip[:,[0,2]],1)[0]
 basis=np.eye(3)[[0,2,1]]@rot('y',-np.degrees(np.arctan2(x,z)))
 hip=(hip-hip.mean(0))@basis.T
 hip[:,1]=0
 def raw(i):
  p,q=s[i]
  v=hip[i]*[.80,0,.78]+[0,-3.8,94.]
  keys=['root','lowerback','upperback','thorax','lowerneck','head']+['']*16
  qq=[basis@q.get(j,np.eye(3))@basis.T for j in keys]
  for k,side in enumerate('lr'):
   j=10+k*8
   for l,name in enumerate(['femur','tibia','foot','toes']):
    # Remove the source's twenty-degree A stance, match metatarsal pitch.
    correction=rot('z',20 if not k else -20)if l<2 else rot('z',20 if not k else -20)@rot('x',-16) if l==2 else np.eye(3)
    qq[j+l]=basis@q[side+name]@correction@basis.T
    if l==3:qq[j+l]=.20*qq[j+l]+.8*qq[j+2]
  return np.r_[v,np.array(qq).flatten()]
 def frame(t):
  i=int(t)
  return raw(i)+(raw(i+1)-raw(i))*(t-i)
 out=[]
 for j in range(49):
  phase=(j/48)%1
  # Compress the ground-loaded part of the stride as the sprint speed rises.
  u=phase+(.034 if sprint else .012)*np.sin(4*np.pi*(phase-.133))
  t=start+u*span
  y=frame(t)
  if t>start+span-12:
   a=(t-start-span+12)/12
   y=y+(frame(t-span)-y)*(a*a*(3-2*a))
  result=list(y[:3]*10)
  for m in y[3:].reshape(22,3,3):
   left,_,right=np.linalg.svd(m);m=left@right
   assert np.linalg.det(m)>.99
   w=np.sqrt(1+np.trace(m))*.5
   assert w>.05
   x,y1,z=(m[2,1]-m[1,2])/(4*w),(m[0,2]-m[2,0])/(4*w),(m[1,0]-m[0,1])/(4*w)
   result.extend(32000*np.array([x,y1,z,w]))
  out.append(np.rint(result).astype(int))
 assert (out[0]==out[-1]).all()
 print('take',number,'largest joint step',np.degrees(np.arccos(np.clip((np.array(out)[1:,3:].reshape(-1,4)*np.array(out)[:-1,3:].reshape(-1,4)).sum(1)/32000**2,-1,1))).max()*2)
 return '{\n'+',\n'.join('{'+','.join(map(str,row))+'}'for row in out)+'\n};\n'
home=(a.parent/'Dustwake'if a.name=='Production'else a.parent.parent)
dst=home/'Source/Dustwake/IntakeGait.inl'
dst.write_text('// CMU Graphics Lab, subject 09. Retargeted by Art/Shoulder/cycle.py.\n#pragma once\nnamespace IntakeGait {\nstatic constexpr int16 Jog[49][91]='+bake(8,32,90,False)+'static constexpr int16 Fast[49][91]='+bake(9,38,88,True)+'}\n')


