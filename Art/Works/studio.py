"""Pack PBR maps into the editable Blender scene. Run after tools.py.
This operation only affects the working scene. Unreal reads the game archives.
"""
from pathlib import Path
import bpy
from mathutils import Vector
a=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(a/'Works.blend'))
def image(name,linear):
 im=bpy.data.images.load(str(a/(name+'.png')),check_existing=True)
 if linear:im.colorspace_settings.name='Non-Color'
 return im
normal=image('EnamelNormal',True)
mra=image('EnamelMRA',True)
for mat in bpy.data.materials:
 if not mat.use_nodes:continue
 nt=mat.node_tree;shader=nt.nodes.get('Principled BSDF')
 if not shader:continue
 shader.location=(420,270);nt.nodes['Material Output'].location=(800,270)
 if mat.name=='Light':
  shader.inputs['Emission Color'].default_value=(1,.18,.035,1)
  shader.inputs['Emission Strength'].default_value=2.4
  continue
 tex=next((n for n in nt.nodes if n.type=='TEX_IMAGE'),None)
 if not tex:continue
 tex.location=(-270,620)
 def node(t,x,y,label):
  n=nt.nodes.new(t);n.location=(x,y);n.label=label;return n
 def link(u,s,v,t):nt.links.new(u.outputs[s],v.inputs[t])
 maps=node('ShaderNodeTexImage',-540,255,'Metal / roughness / occlusion')
 maps.image=mra
 unpack=node('ShaderNodeSeparateColor',-174,255,'Red is metallic, green is roughness')
 link(maps,0,unpack,0)
 link(unpack,0,shader,'Metallic');link(unpack,1,shader,'Roughness')
 bump=node('ShaderNodeTexImage',-995,-180,'DirectX tangent normals');bump.image=normal
 channels=node('ShaderNodeSeparateColor',-657,-180,'Separate RGB')
 reverse=node('ShaderNodeMath',-425,-275,'Reverse Y in Blender')
 reverse.operation='SUBTRACT';reverse.inputs[0].default_value=1.
 merge=node('ShaderNodeCombineColor',-180,-180,'OpenGL')
 nm=node('ShaderNodeNormalMap',95,-187,'Tangent space')
 link(bump,0,channels,0)
 link(channels,0,merge,0);link(channels,1,reverse,1);link(reverse,0,merge,1);link(channels,2,merge,2)
 link(merge,0,nm,'Color');link(nm,0,shader,'Normal')
scene=bpy.context.scene
scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
for old,name in [('Ember','Cinder C7'),('Peal','Knell K9'),('Glass','Vespers V8'),('Animal','TIMMY II • feed guard'),('SignalCap','Courier • signal cap')]:
 ob=bpy.data.objects.get(old) or next(g for g in scene.objects if g.data.name==old)
 ob.name=name
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type!='VIEW_3D':continue
  s=area.spaces.active
  s.region_3d.view_location=(30,80,0)
  s.region_3d.view_distance=225
  s.region_3d.view_rotation=Vector((-.4,1.,-.63)).to_track_quat('-Z','Y')
  s.clip_end=9000;s.shading.color_type='TEXTURE'
bpy.ops.file.pack_all()
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(a/'Works.blend'))
bpy.ops.wm.open_mainfile(filepath=str(a/'Works.blend'))
assert len(bpy.context.scene.objects)==5
assert all(any(i.packed_file and k in i.name for i in bpy.data.images)for k in ['EnamelColor','EnamelNormal','EnamelMRA'])
print('Five editable models, three maps packed')
