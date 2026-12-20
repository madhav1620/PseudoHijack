"""Bake the two cast rigs in centimeters from the approved source FBXs."""
import json
import math
from pathlib import Path
import bpy
import numpy as np
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[2]
source = root / "Saved/Motion/FBX"
out = root / "Saved/Retarget/FBX"
out.mkdir(parents=True, exist_ok=True)
clips = json.loads((source.parent / "measurements.json").read_text())
groups = {"Arjun": ["Arjun", "Faiz", "Joseph"], "Meera": ["Meera", "Leela", "Tara"]}
forward = Matrix.Rotation(math.pi / 2, 4, 'Z')


def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.fps = 30
    scene.unit_settings.scale_length = .01
    if path.suffix == ".fbx":
        bpy.ops.import_scene.fbx(filepath=str(path))
    else:
        bpy.ops.import_scene.gltf(filepath=str(path))
    rig, = [o for o in scene.objects if o.type == 'ARMATURE']
    rig.name = 'Armature'
    return rig, scene


def export(name, mesh):
    bpy.ops.export_scene.fbx(filepath=str(out / (name + ".fbx")),
        object_types={'ARMATURE', 'MESH'} if mesh else {'ARMATURE'},
        axis_forward='-Y', axis_up='Z', add_leaf_bones=False, mesh_smooth_type='FACE',
        bake_anim=not mesh, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
        bake_anim_simplify_factor=0, use_custom_props=False)


def rest(rig):
    return {b.name: b.matrix_local.copy() for b in rig.data.bones}


def motions():
    ref = rest(load(source / 'SK_MotionSource.fbx')[0])
    for key, info in clips.items():
        rig, scene = load(source / ('A_Source_' + key + '.fbx'))
        start, end = map(round, rig.animation_data.action.frame_range)
        assert end - start + 1 == info['frames']
        frames = []
        for f in range(start, end + 1):
            scene.frame_set(f)
            frames.append({b.name: b.matrix.copy() for b in rig.pose.bones})
        yield key, (ref, frames)


def shoe_points(rig, target):
    mesh = next(o for o in rig.children if o.name.endswith('_Base'))
    points = [v for v in mesh.data.vertices if v.co.z < 13]
    weights = {}
    for i, v in enumerate(points):
        for g in v.groups:
            name = mesh.vertex_groups[g.group].name
            weights.setdefault(name, np.zeros((len(points), 4)))[i] = np.array((*v.co, 1))*g.weight
    return {n: w @ np.array(target[n].inverted()).T for n, w in weights.items()}


def plant(key, feet):
    # Track the same piece of sole over each interval, including heel/toe roll.
    count = len(feet)
    t = np.linspace(0, 1, count)
    yaw = {'TurnLeft90': 1, 'TurnRight90': -1}.get(key, 0)*math.pi/2*t*t*(3-2*t)
    c, s = np.cos(yaw), np.sin(yaw)
    rot = np.array([[c, -s], [s, c]]).transpose(2, 0, 1)
    xy = feet[:, :, :2] @ rot.transpose(0, 2, 1)
    floor = feet[:, :, 2].min(axis=1)
    height = (feet[:-1, :, 2]+feet[1:, :, 2])/2
    weights = np.exp(-(height-height.min(axis=1, keepdims=True))/.32)
    weights /= weights.sum(axis=1, keepdims=True)
    step = (np.diff(xy, axis=0)*weights[:, :, None]).sum(axis=1)
    # Let airborne frames carry the stride reset while preserving the jump arc.
    air = np.maximum(0, floor - np.percentile(floor, 15) - 2)
    if key not in ('Sprint', 'Jog'):
        air[:] = 0
    if key == 'Sprint':
        # Only the three push-off intervals per foot travel at stride speed.
        # Preserve a little clearance through the source's held landing poses.
        assert count == 21
        air = np.maximum(air, [2,0,0,0,0,2,4,6,6,4,3,1,0,0,0,0,2,4,5,4,2])
    contact = (air[1:]+air[:-1]) < .5
    speed = 0.
    if key in ('Walk', 'CrouchWalk', 'Jog', 'Sprint'):
        speed = -step[contact, 0].mean()*30
        assert speed > 0
    step[:, 0] += speed/30
    step[~contact] = 0
    slack = np.where(contact, 1., 50.)
    step -= slack[:, None]/slack.sum()*step.sum(axis=0)
    correction = -np.vstack((np.zeros(2), np.cumsum(step, axis=0)))
    correction -= correction.mean(axis=0)
    local = (rot.transpose(0, 2, 1) @ correction[:, :, None])[:, :, 0]
    if yaw[-1]:
        local = (rot.transpose(0, 2, 1) @ (correction-correction[0])[:, :, None])[:, :, 0]
    offsets = np.column_stack((local, air-floor))
    world = xy + correction[:, None, :]
    world[:, :, 0] += (t*(count-1)*speed/30)[:, None]
    slip = np.linalg.norm(np.diff(world, axis=0), axis=2)
    delta = (slip*weights).sum(axis=1)[contact]
    return offsets, dict(speed_cm_s=round(speed, 2), contact_intervals=int(contact.sum()),
        mean_slip_cm=round(float(delta.mean()), 3), max_slip_cm=round(float(delta.max()), 3),
        max_xy_adjust_cm=round(float(np.linalg.norm(local, axis=1).max()), 2),
        lift_cm=round(float(air.max()), 2))


