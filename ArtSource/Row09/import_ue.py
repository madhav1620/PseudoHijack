"""Import the sample row into UE. Only the five named Row09 assets are authored here."""
from pathlib import Path
import unreal as ue

work=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/'Row09'
dest='/Game/Environments/Row09'
assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
graph=ue.MaterialEditingLibrary

def stage(name,suffix,options=None):
    task=ue.AssetImportTask()
    task.filename=str(work/(name+suffix))
    task.destination_path=dest
    task.destination_name=name
    task.replace_existing=True
    task.automated=True
    if options: task.options=options
    tools.import_asset_tasks([task])
    asset=assets.load_asset(dest+'/'+name)
    assert asset and task.imported_object_paths,name
    return asset

tex=stage('T_MonsoonTwill','.png')
assert assets.save_loaded_asset(tex,only_if_is_dirty=False)
name='M_Monsoon'
if assets.does_asset_exist(dest+'/'+name):
    mat=assets.load_asset(dest+'/'+name)
    assert mat.get_editor_property('used_with_instanced_static_meshes')
else:
    mat=tools.create_asset(name,dest,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    def node(cls,x,y):
        return graph.create_material_expression(mat,cls,x,y)
    def wire(source,target,pin,output=''):
        assert graph.connect_material_expressions(source,output,target,pin),pin
    def product(a,b,x,y,channel=''):
        expr=node(ue.MaterialExpressionMultiply,x,y)
        wire(a,expr,'A',channel)
        if isinstance(b,float): expr.set_editor_property('const_b',b)
        else: wire(b,expr,'B')
        return expr

    tint=node(ue.MaterialExpressionVertexColor,-1100,0)
    weave=node(ue.MaterialExpressionTextureSample,-1100,-350)
    weave.set_editor_property('texture',tex)
    base=product(tint,weave,-790,-175)
    assert graph.connect_material_property(base,'',ue.MaterialProperty.MP_BASE_COLOR)
    assert graph.connect_material_property(tint,'A',ue.MaterialProperty.MP_ROUGHNESS)
    # Only glass and lenses use roughness below .25. Low fill preserves indirect detail under the seats.
    mask=node(ue.MaterialExpressionOneMinus,-660,350)
    wire(product(tint,4.,-870,350,'A'),mask,'')
    sat=node(ue.MaterialExpressionSaturate,-460,350)
    wire(mask,sat,'')
    fill=node(ue.MaterialExpressionAdd,-270,220)
    wire(product(sat,6.,-450,180),fill,'A')
    fill.set_editor_property('const_b',.065)
    emissive=product(tint,fill,-130,20)
    assert graph.connect_material_property(emissive,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    graph.recompile_material(mat)
    assert assets.save_loaded_asset(mat,only_if_is_dirty=False)

for label in ['SM_MonsoonSeat','SM_MonsoonArm','SM_MonsoonBay']:
    opts=ue.FbxImportUI()
    opts.set_editor_property('automated_import_should_detect_type',False)
    opts.mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH
    opts.import_as_skeletal=False
    opts.import_materials=False
    opts.import_textures=False
    opts.import_mesh=True
    cfg=opts.static_mesh_import_data
    cfg.set_editor_property('auto_generate_collision',False)
    try: cfg.set_editor_property('generate_lightmap_u_vs',False)
    except Exception: cfg.set_editor_property('generate_lightmap_uvs',False)
    cfg.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    cfg.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
    mesh=stage(label,'.fbx',opts)
    mesh.set_material(0,mat)
    assert assets.save_loaded_asset(mesh,only_if_is_dirty=False)
    bounds=mesh.get_bounding_box()
    ue.log(f'ROW09 {label} {bounds.min} {bounds.max}')
ue.log('ROW09 import complete')
