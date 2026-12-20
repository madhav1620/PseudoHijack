"""Inspect pairs after the FBX round trip."""
import bpy,math
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parents[2]/'Saved/Passengers'
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.unit_settings.scale_length=.01
for i in range(6):
    for neck in (False,True):
        path=out/(('SM_Head'+str(i) if neck else 'SM_Seat'+str(i%4))+'.fbx')
        bpy.ops.import_scene.fbx(filepath=str(path))
        obj=bpy.context.selected_objects[0]
        obj.location=(0,(i-2.5)*75,133 if neck else 0)
        obj.rotation_euler.z=math.radians([0,30,-30,5,55,-52][i])
        col=obj.data.color_attributes.active_color
        assert col
        for c in col.data:
            if c.color[3]<.5: c.color=(.09,.28,.39,1)
s.render.engine='BLENDER_WORKBENCH'
s.display.shading.color_type='VERTEX'
s.display.shading.show_specular_highlight=False
s.world=bpy.data.worlds.new('Slate')
s.world.color=(.045,.07,.105)
s.view_settings.view_transform='Standard'
bpy.ops.object.camera_add(location=(650,0,210))
s.camera=bpy.context.object
s.camera.rotation_euler=(Vector((0,0,89))-s.camera.location).to_track_quat('-Z','Y').to_euler()
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=460
s.render.resolution_x=1100
s.render.resolution_y=440
s.render.filepath=str(out/'preview.png')
bpy.ops.render.render(write_still=True)
