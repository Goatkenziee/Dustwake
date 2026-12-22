"""Modular hard surface modelling for Dustwake. Blender 4.3, centimetres.
Local X follows the receiver. The moving latch, clip, bolt and hands are separate.
All silhouettes share the courier grip reference and the 14.5 cm sight line.
"""
import bpy,bmesh,struct,math,sys
from pathlib import Path
import numpy as np
from mathutils import Vector
from math import pi,sin,cos
root=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
out=root.parents[1]/'Content/Wardrobe'
mats=[]
for i,n in enumerate(['Parkerised','Abrasion','Rubber','Bronze','Petrol','Saffron','Bone','Oxblood','Cinder','Knell','Vespers','Animal','C7','K9','V8','Relay','Light']):
 mat=bpy.data.materials.new(n)
 mat.use_nodes=True;nt=mat.node_tree;bs=nt.nodes['Principled BSDF']
 if i!=16:
  tx=nt.nodes.new('ShaderNodeTexImage');tx.image=bpy.data.images.load(str(root/'EnamelColor.png'),check_existing=True)
  nt.links.new(tx.outputs['Color'],bs.inputs['Base Color'])
  bs.inputs['Metallic'].default_value=.51;bs.inputs['Roughness'].default_value=.47
 else:bs.inputs['Base Color'].default_value=(1.,.25,.08,1.)
 mats.append(mat)
def new():
 global v,f,ids,wear
 v=[];f=[];ids=[];wear=[]
def face(points,m):f.append(points);ids.append(m)
def shell(rings,m,closed=False,bevel=True):
 a=len(v);n=len(rings[0])
 for ring in rings:v.extend(ring)
 if not closed:
  face([a+i for i in range(n)][::-1],m);face([a+(len(rings)-1)*n+i for i in range(n)],m)
 for j in range(len(rings) if closed else len(rings)-1):
  for i in range(n):
   k=(i+1)%n;u=a+j*n;w=a+((j+1)%len(rings))*n
   face([u+i,u+k,w+k,w+i],m)
 wear.extend([bevel and m<8]*(len(v)-a))
def plate(profile,y,width,m):
 shell([[(x,p,z)for x,z in profile]for p in [y-width*.5,y+width*.5]],m)
def rect(y,z,w,h,cut=0):
 a,b=w/2,h/2;q=min(a*.79,b*.79,cut)
 return [(y+u,z+t)for u,t in ([(-a,-b+q),(-a+q,-b),(a-q,-b),(a,-b+q),(a,b-q),(a-q,b),(-a+q,b),(-a,b-q)] if q else [(-a,-b),(a,-b),(a,b),(-a,b)])]
def case(x,y,z,l,w,h,m,c=.26):
 shell([[(s,u,t)for u,t in rect(y,z,w,h,c)]for s in [x-l/2,x+l/2]],m)
def lathe(axis,coords,stages,m,num=24,loop=False,theta=0):
 def pt(x,q,t):
  r=list((q*cos(t)+coords[0],q*sin(t)+coords[1]));r.insert(axis,x);return r
 shell([[pt(x,q,i*2*pi/num+theta)for i in range(num)] for x,q in stages],m,loop,False)
def band(x,y,z,l,r,m,axis=0,num=24,through=0):
 xy=[x,y,z];a=xy.pop(axis)
 lo=a-l*.5;hi=a+l*.5;q=min(.094,l*.25,r*.2)
 stages=[(lo,r-q),(lo+q,r),(hi-q,r),(hi,r-q)]
 if through:stages.extend([(hi,through),(lo,through)])
 lathe(axis,xy,stages,m,num,bool(through),pi/num)
def port(x,z,l,w,h,wall,m,c):
 q=[(x-l/2,w,h),(x+l/2,w,h),(x+l/2,w-2*wall,h-2*wall),(x-l/2,w-2*wall,h-2*wall)]
 shell([[(a,y,t)for y,t in rect(0,z,b,d,c)]for a,b,d in q],m,True)
