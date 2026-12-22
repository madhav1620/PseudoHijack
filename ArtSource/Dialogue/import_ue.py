"""Build the seated witness and temporary speech assets without overwriting takes."""
import unreal as ue
from pathlib import Path
import json
work=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/'Dialogue'
library=ue.EditorAssetLibrary
def asset(file,dest):
    path=dest+'/'+file.stem
    if not library.does_asset_exist(path):
        task=ue.AssetImportTask()
        task.filename=str(file)
        task.destination_path=dest
        task.destination_name=file.stem
        task.automated=True
        task.save=True
        if file.suffix=='.fbx':
            opts=ue.FbxImportUI()
            opts.set_editor_property('automated_import_should_detect_type',False)
            opts.import_as_skeletal=True
            opts.import_mesh=True
            opts.import_animations=False
            opts.import_materials=True
            opts.import_textures=False
            opts.create_physics_asset=False
            opts.mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH
            opts.skeletal_mesh_import_data.set_editor_property('import_morph_targets',True)
            task.options=opts
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert library.does_asset_exist(path),path
        assert library.save_directory(dest,only_if_is_dirty=True)
    return library.load_asset(path)

cues=json.loads((work/'cues.json').read_text())
if (work/'boarding_cues.json').exists():
    cues.update(json.loads((work/'boarding_cues.json').read_text()))
for name,line in cues.items():
    sound=asset(work/('VO_Temp_'+name+'.wav'),'/Game/Audio/VO/Scratch')
    assert isinstance(sound,ue.SoundWave)
    assert abs(sound.get_editor_property('duration')-line['duration'])<.01
    ue.log('MOTION verified '+name)
mesh=asset(work/'SK_TaraSeat.fbx','/Game/Characters/Witness')
assert mesh.get_editor_property('skeleton')
ue.log('MOTION slots '+str([m.material_interface.get_name() for m in mesh.get_editor_property('materials')]))
ue.log('MOTION morphs '+str([m.get_name() for m in mesh.get_editor_property('morph_targets')]))
assert {m.get_name() for m in mesh.get_editor_property('morph_targets')}=={'Speak','Round','Blink','Nod','Concern'}
for item in mesh.get_editor_property('materials'):
    m=item.material_interface
    assert m.get_path_name().startswith('/Game/Characters/Witness/')
    if not m.get_editor_property('used_with_morph_targets'):
        m.set_editor_property('used_with_morph_targets',True)
        ue.MaterialEditingLibrary.recompile_material(m)
        assert library.save_loaded_asset(m,only_if_is_dirty=False)
    assert m.get_editor_property('used_with_morph_targets')
ue.log('MOTION verified face materials')
