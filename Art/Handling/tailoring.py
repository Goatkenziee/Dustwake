"""Apply source mannequin hand skinning and a gathered weather collar to the
existing MakeHuman uniform. Keep the original reference pose and material set.
"""
from pathlib import Path
import sys
a0=Path(__file__).resolve().parent
a1=a0.parent/'Shift'
sys.path.insert(0,str(a1))
body=(a1/'rigger.py').read_text('utf-8-sig')
before,after=body.split("weights=[blend(bone('lowerarm'")
exec(before)
skin=np.load(a0/'fingers.npz')
assert len(v)==len(skin['weights'])
weights=[{name:float(amt) for name,amt in zip(skin['bones'],row) if amt>.0001}for row in skin['weights']]
d.mesh(v,v[:,1:]*.04,[[(i,i)for i in face] for face in f],[9]*len(f),weights)
band=after.split('# Padded')[1].split('\n',1)[1].split("d.save('Rigger')")[0]
exec(band)
def ring(rows,xyz,weight,colour,div,repeat):
 p=[];uv=[];joints=[];faces=[];mats=[]
 for j,t in enumerate(rows):
  for k in range(div+1):
   th=k*2*pi/div
   x,y,z=xyz(th,t)
   p.append((x,y,z));joints.append(weight(x,y,z,t));uv.append((k/div*repeat,t*.63))
   if j>0 and k>0:
    h=len(p)-1
    faces.append([(i,i) for i in [h-div-2,h-1,h,h-div-1]])
    mats.append(colour(th,t))
 d.mesh(p,uv,faces,mats,joints)
def neck(th,t):
 # An asymmetric folded tube follows the neckline, with a dropped front
 # and a doubled lip that disappears inside the bottom of the mask.
 bias=sin(th*.0+t*5*pi+1.18*sin(th*2.0)+.83*cos(th-2.4*t))
 tuck=.47*sin(th*9-.3+1.34*t)*sin(t*pi)+.29*cos(th*15+3.8*t)
 radius=np.interp(t,[0,.12,.39,.57,.76,.89,.96,1.],[15,16.3,13.7,12.82,11.72,11.08,9.56,6.24])
 r=radius+(.79*bias+tuck)*sin(pi*t)**.64
 x=1.043*r*cos(th)+.8*sin(t*5.5)
 y=(.947-.067*cos(th-1))*r*sin(th)-.57+.86*t
 z=141.+21*t-4.6*max(0,sin(th))**3*(1-t)+1.05*cos(th*2+t*4.2)+.8*sin(th+1.5)+.5*tuck
 return x,y,z
def bind(x,y,z,t):
 w=blend(bone('spine_05'),bone('neck_01'),smooth(.19,.66,t))
 return blend(w,bone('neck_02'),smooth(.65,1,t))
ring(np.linspace(0,1,26),neck,bind,lambda th,t:7 if .82<t<.89 else 1 if t>.43 else 9,52,.91)
d.save('RiggerFit')

