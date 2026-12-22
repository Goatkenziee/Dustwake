"""Switchyard range. Blender 4.3. Original carriers, sights and reel on the Relay grip reference."""
from pathlib import Path
import sys
src=Path(__file__).resolve().parent
old=src.parent/'Works'
sys.path.insert(0,str(old))
from fittings import *
exec((old/'tools.py').read_text('utf-8-sig').split('frame(0,4)')[0].replace('14,3.23,8+k','6,3.23,15').replace('12+k,True','15,True'))

def well(m):
 # Keep the path open for the sprung loader and the animated WrenCell.
 for s in sides:
  plate([(14.7,-3),(25.3,-3),(25.7,-6.9),(20.1,-6.9),(19,-6.3),(14.6,-6.3)],3.58*s,.48,m)
  for j in range(3):case(18+j*2.05,3.87*s,-5.39,.84,.23,1.4,2)
  rivet(16,3.93*s,-4.42,1,.27)
  rivet(24,3.93*s,-4.42,1,.27)
# RUSH-9. Short, suspended nose, sliding side tracks and open race sight.
frame(0,4)
well(4)
band(37,0,2,16,3.13,0)
for i in range(7): band(31+1.6*i,0,2,.63,3.65,3)
pipes(41,56,0,2,2.85,2)
for j in (43,47,51):band(j,0,2,.62,3.08,1,0,24,2.7)
for s in sides:
 plate([(26,-2),(29,2),(39,3),(46,6),(46,3),(41,-1),(31,-3)],3.5*s,1.42,4)
 for j in range(4):rivet(31+j*3,4.29*s,.1+j*.75)
 case(34,3*s,6.7,21,1.57,1.1,0)
 for j in range(4):case(31+3.1*j,3*s,7.31,1.7,1.35,.22,6)
 conduit([(-1,4.22*s,1),(5,4.99*s,1),(9,5.24*s,2.4),(15,5.24*s,2.4),(18,4.85*s,1),(27,4.44*s,1)],.33,3)
 case(12,5.06*s,1.1,7.3,.63,2.05,2)
 for j in range(3):case(10+1.8*j,5.4*s,1,.67,.22,1.25,16)
case(8,0,9.54,12,7.15,1.72,2)
port(7,14.5,5.48,10.6,9.1,.78,4,2.55)
port(4.3,14.5,.56,10.74,9.23,.7,0,2.6)
port(9.74,14.5,.54,10.82,9.36,.69,1,2.6)
for s in sides:
 stud(7,s*4.59,12.4,1.33)
 case(3.98,s*4.99,14.5,.19,.32,1.31,16)
 case(3.91,s*1.6,10.31,.25,1.3,.31,16)
sightpin(28,8.6)
finish('Rush',0);new()

# OXIDE. Split long shroud with an underslung accumulator and brass ghost ring.
frame(2,7)
well(3)
band(44,0,2,28,3.45,0)
for i in range(10):band(33+i*2.25,0,2,.87,3.75,1)
case(43,0,6.25,29,6,2.21,7,.75)
pipes(56,78,0,2,2.34,0)
band(59,0,2,6.29,4.12,7,0,12)
for i in range(4):band(70+i*1.66,0,2,1,3.24,2,0,12,2.13)
band(46,0,-2.97,19,1.52,3)
for s in sides:
 plate([(23,2),(31,3),(35,-1),(49,-1),(57,3),(59,1),(54,-4),(32,-4)],3.8*s,.9,0)
 for i in range(6):rivet(32+i*4.3,4.33*s,-2.58)
 conduit([(4,4.3*s,1),(14,5.1*s,1),(21,5.2*s,2),(29,5.25*s,1),(36,5.1*s,-2),(54,4.6*s,-2)],.44,3)
 case(47,3*s,5.5,17,1.81,2.7,7)
 for j in range(6):case(40+j*2.7,3.93*s,5.5,1.59,.2,1.64,2)
case(10,0,9.2,21,7.42,1.6,0)
for x,r,l,m in [(1,5.73,3,2),(2.8,5.88,.68,3),(6,5.14,6,0),(11,5.61,4,7),(16,5.12,7,0),(21,5.73,5,2),(23,5.94,1,3)]:
 band(x,0,14.5,l,r,m,0,32,4.36)
for s in sides:
 stud(11,s*5.1,14.5,2.05)
 for z in (13,16):case(-.61,4.87*s,z,.15,.51,.19,16)
band(11,0,20.75,2.17,2.09,0,2)
band(11,0,21.92,.51,2.19,3,2)
sightpin(45,7.2)
finish('Oxide',47);new()

# Cable rig. Rolled waterproof upper, oxidised wire drum and offset battery.
case(1,0,0,13,31,40,2,5)
case(-4,0,1,8,29,35,0,4)
band(-2,0,17,32,5.25,4,1)
for s in sides:
 band(-2,s*11,17,2.7,5.54,2,1)
 band(-2,s*16,17,.48,4.94,0,1)
 case(-4.2,s*12,-2.5,10,5.9,27,2,1.9)
 case(-9.5,s*12,-2,.83,3.3,26,0,.65)
 case(-10,s*12,6.2,1.39,4.1,4.7,1,.7)
 case(-10.81,s*12,6.1,.45,2.9,2.97,2)
 case(-10.92,s*12,6.1,.42,1.41,2.79,3)
 conduit([(-8.8,s*12,10),(-8,s*11,17),(-5,s*11,21),(2,s*11,22.8),(11,s*13,20),(14,s*15,15)],1.22,2)
 for z in (-12,-9,-6,-3,0):case(-10.11,s*12,z,.6,3.44,.88,4)
 rivet(-10.33,s*12,-14.4,0,.51)
band(-8,0,1,3,11.6,0)
for k in range(8):
 r=4.5+.78*k
 band(-10,0,1,3.3,r,3 if k%3==1 else 5,0,40,r-.73)
band(-11.6,0,1,.8,11.4,1,0,36,10.35)
band(-11.9,0,1,1.5,5.25,0)
band(-12.9,0,1,.88,4.1,4,0,12)
for j in range(5):
 t=2*pi*j/5
 conduit([(-12.6,q*cos(t),1+q*sin(t))for q in (4.85,8,10.85)],.92,0)
 rivet(-13.55,8*cos(t),1+8*sin(t),0,.42)
plaque(-13.4,0,1,5.8,3.11,15,True)
case(-8.4,0,-14.6,6.4,18,6.9,4,1.14)
case(-11.85,0,-14.6,1,15,5.1,2,.75)
for i in range(9):case(-12.5,-5.6+i*1.37,-14.6,.59,.68,2.6,16 if i<3 else 0)
band(-2,-17,-3,21,3.9,0,2)
for z in (-11,4,6):band(-2,-17,z,1.7,4.1,3,2)
conduit([(-2,-17,7),(-3,-17,10),(-6,-15,11),(-10,-14,11),(-11,-6,9)],.62,3)
case(-2,17,-4,9,6.2,22,2,1.25)
band(-2,17,7,3,2.3,3,2)
band(-2,17,17,22,.48,2,2)
band(-2,17,28,2,.6,5,2)
finish('Spool',102)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(src/'Switchyard.blend'))
