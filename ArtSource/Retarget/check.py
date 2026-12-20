"""Read exported motion back into a clean scene and test soles on both rigs."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from bake import bpy, np, load, shoe_points, rest, forward, root, out, groups, json

report = json.loads((out.parent / 'results.json').read_text())
samples = {}
for label in groups:
    rig, scene = load(root / f'ArtSource/Cast/{label}.glb')
    for obj in [rig, *rig.children]:
        obj.data.transform(forward)
    bpy.context.view_layer.update()
    shoes = shoe_points(rig, rest(rig))
    for key, data in report[label].items():
        rig, scene = load(out / f'A_{label}_{key}.fbx')
        bones = rig.pose.bones
        frames = []
        hips = []
        samples[label + key] = []
        for i in range(1, round(rig.animation_data.action.frame_range.y)+1):
            scene.frame_set(i)
            assert bones['root'].head.length < .01
            assert bones['thigh_l'].head.y > bones['thigh_r'].head.y
            samples[label + key].append([[b.head.x, -b.head.y, b.head.z] for b in
                (bones[n] for n in ["root","pelvis","thigh_l","thigh_r","foot_l","foot_r","ball_l","ball_r","Head"])])
            hips.append(tuple(bones['pelvis'].head))
            frames.append(sum(w @ np.array(bones[n].matrix).T for n, w in shoes.items())[:, :3])
        feet = np.array(frames)
        floor = feet[:,:,2].min(axis=1)
        seam = np.linalg.norm(feet[0]-feet[-1], axis=1).max()
        delta = np.linalg.norm(np.diff(hips, axis=0), axis=1).max()
        print('CHECK', label, key, 'floor, peak, seam, hip step', np.round([floor.min(), floor.max(), seam, delta],3), flush=True)
        assert floor.min() > -.01 and seam < .1 and delta < 10
        data.update(min_floor_cm=round(float(floor.min()),3), max_floor_cm=round(float(floor.max()),3),
                    seam_cm=round(float(seam),3), max_hip_step_cm=round(float(delta),3))
(out.parent / 'checked.json').write_text(json.dumps(report, indent=2))
(out.parent / 'expected.json').write_text(json.dumps(samples))
