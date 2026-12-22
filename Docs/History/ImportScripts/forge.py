import unreal as u,json,re,traceback,os,shutil
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent
root=r/'Foundry'; maps=root/'Maps';maps.mkdir(exist_ok=True)
dest='/Game/Relay/Foundry'
A=u.EditorAssetLibrary
T=u.AssetToolsHelpers.get_asset_tools()
M=u.MaterialEditingLibrary
S=u.get_editor_subsystem(u.StaticMeshEditorSubsystem) or u.get_default_object(u.StaticMeshEditorSubsystem)
def setp(x,**kw):
 for k,v in kw.items():x.set_editor_property(k,v)
 return x
def read(name):
 p=dest+'/'+name
 return A.load_asset(p) if A.does_asset_exist(p) else None
def save(o):A.save_loaded_asset(o,False)
def imp(path,name,static=False):
 task=setp(u.AssetImportTask(),filename=str(path),destination_path=dest,destination_name=name,automated=True,save=True,replace_existing=True)
 if static:
  opt=setp(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,import_animations=False)
  d=setp(opt.static_mesh_import_data,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,convert_scene=True,convert_scene_unit=True,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
  task.factory=u.FbxFactory()
  task.options=opt
 T.import_asset_tasks([task])
 a=task.get_objects()
 if not a:raise RuntimeError('No import '+name)
 return a[0]
def tex(name,field,src,cap,flip):
 nm='T_'+name+'_'+field
 t=read(nm)
 if t:return t
 file=maps/(nm+Path(src).suffix)
 if not file.exists():shutil.copyfile(src,file)
 t=imp(file,nm)
 cp=u.TextureCompressionSettings
 setp(t,max_texture_size=cap,srgb=(field in ('D','E')),compression_settings=cp.TC_NORMALMAP if field=='N' else cp.TC_DEFAULT if field in ('D','E') else cp.TC_MASKS)
 if field=='N' and flip:setp(t,flip_green_channel=True)
 save(t);return t
def material(n,d):
 name='M_'+n
 mat=read(name)
 if mat and A.does_asset_exist(dest+'/T_'+n+'_D') and not REFRESH:return mat
 mat=mat or T.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(mat)
 def node(typ,x,y,**kw):return setp(M.create_material_expression(mat,typ,x,y),**kw)
 def link(a,p,b,q):
  if not M.connect_material_expressions(a,p,b,q):raise RuntimeError(str((n,p,q)))
 def pin(a,p,prop):
  if not M.connect_material_property(a,p,getattr(u.MaterialProperty,'MP_'+prop)):raise RuntimeError(n+prop)
 if d.get('M'):setp(mat,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.4)
 sky=n=='Overcast'
 if sky:setp(mat,two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT)
 tile=n in ('Slab','Rust','Tarmac','Rubble','Zinc','Jacket','Peel','Twill')
 if tile:
  uv=node(u.MaterialExpressionTextureCoordinate,-1300,0)
  mul=node(u.MaterialExpressionMultiply,-950,0)
  param=node(u.MaterialExpressionScalarParameter,-1300,200,parameter_name='Repeat',default_value=1.)
  link(uv,'',mul,'A');link(param,'',mul,'B')
 def mapnode(field,y):
  f=tex(n,field,d[field],d.get('max',1024),d.get('flip',False))
  mode=u.MaterialSamplerType
  a=node(u.MaterialExpressionTextureSample,-700,y,texture=f,sampler_type=mode.SAMPLERTYPE_NORMAL if field=='N' else mode.SAMPLERTYPE_COLOR if field in ('D','E') else mode.SAMPLERTYPE_MASKS)
  if tile:link(mul,'',a,'UVs')
  return a
 a=mapnode('D',-600)
 tint=node(u.MaterialExpressionVectorParameter,-670,-850,parameter_name='Tint',default_value=u.LinearColor(1,1,1,1))
 c=node(u.MaterialExpressionMultiply,-295,-420);link(a,'RGB',c,'A');link(tint,'',c,'B')
 pin(c,'','EMISSIVE_COLOR' if sky else 'BASE_COLOR')
 if 'N' in d:pin(mapnode('N',-175),'RGB','NORMAL')
 if 'A' in d:
  arm=mapnode('A',190)
  for ch,p in [('R','AMBIENT_OCCLUSION'),('G','ROUGHNESS'),('B','METALLIC')]:pin(arm,ch,p)
 if 'G' in d:pin(mapnode('G',400),'R','ROUGHNESS')
 if 'O' in d:pin(mapnode('O',720),'R','AMBIENT_OCCLUSION')
 if d.get('M'):pin(mapnode('M',1050),'R','OPACITY_MASK')
 if d.get('E'):pin(mapnode('E',-1200),'RGB','EMISSIVE_COLOR')
 M.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
 if n in ['Jacket','Rust','Twill','Ruck']:M.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
 M.recompile_material(mat);save(mat)
 print('DW material',name)
 return mat
def mesh(name):
 o=read('SM_'+name)
 if not o:o=imp(root/(name+'.fbx'),'SM_'+name,True)
 slots=o.get_editor_property('static_materials')
 for i,slot in enumerate(slots):
  n=str(slot.material_slot_name).split('.')[0]
  if n.startswith('M_'):n=n[2:]
  if n=='weed_plant_02':n='NettleSkin0'
  v=read('M_'+n)
  if v:o.set_material(i,v)
  else:print('DW MISS',name,n)
 if S.get_lod_count(o)<2:
  opts=u.StaticMeshReductionOptions()
  settings=[]
  for f,s in [(1.,1.),(.46,.28),(.135,.092)]:
   settings.append(setp(u.StaticMeshReductionSettings(),percent_triangles=f,screen_size=s))
  setp(opts,auto_compute_lod_screen_size=False,reduction_settings=settings)
  S.set_lods(o,opts)
 save(o)
 print('DW mesh',name,o.get_name(),S.get_lod_count(o),o.get_bounds().box_extent)
defs={}
for p in root.glob('*.json'):defs.update(json.loads(p.read_bytes()))
for n,k in [('Slab','cracked_concrete_wall'),('Rust','rusty_painted_metal'),('Tarmac','road_damaged_2'),('Rubble','concrete_debris'),('Zinc','corrugated_iron_03'),('Jacket','denim_fabric_04')]:
 d=r/'supply'/k
 defs[n]={'D':str(d/'Diffuse.jpg'),'N':str(d/'nor_dx.jpg'),'A':str(d/'arm.jpg'),'max':2048}
defs['Overcast']={'D':str(r/'Foundry'/'Sky.jpg'),'max':4096}
REFRESH=False
USET=[]
for n,d in defs.items():
 if USET and n not in USET:continue
 try:material(n,d)
 except Exception:traceback.print_exc()
for f in root.glob('*.fbx'):
 if USET and f.stem not in USET:continue
 try:mesh(f.stem)
 except Exception:traceback.print_exc()
print('DW forge complete')

