"""The Borrowed. Authored in cm. Blender 4.3. X faces forward."""
from pathlib import Path
import sys,inspect
dst=Path(__file__).resolve().parent
sys.path.insert(0,str(dst.parent/'Works'))
import fittings as ft
from fittings import *
# Preserve a third slot for the living cortex and insulated nerve bundles.
exec(inspect.getsource(ft.finish).replace("def finish","def emit").replace("int(tr.material_index==16)","(2 if tr.material_index==7 else int(tr.material_index==16))"),ft.__dict__)
def finish(name,y):ft.emit(name,y);new()
def domed(rows,m,n=24,lobes=0):
 # vertical sections x,y,z,depth,half-span,flattening
 shell([[(x+d*math.copysign(abs(cos(a))**k,cos(a))*(1+lobes*cos(5*a+z)),y+w*math.copysign(abs(sin(a))**k,sin(a)),z) for a in (2*pi*i/n for i in range(n))] for x,y,z,d,w,k in rows],m,False,False)
def tube(pts,r,m,n=8):
 # cubic soft corners on swept cable
 for j in range(2):pts=[pts[0]]+[tuple(u*(1-t)+w*t for u,w in zip(a,b)) for a,b in zip(pts,pts[1:])for t in (.25,.75)]+[pts[-1]]
 conduit(pts,r,m,n)
def loop(x,y,z,rx,ry,r,m):
 conduit([(x+rx*cos(i*pi/20),y+ry*sin(i*pi/20),z)for i in range(41)],r,m)
# Occipital carrier, ceramic jaw and undercut nasal bridge.
domed([(-1,0,-9,6,6,.88),(-1,0,-5,9,8,.82),(-1,0,2,10,9,.92),(-1,0,6.4,10.5,9.6,.91),(-1,0,8,10,9,.95)],2)
domed([(8,0,-7,3,3.65,.56),(7,0,-4.5,4.88,5,.7),(6,0,1.2,5.15,7.9,.8),(5.5,0,4.8,5.4,8.1,.78),(5,0,6.3,4.4,7.55,.89)],6)
domed([(10.6,0,-4,1,2.9,.49),(11.5,0,-2,1.5,3.81,.66),(11,0,1,1.3,3,.62),(10.93,0,4,1.17,2.51,.57)],0)
for j in range(5):case(12.87-.09*j,0,-2.35+.98*j,.44,5.5-j*.45,.47,2)
# Exposed living tissue. Independent paired hemispheres with branching sulci.
for side in (-1,1):
 domed([(-1,side*4.55,6,8.6,3.6,1),(-1,side*4.7,9.3,9.37,4.41,.98),(-1,side*4.54,12,8.85,4.15,.95),(-1,side*4.23,14.5,7.7,3.6,1),(-1,side*3.45,16.6,5,2.93,1),(-1,side*3.1,17.75,2.3,1.43,1)],7,28,.039)
 for j in range(10):
  x=(j-4.5)/5.1;h=math.sqrt(1-x*x)
  pts=[]
  for i in range(14):
   t=i/13;u=t*pi*.95
   px=-1+9.45*x+.63*sin(13*t+j*1.7+side)+.26*cos(j+22*t)
   y=side*(4.8-h*4.02*cos(u)+.18*sin(j+18*t))
   z=8.38+h*(8.66*sin(u)+1.15*cos(u))+.26*cos(j+15*t)
   pts.append((px,y,z))
  conduit(pts,.90 if j%3 else .97,7,8)
 for j in range(3):
  tube([(-10,side*2,8+j*1.6),(-6,side*8.67,8+j*1.87),(0,side*9.6,9+j*1.79),(5,side*8.48,8.6+j*1.95),(9.27,side*5,9+j*1.22),(9.15,side*.71,9+j*1.9)],.74,7)
 for j in range(2):
  tube([(9,side*(1+j*3),8),(9.55,side*(3+j*2),11),(7,side*6,13+j),(.1,side*6,17),(0,side*5,17.44)],.16,3)
 # Sunken lateral eye, one continuous brow, suspension bridge through the cheek.
 case(10.21,side*4.96,3.99,3.1,6.56,3.7,2,1.07)
 case(11.79,side*4.96,4.05,.36,5.64,1.11,0,.51)
 case(12.08,side*4.23,4.15,.19,3.94,.49,16,.12)
 band(12,side*6.8,4.12,.62,.64,3,0,14)
 band(12.4,side*6.8,4.12,.18,.37,16,0,14)
 plate([(1,5),(3,6.8),(10.5,6.8),(12.33,5.71),(8,5),(4,0),(6,-2),(9,1),(11.9,1.75),(9,-2),(3,-5),(0,1)],side*7.12,2.1,6)
 for j,(r,m) in enumerate([(4.57,0),(3.87,3),(3.29,2),(2.34,1),(1.49,0)]):
  band(-.36,side*(9.16+.44*j),1.3,.83,r,m,1,20)
 for t in range(6):rivet(-.36+3.46*cos(pi*t/3),side*10.42,1.3+3.46*sin(pi*t/3),1,.29)
 tube([(8.35,side*4.18,-4.38),(5.76,side*8.43,-6),(1,side*11,-4),(-4,side*10,-2),(-9,side*6,4)],.67,3)
 plate([(-9,0),(-10.47,3),(-9.5,8.1),(-8,13),(-6,12),(-5,4),(-4,-3)],side*6.7,2.2,0)
 band(-8,side*6.5,10,3.5,1.37,3,2)
 tube([(-9,side*6,9),(-8,side*6.8,14),(-6,side*5.35,16.5)],.42,1)
