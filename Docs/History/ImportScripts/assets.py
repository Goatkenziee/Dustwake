import unreal as u, os
root=os.path.abspath(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
print("DW ROOT",root)
T=u.AssetToolsHelpers.get_asset_tools()
A=u.EditorAssetLibrary
def store(a):
    if a: A.save_loaded_asset(a,False)
def load(path):
    return A.load_asset(path) if A.does_asset_exist(path) else None
def ingest(src,dst,name):
    t=u.AssetImportTask()
    for k,v in dict(filename=os.path.abspath(src),destination_path=dst,destination_name=name,automated=True,save=True,replace_existing=True,async_=False).items():
        if k!='async_':t.set_editor_property(k,v)
    T.import_asset_tasks([t])
    found=t.get_objects()
    print("DW imported",src,[a.get_path_name() for a in found])
    return found[0] if found else None
if not A.does_asset_exist('/Game/Choir'):
    world=T.create_asset('Choir','/Game',u.World,u.WorldFactory())
    print('DW created map',world)
    store(world)
M=u.MaterialEditingLibrary
def make_mat(name,kind,tex=None):
    path='/Game/Relay/'+name
    m=load(path) or T.create_asset(name,'/Game/Relay',u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    if kind=='glow':
        m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    def e(cls,x,y,**values):
        node=M.create_material_expression(m,cls,x,y)
        for k,v in values.items():node.set_editor_property(k,v)
        return node
    tint=e(u.MaterialExpressionVectorParameter,-550,0,parameter_name="Tint",default_value=u.LinearColor(1,1,1,1))
    result=tint
    if tex:
        sm=e(u.MaterialExpressionTextureSample,-600,-325,texture=tex)
        uv=e(u.MaterialExpressionTextureCoordinate,-1100,-300)
        scale=e(u.MaterialExpressionVectorParameter,-1150,-550,parameter_name='Tiles',default_value=u.LinearColor(1,1,1,1))
        mult=e(u.MaterialExpressionMultiply,-840,-300)
        M.connect_material_expressions(uv,'',mult,'A')
        M.connect_material_expressions(scale,'RG',mult,'B')
        M.connect_material_expressions(mult,'',sm,'Coordinates')
        result=e(u.MaterialExpressionMultiply,-260,0)
        M.connect_material_expressions(tint,'',result,'A')
        M.connect_material_expressions(sm,'RGB',result,'B')
    M.connect_material_property(result,'',u.MaterialProperty.MP_EMISSIVE_COLOR if kind=='glow' else u.MaterialProperty.MP_BASE_COLOR)
    if kind!='glow':
        for param,prop,val,y in [('Roughness',u.MaterialProperty.MP_ROUGHNESS,.67,200),('Metal',u.MaterialProperty.MP_METALLIC,.18,400)]:
            n=e(u.MaterialExpressionScalarParameter,-350,y,parameter_name=param,default_value=val)
            M.connect_material_property(n,'',prop)
    try:
        m.set_editor_property('use_material_attributes',False)
        M.set_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        M.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    except Exception as ex:print('DW flags',ex)
    M.recompile_material(m);store(m)
    print("DW saved material",name)
make_mat('Steel','lit')
make_mat('Signal','glow')
for name in ['road','cement','sky','courier']:
    tex=ingest(os.path.join(root,'Art',name+'.png'),'/Game/Relay',name)
    if tex and name!='courier':make_mat('M_'+name,'glow' if name=='sky' else 'lit',tex)
print('DW ALL DONE')