def rivet(x,y,z,axis=1,r=.36):
 band(x,y,z,.14,r,1,axis,12)
 a=[x,y,z];a[axis]+=(-1 if axis==0 or axis==1 and y<0 else 1)*.092
 band(*a,.068,.54*r,2,axis,6)
def plaque(x,y,z,w,h,m,back=False):
 if back:case(x,y,z,.064,w,h,m,0)
 else:case(x,y,z,w,.064,h,m,0)
def conduit(points,r,m,steps=8):
 rings=[]
 for j,p in enumerate(points):
  d=(Vector(points[min(j+1,len(points)-1)])-Vector(points[max(j-1,0)])).normalized()
  b=d.cross(Vector((0,1,0)) if abs(d.y)<.89 else Vector((0,0,1))).normalized();c=d.cross(b)
  rings.append([Vector(p)+r*(b*cos(i*2*pi/steps)+c*sin(i*2*pi/steps)) for i in range(steps)])
 shell(rings,m,False,False)
def finish(name,shift):
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(v,[],f);mesh.update()
 for m in mats:mesh.materials.append(m)
 for p,m in zip(mesh.polygons,ids):p.material_index=m
 bm=bmesh.new();bm.from_mesh(mesh);bm.normal_update()
 bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
 edges=[e for e in bm.edges if e.is_manifold and all(wear[p.index] for p in e.verts)and e.calc_face_angle(0)>.51 and e.calc_length()>.28]
 if edges:bmesh.ops.bevel(bm,geom=edges,offset=.075,segments=2,affect='EDGES',clamp_overlap=True,material=-1)
 bm.normal_update()
 for face0 in bm.faces:face0.smooth=True
 for e in bm.edges:e.smooth=e.calc_face_angle(0)<.68
 bm.to_mesh(mesh);bm.free();mesh.update()
 ob=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(ob);ob.location.y=shift
 uv=mesh.uv_layers.new(name='Trim')
 for p in mesh.polygons:
  n=p.normal;d=max(range(3),key=lambda k:abs(n[k]))
  def coord(t):
   x,y,z=mesh.vertices[mesh.loops[t].vertex_index].co
   return ((y if n.x<0 else -y,z) if d==0 else (-x if n.y<0 else x,z) if d==1 else (-x,y))
  m=p.material_index
  pairs=[coord(j)for j in p.loop_indices]
  u,v0=zip(*pairs);u0,u1=min(u),max(u);v1,v2=min(v0),max(v0)
  for j,(a,b) in zip(p.loop_indices,pairs):
   if m>=8:
    h=(a-u0)/max(u1-u0,.001);k=(b-v1)/max(v2-v1,.001)
   else:
    h=.5+(a-.5*(u1+u0))/max(14.,(u1-u0)*1.07)
    k=.5+(b-.5*(v2+v1))/max(14.,(v2-v1)*1.07)
   uv.data[j].uv=((m%4+.024+.952*h)/4,(3-(m%16)//4+.024+.952*k)/4)
 mesh.calc_loop_triangles()
 geo=[];idx=[];lookup={}
 for tr in mesh.loop_triangles:
  tri=[]
  for j in tr.loops:
   i=mesh.loops[j].vertex_index;p=mesh.vertices[i].co;n=mesh.corner_normals[j].vector
   u,w=uv.data[j].uv
   key=(i,tuple(n),u,w)
   if key not in lookup:
    b=Vector((0,1,0) if abs(n.x)>.79 else (1,0,0))
    t=(b-n*n.dot(b)).normalized()
    lookup[key]=len(geo)
    geo.append(struct.pack('<11f8B',*p,*n,*t,u,1-w,0,0,0,0,255,0,0,0))
   tri.append(lookup[key])
  if tr.area>.0000001:idx.append(struct.pack('<4i',*tri[::-1],int(tr.material_index==16)))
 assert len(geo)<=120000 and len(idx)<140000
 print(name,len(geo),len(idx),flush=True)
 (out/(name+'.dwf')).write_bytes(struct.pack('<4siii32s',b'DWF9',1,len(geo),len(idx),b'pelvis')+b''.join(geo)+b''.join(idx))
new()

