from pathlib import Path
import unreal as u
ws=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent
exec((ws/'forge.py').read_text('utf-8-sig').split('defs={}')[0])
for nm in ['Cantor','ChoirWing','KilnJet']:mesh(nm)
for f in (ws/'Crown'/'Sound').glob('*.wav'):
 task=setp(u.AssetImportTask(),filename=str(f),destination_path='/Game/Relay/Audio',automated=True,save=True,replace_existing=True)
 T.import_asset_tasks([task])
 for a in task.get_objects():
  setp(a,compression_quality=96);save(a);print('CROWN wave',a.get_name())
for nm,src,blend in [('Plume','smoke_05',True),('Soot','smoke_05',False),('Sunburst','star_07',True),('Flake','spark_04',True)]:
 texname='T_'+src
 t=read(texname) or imp(ws/'Crown'/(src+'.png'),texname)
 print('CROWN texture',t.get_name())
 mat=read('M_'+nm) or T.create_asset('M_'+nm,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(mat)
 setp(mat,two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_ADDITIVE if blend else u.BlendMode.BLEND_TRANSLUCENT)
 def node(typ,x,y,**kw):return setp(M.create_material_expression(mat,typ,x,y),**kw)
 img=node(u.MaterialExpressionTextureSample,-650,100,texture=t,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
 col=node(u.MaterialExpressionVectorParameter,-650,-270,parameter_name="Tint",default_value=u.LinearColor(1,.46,.03,1))
 assert M.connect_material_property(col,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert M.connect_material_property(img,'A',u.MaterialProperty.MP_OPACITY)
 M.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
 M.recompile_material(mat);save(mat);print('CROWN mat',nm)

