"""Run twice via Unreal's Python commandlet. Existing assets are verified in place."""
import json
import math
from pathlib import Path
import unreal as ue

saved = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
work = saved / "Retarget"
measurements = json.loads((saved / "Motion" / "measurements.json").read_text())
destination = "/Game/Characters/Cabin"
library = ue.EditorAssetLibrary


def get_asset(name, skeleton=None):
    animated = name.startswith("A_")
    path = destination + "/" + name
    if library.does_asset_exist(path):
        return library.load_asset(path)

    options = ue.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.import_as_skeletal = True
    options.import_mesh = not animated
    options.import_animations = animated
    options.import_materials = not animated
    options.import_textures = False
    options.create_physics_asset = False
    types = ue.FBXImportType
    options.mesh_type_to_import = types.FBXIT_ANIMATION if animated else types.FBXIT_SKELETAL_MESH
    if skeleton:
        options.skeleton = skeleton
    if animated:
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


groups = {"Arjun": ["Arjun", "Faiz", "Joseph"], "Meera": ["Meera", "Leela", "Tara"]}
clips = {}
for label, names in groups.items():
    skeleton = None
    for name in names:
        asset = 'SK_' + name
        fresh = not library.does_asset_exist(destination + '/' + asset)
        mesh = get_asset(asset, skeleton)
        if skeleton is None:
            skeleton = mesh.get_editor_property("skeleton")
            assert skeleton
            if fresh:
                assert library.save_loaded_asset(skeleton, only_if_is_dirty=False)
        assert mesh.get_editor_property("skeleton") == skeleton
        for slot in mesh.get_editor_property("materials"):
            material = slot.material_interface
            assert material and material.get_path_name().startswith(destination + "/"), name
            if fresh:
                library.save_loaded_asset(material)
        height = 2 * mesh.get_bounds().box_extent.z
        ue.log(f"MOTION {name} {height:.2f} cm")
        assert 160 < height < 205
    for key, data in measurements.items():
        clip = get_asset(f'A_{label}_{key}', skeleton)
        assert clip.get_editor_property("skeleton") == skeleton
        assert not clip.get_editor_property("enable_root_motion")
        assert abs(clip.get_play_length() - data["seconds"]) < .0001
        assert ue.AnimationLibrary.get_num_frames(clip) == data["frames"] - 1
        assert abs(ue.AnimationLibrary.get_time_at_frame(clip, 1) - 1/30) < .00001
        assert len(ue.AnimationLibrary.get_animation_track_names(clip)) == 65
        clips[label, key] = clip
assert len(clips) == 16
ue.log("MOTION verified 16 clips and 6 characters")

samples = {}
options = ue.AnimPoseEvaluationOptions()
for (label, key), clip in clips.items():
    frames = []
    for i in range(measurements[key]['frames']):
        pose = clip.get_anim_pose_at_frame(i, options)
        joints = []
        for bone in ['root', 'pelvis', 'thigh_l', 'thigh_r', 'foot_l', 'foot_r', 'ball_l', 'ball_r', 'Head']:
            p = pose.get_bone_pose(bone, ue.AnimPoseSpaces.WORLD).translation
            joints.append([p.x, p.y, p.z])
        frames.append(joints)
    samples[label + key] = frames
    if key == 'Idle':
        ue.log(f'MOTION {label} idle {frames[0]}')
(work / 'unreal.json').write_text(json.dumps(samples))
expected = json.loads((work / 'expected.json').read_text())
assert samples.keys() == expected.keys()
report = json.loads((work / 'checked.json').read_text())
for label, key in clips:
    name = label + key
    assert len(expected[name]) == len(samples[name])
    error = max(math.dist(a, b) for frame, target in zip(samples[name], expected[name])
                for a, b in zip(frame, target))
    assert error < .01, (name, error)
    report[label][key]['ue_joint_error_cm'] = round(error, 5)
    if key == 'Idle':
        _, _, left, right, lf, rf, lt, rt, head = samples[name][0]
        assert left[1] < right[1] and lt[0] > lf[0] and rt[0] > rf[0] and head[2] > 130
(work / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
ue.log("MOTION pose comparison passed")
