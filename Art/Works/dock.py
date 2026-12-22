"""Assemble the machine shop spill and relief line through the existing Intake archive writer."""
from pathlib import Path
import sys,json,numpy as np
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'Shoulder'))
import loftgeom as geo
recipe=(here.parent/'Shoulder/loftpack.py').read_text('utf-8-sig')
before,after=recipe.split("def unit(v):")
# Preserve the original structural scene. Omit tiny duplicate fasteners on the
# transformers. The full modules remain in the original licensed glTF.
pieces=json.loads((geo.a/'modular_electricity_poles/modular_electricity_poles.gltf').read_bytes())
pole_ids=[i for i in range(76,103) if not any(s in pieces['nodes'][i]['name']for s in ('bolt_small','ring_small','nail','nut'))]
exec(before.replace('range(76,103)','pole_ids'))
# Brick service bays back the worker path at the western perimeter.
for yc in [-1510, 925]:
 for j in range(8):
  ox=-11362
  oy=yc+1060-j*300
  put(fac,[103,22] if j%3==0 else [118,16],(ox,oy,306),-90,(1.,1.,1.03),(0 if j%3==0 else -1200,0,400))
  put(fac,[80],(ox,oy,596),-90,(1,1,1),(-2000,0,600))
  if j%2==0:put(fac,[135,181],(ox,oy,0),-90,(1,1,1.02),(-1600,0,0))
# Switch the GLTF resolver only for these modules. Source units are metres.
geo.a=here
# Keep the moving aisle clear. Group small props beside solid cover.
def setpiece(k,p,r,s=1,idx=None,o=(0,0,0)):
 put(k,idx,p,r,(s,s,s),o)
setpiece('old_military_crate',(-9816,467,1),-47,1.09,range(5,10),(50,0,0))
setpiece('old_military_crate',(-7515,-457,1),-165,1.12,range(5),(-50,0,0))
setpiece('hand_truck',(-8848,-370,0),-68,1.07)
setpiece('industrial_pastic_container',(-8771,-338,1),11,1.15)
setpiece('industrial_pastic_container',(-9840,-438,1),47,1.13)
setpiece('industrial_pastic_container',(-7180,655,1),-37,1.15)
for x,y,yaw,s in [(-8800,-457,-8,1.57),(-8866,-511,22,1.07),(-9690,555,-26,1.2),(-7798,893,-93,1.32),(-7415,-501,26,1.37)]:
 setpiece('wooden_crate_01',(x,y,1),yaw,s)
for X,Y,Z,yaw in [(-9060,662,1,42),(-9106,639,1,15),(-9077,650,16,29),(-9092,699,1,-55),(-9052,720,1,8),(-8661,-365,1,5),(-8611,-362,1,-7),(-8636,-362,15,6),(-8249,-371,1,15),(-8200,-365,1,-7)]:
 setpiece('cement_bag',(X,Y,Z),yaw)
# Transform the toolbox children from the open lid pivot into parent space.
orig=geo.mesh
def hinged(k,idx):
 if k!='metal_toolbox':yield from orig(k,idx);return
 d=json.loads((here/k/(k+'.gltf')).read_bytes())
 parent=d['nodes'][5]
 x,y,z,w=parent['rotation']
 rot=np.array([[1,0,0],[0,1-2*x*x,2*x*w],[0,-2*x*w,1-2*x*x]])
 # Do not mutate the source. Evaluate the lid via the original affine transform.
 for i,tex,v,n,u,tri in orig(k,[0,1,2,3,4]):
  if i>=2:v=v@rot.T+np.array(parent['translation'])[[0,2,1]]*100;n=n@rot.T
  yield i,tex,v,n,u,tri
 # The open lid has child nodes in glTF. Read its primitive without flattening
 # the child transforms a second time.
 for v in nochildren(k,[5]):yield v
ns={'np':np,'json':json,'a':here}
exec(('def mesh('+ (here.parent/'Shoulder/loftgeom.py').read_text('utf-8-sig').split('def mesh(')[1].split("cr='overhead_crane'")[0]).replace("not o.get('children')and ",""),ns)
nochildren=ns['mesh']
mesh=hinged
setpiece('metal_toolbox',(-8800,-457,54),-38,1.28)
setpiece('metal_toolbox',(-9710,472,1),-32,1.5)
pipe='modular_industrial_pipes_01'
# Feed from the exchange into the substation and drop through the overhead gantry legs.
for x,y,yaw in [(-7410,1212,0),(-7060,-1195,180),(-10170,918,-84),(-9630,-1234,104)]:
 for i in range(2):
  X=x+np.cos(np.radians(yaw))*i*63
  Y=y+np.sin(np.radians(yaw))*i*63
  setpiece(pipe,(X,Y,-1),yaw,2.32,[1],(-60.2,-2.7,-100.2))
  setpiece(pipe,(X,Y,447),yaw,2.30,[4],(40.,-2.7,0.))
  setpiece(pipe,(X,Y,111+i*127),yaw,2.36,[6],(-27,-2.7,-72.))
# Deliver the archive with mip levels, reducing the smaller props to 256.
after='def unit(v):'+after
after=after.replace("else 512","else (256 if tex.parent.parent.parent==here and not 'pipes' in tex.stem else 512)").replace("Loft.dws","Depot.dws")
exec(after)