def bake(label, rig, scene, key, ref, frames):
    target = rest(rig)
    assert target.keys() == ref.keys()
    shoes = shoe_points(rig, target)
    factor = target['pelvis'].translation.z/ref['pelvis'].translation.z
    bones = list(rig.pose.bones)
    relative = {b.name: target[b.parent.name].inverted() @ target[b.name]
                for b in bones if b.parent}
    poses, feet = [], []
    for frame in frames:
        pose = {'root': target['root'].copy()}
        for b in bones:
            n = b.name
            if not b.parent:
                continue
            # Map rest-relative rotations in component space, preserving target lengths.
            mat = forward @ frame[n] @ ref[n].inverted() @ forward.inverted() @ target[n]
            mat.translation = (pose[b.parent.name] @ relative[n]).translation
            if n == 'pelvis':
                mat.translation += forward @ ((frame[n].translation-ref[n].translation)*factor)
            pose[n] = mat
        feet.append(sum(w @ np.array(pose[n]).T for n, w in shoes.items())[:, :3])
        poses.append(pose)
    offsets, stats = plant(key, np.array(feet))
    print('RESULT', label, key, stats, flush=True)
    rig.animation_data_clear()
    scene.frame_start, scene.frame_end = 0, len(frames)-1
    previous = {}
    for i, pose in enumerate(poses):
        for b in bones:
            if not b.parent:
                continue
            n = b.name
            local = relative[n].inverted() @ pose[b.parent.name].inverted() @ pose[n]
            q = local.to_quaternion()
            if n in previous and previous[n].dot(q) < 0:
                q.negate()
            previous[n] = q
            b.rotation_quaternion = q
            b.keyframe_insert(data_path='rotation_quaternion', frame=i)
            if n == 'pelvis':
                b.location = local.translation + target[n].to_3x3().inverted() @ Vector(offsets[i])
                b.keyframe_insert(data_path='location', frame=i)
    export(f'A_{label}_{key}', False)
    return stats


if __name__ == '__main__':
    actions = dict(motions())
    results = {}
    for label, names in groups.items():
        for name in reversed(names):
            rig, scene = load(root / f'ArtSource/Cast/{name}.glb')
            for obj in [rig, *rig.children]:
                obj.data.transform(forward)
            bpy.context.view_layer.update()
            signature = {b.name: (b.parent.name if b.parent else None, np.array(b.matrix_local))
                         for b in rig.data.bones}
            if name == names[-1]:
                base = signature
            else:
                for bone, (parent, matrix) in signature.items():
                    assert parent == base[bone][0] and np.allclose(matrix, base[bone][1], atol=.001), (bone, matrix, base[bone])
            export('SK_' + name, True)
        results[label] = {key: bake(label, rig, scene, key, *data) for key, data in actions.items()}
    (out.parent / 'results.json').write_text(json.dumps(results, indent=2))
