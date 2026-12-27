"""Import Saved/AudioSrc into /Game/PHPack/Audio and decode passenger vertex colours as sRGB."""
from pathlib import Path
import unreal as ue
root=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
assets=ue.EditorAssetLibrary; tools=ue.AssetToolsHelpers.get_asset_tools(); n=0
for f in sorted((root/'Saved/AudioSrc').glob('*.wav')):
    t=ue.AssetImportTask(); t.filename=str(f); t.destination_path='/Game/PHPack/Audio'; t.destination_name='S_'+f.stem
    t.automated=t.replace_existing=True; t.save=False
    tools.import_asset_tasks([t]); s=assets.load_asset('/Game/PHPack/Audio/S_'+f.stem); assert s,f
    s.set_editor_property('looping',f.stem.startswith(('Bed_','Score_')))
    assert assets.save_loaded_asset(s,only_if_is_dirty=False); n+=1
g=ue.MaterialEditingLibrary; mat=assets.load_asset('/Game/Characters/Passengers/M_Passenger')
blend=g.get_material_property_input_node(mat,ue.MaterialProperty.MP_BASE_COLOR)
source=g.get_inputs_for_material_expression(mat,blend)[1]
if not isinstance(source,ue.MaterialExpressionPower):
    # Vertex colours reach the shader undecoded, which bleached skin and hair.
    p=g.create_material_expression(mat,ue.MaterialExpressionPower,-460,330); p.set_editor_property('const_exponent',2.2)
    assert g.connect_material_expressions(source,'',p,'Base') and g.connect_material_expressions(p,'',blend,'B')
    g.recompile_material(mat); assert assets.save_loaded_asset(mat,only_if_is_dirty=False)
ue.log(f'PHAUDIO imported {n}')
# Tintable cloth for the cast. The engine's basic material is not compiled for skeletal meshes.
if not assets.does_asset_exist('/Game/PHPack/Materials/M_PH_Coat'):
    m=tools.create_asset('M_PH_Coat','/Game/PHPack/Materials',ue.Material,ue.MaterialFactoryNew())
    m.set_editor_property('used_with_skeletal_mesh',True)
    c=g.create_material_expression(m,ue.MaterialExpressionVectorParameter,-300,0); c.set_editor_property('parameter_name','Color')
    r=g.create_material_expression(m,ue.MaterialExpressionConstant,-300,200); r.set_editor_property('r',.82)
    assert g.connect_material_property(c,'',ue.MaterialProperty.MP_BASE_COLOR) and g.connect_material_property(r,'',ue.MaterialProperty.MP_ROUGHNESS)
    g.recompile_material(m); assert assets.save_loaded_asset(m,only_if_is_dirty=False)
ue.log('PHAUDIO coat ready')
