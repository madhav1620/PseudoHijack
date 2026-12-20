"""Create the shared instancing material and import the ten passenger modules."""
import json
from pathlib import Path
import unreal as ue
work=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/'Passengers'
dest='/Game/Characters/Passengers'
assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
graph=ue.MaterialEditingLibrary
name='M_Passenger'
if assets.does_asset_exist(dest+'/'+name):
    mat=assets.load_asset(dest+'/'+name)
else:
    mat=tools.create_asset(name,dest,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    def node(cls,x,y):
        return graph.create_material_expression(mat,cls,x,y)
    def wire(source,target,pin,output=''):
        assert graph.connect_material_expressions(source,output,target,pin),pin
    channels=[]
    for i in range(3):
        channel=node(ue.MaterialExpressionPerInstanceCustomData,-1050,150*i)
        channel.set_editor_property('data_index',i)
        channels.append(channel)
    pair=node(ue.MaterialExpressionAppendVector,-850,60)
    rgb=node(ue.MaterialExpressionAppendVector,-650,120)
    wire(channels[0],pair,'A')
    wire(channels[1],pair,'B')
    wire(pair,rgb,'A')
    wire(channels[2],rgb,'B')
    palette=node(ue.MaterialExpressionVertexColor,-630,330)
    blend=node(ue.MaterialExpressionLinearInterpolate,-320,130)
    wire(rgb,blend,'A')
    wire(palette,blend,'B')
    wire(palette,blend,'Alpha','A')
    assert graph.connect_material_property(blend,'',ue.MaterialProperty.MP_BASE_COLOR)
    rough=node(ue.MaterialExpressionConstant,-280,400)
    rough.set_editor_property('r',.83)
    assert graph.connect_material_property(rough,'',ue.MaterialProperty.MP_ROUGHNESS)
    graph.recompile_material(mat)
    assert assets.save_loaded_asset(mat,only_if_is_dirty=False)
assert mat.get_editor_property('used_with_instanced_static_meshes')
for label,info in json.loads((work/'parts.json').read_text()).items():
    path=dest+'/'+label
    if not assets.does_asset_exist(path):
        task=ue.AssetImportTask()
        task.filename=str(work/(label+'.fbx'))
        task.destination_path=dest
        task.destination_name=label
        task.automated=True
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
        cfg.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
        task.options=opts
        tools.import_asset_tasks([task])
        mesh=assets.load_asset(path)
        assert mesh,path
        mesh.set_material(0,mat)
        assert assets.save_loaded_asset(mesh,only_if_is_dirty=False)
    mesh=assets.load_asset(path)
    assert mesh.get_material(0)==mat and len(mesh.get_editor_property('static_materials'))==1
    box=mesh.get_bounding_box()
    height=box.max.z-box.min.z
    assert abs(height-(info['bounds'][1][2]-info['bounds'][0][2]))<1
    ue.log(f'MOTION {label} {height:.1f} cm')
