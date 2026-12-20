"""Preview exported joint transforms on the colored cast proxies."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from bake import bpy, math, load, forward, root, out

shots = [('Arjun', 'Walk', 1), ('Faiz', 'CrouchWalk', 12), ('Joseph', 'TurnLeft90', 11),
         ('Meera', 'Jog', 6), ('Leela', 'Idle', 20), ('Tara', 'Sprint', 9)]
poses = []
for i, (_, clip, frame) in enumerate(shots):
    label = 'Arjun' if i < 3 else 'Meera'
    rig, scene = load(out / f'A_{label}_{clip}.fbx')
    scene.frame_set(frame)
    poses.append({b.name: b.matrix.copy() for b in rig.pose.bones})
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.scale_length = .01
for i, (name, _, _) in enumerate(shots):
    before = set(scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(root / f'ArtSource/Cast/{name}.glb'))
    rig, = [o for o in set(scene.objects)-before if o.type == 'ARMATURE']
    for obj in [rig, *rig.children]:
        obj.data.transform(forward)
    for b in rig.pose.bones:
        b.matrix = poses[i][b.name]
        bpy.context.view_layer.update()
    rig.location = ((i%3-1)*160, 0, (1-i//3)*205)
    rig.rotation_mode = 'XYZ'
    rig.rotation_euler.z = math.radians([-53,-24,-100,-27,-119,-15][i])
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.light='STUDIO'
scene.display.shading.show_specular_highlight=False
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='WORLD'
scene.display.shading.background_type='WORLD'
scene.world=bpy.data.worlds.new('Slate')
scene.world.color=(.045,.07,.105)
scene.view_settings.view_transform='Standard'
bpy.ops.object.camera_add(location=(0,-600,193),rotation=(math.pi/2,0,0))
scene.camera=bpy.context.object
scene.camera.data.type='ORTHO'
scene.camera.data.ortho_scale=510
scene.render.resolution_percentage=100
scene.render.resolution_x=960
scene.render.resolution_y=800
scene.render.filepath=str(out.parent/'poses.png')
bpy.ops.render.render(write_still=True)
