"""Round-trip each standalone GLB, sample a joint, and render the clothed lineup."""
import bpy,math,sys,json,hashlib
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parent
out=root.parents[1]/'Saved'/'Cast'
out.mkdir(parents=True,exist_ok=True)
names=['Arjun','Faiz','Joseph','Meera','Leela','Tara']
solo='--' in sys.argv
if solo: names=[sys.argv[-1]]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
stats={}
layout=None
for i,name in enumerate(names):
    path=root/(name+'.glb')
    old=set(scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(path))
    new=set(scene.objects)-old
    rig,=[o for o in new if o.type=='ARMATURE']
    meshes=[o for o in new if o.type=='MESH' and o.parent==rig]
    assert len(meshes)==4,len(meshes)
    assert not any(o.animation_data and o.animation_data.action for o in new)
    assert all(o.type in {'ARMATURE','MESH'} for o in new)
    signature={b.name:b.parent.name if b.parent else None for b in rig.data.bones}
    assert len(signature)==65 and (not layout or signature==layout)
    layout=signature
    vertices=[o.matrix_world@v.co for o in meshes for v in o.data.vertices]
    bound=[round(min(v.z for v in vertices),4),round(max(v.z for v in vertices),4)]
    assert -.02<bound[0]<.02 and 1.6<bound[1]<2.05
    for o in meshes:
        assert all(abs(sum(g.weight for g in v.groups)-1)<.002 for v in o.data.vertices),o.name
        assert any(m.type=='ARMATURE' and m.object==rig for m in o.modifiers)
    def sample(o):
        e=o.evaluated_get(bpy.context.evaluated_depsgraph_get())
        return [e.matrix_world@v.co for v in e.data.vertices]
    body=next(o for o in meshes if o.name.startswith(name+'_Base'))
    before=sample(body)
    bone=rig.pose.bones['lowerarm_l']
    bone.rotation_mode='XYZ'
    bone.rotation_euler.x=.55
    bpy.context.view_layer.update()
    delta=max((a-b).length for a,b in zip(before,sample(body)))
    assert delta>.04,delta
    bone.rotation_euler.x=0
    bpy.context.view_layer.update()
    assert max((a-b).length for a,b in zip(before,sample(body)))<.001
    stats[name]=dict(meshes=len(meshes),bones=len(signature),z_m=bound,triangles=sum(len(p.vertices)-2 for o in meshes for p in o.data.polygons),max_weights=max(len(v.groups) for o in meshes for v in o.data.vertices),arm_probe_m=round(delta,3),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    print('CHECK',name,stats[name])
    rig.location=(0 if solo else (i%3-1)*.94,(1-i//3)*1.6,0 if solo else (1-i//3)*1.02)
    rig.rotation_mode='XYZ'
    rig.rotation_euler.z=math.radians(165 if solo else [20,-18,-12,-22,27,12][i])
    # Relax the arms for review only. Exported files stay in their authored T-pose.
    for side,sign in [('l',1),('r',-1)]:
        from mathutils import Matrix
        arm=rig.pose.bones['upperarm_'+side]
        pivot=arm.head.copy()
        arm.matrix=Matrix.Translation(pivot)@Matrix.Rotation(sign*1.26,4,'Y')@Matrix.Translation(-pivot)@arm.matrix
        bpy.context.view_layer.update()

(out/('single.json' if solo else 'review.json')).write_text(json.dumps(stats,indent=2))
if not solo:
    bpy.ops.mesh.primitive_cube_add(location=(0,.8,1.4))
    divider=bpy.context.object
    divider.scale=(2,.01,.545)
    slate=bpy.data.materials.new('Backdrop')
    slate.diffuse_color=(.038,.062,.091,1)
    divider.data.materials.append(slate)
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
bpy.ops.object.camera_add(location=(0,-6,1.51 if solo else 1.95),rotation=(math.pi/2,0,0))
scene.camera=bpy.context.object
scene.camera.data.type='ORTHO'
scene.camera.data.ortho_scale=.86 if solo else 2.85
scene.render.resolution_percentage=100
scene.render.resolution_x=480 if solo else 1260
scene.render.resolution_y=480 if solo else 900
scene.render.filepath=str(out/('Hero.png' if solo else 'Lineup.png'))
bpy.ops.render.render(write_still=True)
