"""Run twice via Unreal's Python commandlet. Existing assets are verified in place."""
import json
from pathlib import Path
import unreal as ue

work = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Motion"
measurements = json.loads((work / "measurements.json").read_text())
destination = "/Game/Animations/MotionSource"
library = ue.EditorAssetLibrary


def get_asset(name, skeleton=None):
    path = destination + "/" + name
    if library.does_asset_exist(path):
        return library.load_asset(path)
    animated = skeleton is not None
    options = ue.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.import_as_skeletal = True
    options.import_mesh = not animated
    options.import_animations = animated
    options.import_materials = False
    options.import_textures = False
    options.create_physics_asset = False
    types = ue.FBXImportType
    options.mesh_type_to_import = types.FBXIT_ANIMATION if animated else types.FBXIT_SKELETAL_MESH
    if animated:
        options.skeleton = skeleton
        options.anim_sequence_import_data.set_editor_property("use_default_sample_rate", True)
    task = ue.AssetImportTask()
    task.filename = str(work / "FBX" / (name + ".fbx"))
    task.destination_path = destination
    task.destination_name = name
    task.automated = True
    task.save = True
    task.options = options
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    ue.log(f"MOTION imported {task.imported_object_paths}")
    assert library.does_asset_exist(path), path
    return library.load_asset(path)


new_mesh = not library.does_asset_exist(destination + "/SK_MotionSource")
mesh = get_asset("SK_MotionSource")
skeleton = mesh.get_editor_property("skeleton")
assert skeleton
if new_mesh:
    assert library.save_loaded_asset(skeleton, only_if_is_dirty=False)
ue.log("MOTION skeleton " + skeleton.get_path_name())
height = 2 * mesh.get_bounds().box_extent.z
ue.log(f"MOTION height {height:.2f} cm")
assert 175 < height < 195
assert len(measurements) == 8
for label, data in measurements.items():
    clip = get_asset("A_Source_" + label, skeleton)
    assert isinstance(clip, ue.AnimSequence)
    assert clip.get_editor_property("skeleton") == skeleton
    assert not clip.get_editor_property("enable_root_motion")
    duration = clip.get_play_length()
    anim = ue.AnimationLibrary
    frames = anim.get_num_frames(clip)
    tracks = anim.get_animation_track_names(clip)
    interval = anim.get_time_at_frame(clip, 1)
    ue.log(f"MOTION {label} {duration:.5f}s {frames} frames {len(tracks)} tracks {interval:.6f}s interval")
    assert abs(interval - 1 / 30) < .00001
    assert frames in (data["frames"], data["frames"] - 1)
    assert len(tracks) == 65
    assert str(tracks[0]) == "root"
    assert abs(duration - data["seconds"]) < .0001
ue.log("MOTION verified eight sequences")