loop(-.3,0,6.8,11.95,10,.88,0)
loop(-.3,0,7.8,11.8,9.91,.27,3)
case(-11.4,0,3,3.4,7.14,11.6,0,1.55)
for j in range(4):case(-13.22,0,2+j*1.42,.26,4.97,.47,16)
finish('Borrowed',0)
# Spinal clamp, chest life-support stack, paired oxygen lines.
# Origin spine_04 approximately 122 cm above ground.
case(-12,0,12,11,29,38,2,4.4)
case(-18,0,14,4,12,40,0,2)
for i in range(10):
 case(-20,0,30-i*3.73,3,14+sin(i)*1.3,2.84,6 if i<6 else 1,1.12)
 case(-21.73,0,30-i*3.73,.68,3,.81,16)
for side in (-1,1):
 band(-15,side*11,23,37,4.73,0,2)
 band(-15,side*11,41,5.13,4.1,6,2)
 for z in (8,11,28,31,36,43):band(-15,side*11,z,1.21,4.98,3,2)
 tube([(-15,side*11,43),(-11,side*14,48),(-4,side*15,47),(3,side*15,38),(10,side*16,28),(15,side*11,22),(19,side*8,16)],1.57,0)
 tube([(-15,side*12,42),(-11,side*17,46),(-4,side*17,45),(3,side*17,35),(10,side*18,28),(15,side*12,21),(21,side*8,15)],.52,3)
 tube([(-14,side*11,-1),(-6,side*18,-3),(9,side*16,0),(18,side*9,2)],1.87,2)
 for j in range(4):
  z=22-j*5.6
  tube([(1,side*17,z+2),(10,side*16,z+1),(16,side*12,z),(18,side*5,z-2)],2.37,6,10)
  tube([(2,side*17,z+1),(11,side*16,z),(16,side*12,z-1.2),(18,side*6,z-2.7)],.56,3)
 case(11,side*13,26,13,9,6,6,2.41)
 rivet(17.64,side*13,26,0,1.1)
case(15,0,11,8,16,28,0,3.2)
band(20,0,15,6,7.45,2)
for i,r in enumerate((6.86,5.5,4.68,2.96)):
 band(23+i*.47,0,15,1,r,[3,1,0,16][i])
for j in range(3):case(19.3,0,1+j*2.1,1.38,7.3,1,6)
finish('Yoke',56)
# Paired induction rod worn across the right wrist
case(1,0,0,28,10,13,2,2)
plate([(-12,4),(-7,8),(13,8),(19,3),(17,-5),(-8,-4)],0,11,6)
for side in (-1,1):
 for i in range(6):case(-5+2.45*i,side*5.6,1,1.61,1.19,7,0)
 conduit([(-12,side*5.2,2),(-8,side*6,5.6),(7,side*6,5.6),(15,side*4,3)],.72,3)
for z in (-3,3):
 band(20,0,z,12,3.12,0)
 for i in range(3):band(17+3*i,0,z,1.2,3.42,3)
 band(26,0,z,2.4,3.04,1,0,16,2.24)
 band(26.2,0,z,.5,2.18,16)
finish('Split',97)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(dst/'Borrowed.blend'))
