"""Prepare in-place source-rig FBX files. Run in a clean Blender background process."""
import bpy, hashlib, json, math
from mathutils import Matrix, Vector
from pathlib import Path

here=Path(__file__).resolve().parent
base=here/'Base'/'UAL1.glb'
assert hashlib.sha256(base.read_bytes()).hexdigest()=='69591853d817488edaa8fd9bf8fc1d821eaeaf789f8627b3cd23b41c4ed67997'
out=here.parents[1]/'Saved'/'Motion'/'FBX'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.fps=30
scene.render.fps_base=1
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
bpy.ops.import_scene.gltf(filepath=str(base))
rig=next(o for o in scene.objects if o.type=='ARMATURE')
mesh=next(o for o in rig.children if o.type=='MESH')
assert len(rig.data.bones)==65
anim=rig.animation_data
anim.action=None
for track in list(anim.nla_tracks): anim.nla_tracks.remove(track)
assert 90 < rig.data.bones['pelvis'].head_local.z < 94
clips={'Idle':'Idle_Loop','Walk':'Walk_Loop','Jog':'Jog_Fwd_Loop','Sprint':'Sprint_Loop',
       'CrouchIdle':'Crouch_Idle_Loop','CrouchWalk':'Crouch_Fwd_Loop'}
def bind(action):
    anim.action=action
    if action: anim.action_slot=action.slots[0]
    for bone in rig.pose.bones: bone.matrix_basis=Matrix.Identity(4)
    scene.frame_set(0)
    bpy.context.view_layer.update()

def export(name,skeletal=False):
    bpy.ops.object.select_all(action='DESELECT')
    rig.select_set(True)
    mesh.select_set(skeletal)
    bpy.context.view_layer.objects.active=rig
    result=bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,
        add_leaf_bones=False,bake_anim=not skeletal,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_step=1,bake_anim_simplify_factor=0,
        mesh_smooth_type='FACE',use_custom_props=False)
    assert 'FINISHED' in result

bind(None)
rig.data.pose_position='REST'
mesh.data.materials.clear()
mesh.data.materials.append(bpy.data.materials.new('MotionSource'))
export('SK_MotionSource',True)
rig.data.pose_position='POSE'

def smooth(x):
    u=max(0,min(1,x))
    return u*u*(3-2*u)

def turn(label,sign):
    # Pose in the actor's rotating coordinate system. Feet pivot separately,
    # with the knee reconstructed from the two segment lengths and a bend pole.
    bind(bpy.data.actions['Idle_Loop'])
    pose=rig.pose.bones
    rest={b.name:b.matrix.copy() for b in pose}
    basis={b.name:b.matrix_basis.copy() for b in pose}
    bind(None)
    for b in pose: b.matrix_basis=basis[b.name]
    bpy.context.view_layer.update()
    for frame in range(31):
        t=frame/30
        yaw=sign*math.pi/2*smooth(t)
        lead=sign*math.sin(math.pi*t)
        def rotate(angle,pivot):
            return Matrix.Translation(pivot)@Matrix.Rotation(angle,4,'Z')@Matrix.Translation(-pivot)
        pelvis=pose['pelvis']
        pelvis.matrix=Matrix.Translation(Vector((-sign*3*math.sin(2*math.pi*t),0,-3*math.sin(math.pi*t))))@rotate(.115*lead,rest['pelvis'].translation)@rest['pelvis']
        bpy.context.view_layer.update()
        for key,angle in [('spine_03',.13),('Head',.22)]:
            bone=pose[key]
            bone.matrix_basis=Matrix.Identity(4)
            bpy.context.view_layer.update()
            neutral=bone.parent.matrix@rest[bone.parent.name].inverted()@rest[key]
            bone.matrix=rotate(angle*lead,neutral.translation)@neutral
            bpy.context.view_layer.update()
        for side in ['l','r']:
            thigh,calf,foot=[pose[k+'_'+side] for k in ('thigh','calf','foot')]
            h,k,f=[rest[b.name].translation for b in (thigh,calf,foot)]
            start=.04 if ((side=='l')==(sign>0)) else .48
            u=smooth((t-start)/.48)
            step=sign*math.pi/2*u-yaw
            target=Matrix.Rotation(step,4,'Z')@f+Vector((0,0,8*math.sin(math.pi*u)))
            hip=pelvis.matrix@rest['pelvis'].inverted()@h
            axis=(target-hip).normalized()
            dist=min((target-hip).length,(k-h).length+(f-k).length-.001)
            along=((k-h).length_squared-(f-k).length_squared+dist*dist)/(2*dist)
            pole=Matrix.Rotation(step*.55,4,'Z')@Vector((0,-1,0))
            bend=(pole-axis*axis.dot(pole)).normalized()
            knee=hip+axis*along+bend*math.sqrt(max(0,(k-h).length_squared-along**2))
            # Match the source bend plane at the seam.
            blend=min(1,smooth(t/.18),smooth((1-t)/.18))
            for bone,origin,original,desired in [(thigh,hip,k-h,knee-hip),(calf,knee,f-k,target-knee)]:
                q=original.rotation_difference(desired)
                mat=q.to_matrix().to_4x4()@rest[bone.name]
                mat.translation=origin
                bone.matrix=rest[bone.name].lerp(mat,blend)
                bone.location=Vector()
                bpy.context.view_layer.update()
            foot.matrix=Matrix.Rotation(step,4,'Z')@rest[foot.name]
            foot.location=Vector()
            bpy.context.view_layer.update()
        for b in pose:
            b.keyframe_insert(data_path='rotation_quaternion',frame=frame)
            b.keyframe_insert(data_path='location',frame=frame)
    anim.action.name=label
    return anim.action

turns={key:turn(key,sign) for key,sign in [('TurnLeft90',1),('TurnRight90',-1)]}
stats={}
for key in [*clips,*turns]:
    action=turns[key] if key in turns else bpy.data.actions[clips[key]]
    bind(action)
    first,last=map(round,action.frame_range)
    assert first==0
    scene.frame_start=0
    scene.frame_end=last
    samples=[]
    for frame in range(last+1):
        scene.frame_set(frame)
        root=rig.pose.bones['root']
        assert root.location.length<.01 and abs(root.matrix_basis.to_quaternion().w)>.99999
        samples.append([tuple(round(v,3) for v in rig.pose.bones[b].head) for b in ('pelvis','foot_l','foot_r','Head')])
    bounds=[max(s[j][2] for s in samples)-min(s[j][2] for s in samples) for j in range(4)]
    assert .01 < max(bounds) < 90
    info=dict(source=clips.get(key,'Procedural pivot from Idle_Loop frame 0'),fps=30,frames=last+1,
        seconds=round(last/30,5),vertical_range_cm=[round(h,3) for h in bounds],
        seam_cm=round(max(math.dist(a,b) for a,b in zip(samples[0],samples[-1])),4))
    assert info["seam_cm"] < .1, info
    print('CLIP',key,info,flush=True)
    stats[key]=info
    export('A_Source_'+key)
(out.parent/'measurements.json').write_text(json.dumps(stats,indent=2))
