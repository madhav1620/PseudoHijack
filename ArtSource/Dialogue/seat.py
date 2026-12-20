"""Seat a copy of Tara and author facial targets for the temporary witness shot."""
import bpy, math
from pathlib import Path
from mathutils import Matrix, Vector
root=Path(__file__).resolve().parents[2]
out=root/'Saved/Dialogue'
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.scale_length=.01
bpy.ops.import_scene.gltf(filepath=str(root/'ArtSource/Cast/Tara.glb'))
rig,=[o for o in sc.objects if o.type=='ARMATURE']
rig.name='Armature'
def rotate(name,axis,angle):
    b=rig.pose.bones[name]
    p=b.head.copy()
    b.matrix=Matrix.Translation(p)@Matrix.Rotation(math.radians(angle),4,axis)@Matrix.Translation(-p)@b.matrix
    bpy.context.view_layer.update()
for side,sign in [('l',1),('r',-1)]:
    rotate('thigh_'+side,'X',-69)
    rotate('calf_'+side,'X',66)
    rotate('upperarm_'+side,'Y',sign*74)
    rotate('upperarm_'+side,'X',-19)
    rotate('lowerarm_'+side,'X',-51)
    rotate('lowerarm_'+side,'Z',-sign*43)
rotate('spine_02','Z',12)
rotate('Head','Z',35)
head=rig.pose.bones['Head'].matrix@rig.data.bones['Head'].matrix_local.inverted()
shift=Matrix.Translation(Vector((0,0,-20)))@Matrix.Rotation(math.pi/2,4,'Z')
def sat(t): return min(1.,max(0.,t))
def paint(code):
    m=bpy.data.materials.new('Witness_'+code)
    m.diffuse_color=tuple((int(code[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=m.diffuse_color
    bs.inputs['Roughness'].default_value=.74
    return m
verts=[]; faces=[]; ids=[]; materials=[]
shapes={n:[] for n in ['Speak','Round','Blink','Concern','Nod']}
def add(co,typ):
    verts.append(shift@co)
    p=head.inverted()@co
    x,y,z=p
    a=abs(x)
    near=sat((8-a)/3)*sat((-y-3)/2)
    mouth=sat((3.2-a)/2.2)*sat(1-abs(z-158.4)/2.9)*sat((-y-5)/1.5)
    eye=sat((2.8-abs(a-3.45))/.6)*sat((1.8-abs(z-165.42))/.85)*sat((-y-4)/1.7)
    jaw=near*sat((158.41-z)/.33)*sat((z-151)/3)
    if typ=='eyes' or (typ=='details' and eye>.5): eye=1
    brow=1 if typ=='brows' else 0
    if typ=='brows': eye=0
    if typ=='inside': jaw=mouth=eye=0
    delta={'Speak':Vector((0,.48*jaw,-1.72*jaw+.23*mouth)),
           'Round':Vector((-.22*x*mouth,-.83*mouth,0)),
           'Blink':Vector((0,.15*eye,(165.37-z)*eye)),
           'Concern':Vector((0,0,brow*(1.08-.21*a))),
           'Nod':(Matrix.Rotation(.087,3,'X')@(p-Vector((0,0,155)))+Vector((0,0,155))-p)*sat((z-150)/5)}
    if typ=='inside':
        span=math.sqrt(max(0,1-(x/2.32)**2))
        delta['Speak']=Vector((0,0,-.68+(.75 if z>158.42 else -.75)*span))
        delta['Round']=Vector((-.28*x,-.97,0))
    for name,d in delta.items(): shapes[name].append(shift@(co+head.to_3x3()@d))
lip=paint('944536')
inner=paint('2c111b')
for obj in list(rig.children):
    typ='eyes' if obj.name.startswith('Eyes') else 'brows' if obj.name.startswith('Eye') else 'details' if 'Details' in obj.name else 'body'
    mesh=obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.copy()
    first=len(verts)
    for v in mesh.vertices: add(v.co,typ)
    for f in mesh.polygons:
        m=obj.data.materials[f.material_index]
        if m.name.endswith(('742239','542032')): m.diffuse_color=(.60,.27,.028,1); m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
        x,y,z=head.inverted()@f.center
        if typ=='body' and -y>7.25 and abs(x)<2.65 and 157.48+.22*abs(x)<z<159.34-.23*abs(x): m=lip
        if m not in materials: materials.append(m)
        faces.append(tuple(first+i for i in f.vertices))
        ids.append(materials.index(m))
# Recessed inner mouth behind the lip loops.
materials.append(inner)
for j in range(2):
    for i in range(17):
        x=(i-8)*.29
        add(head@Vector((x,-9.29+.216*x*x,158.42+(2*j-1)*.07*math.sqrt(max(0,1-(x/2.32)**2)))),'inside')
        if i and j:
            n=len(verts)-1
            faces.append((n-18,n-17,n,n-1)); ids.append(len(materials)-1)
data=bpy.data.meshes.new('SeatedWitness')
data.from_pydata(verts,[],faces)
for m in materials: data.materials.append(m)
for f,k in zip(data.polygons,ids): f.material_index=k; f.use_smooth=True
uv=data.uv_layers.new(name='WitnessUV')
for f in data.polygons:
    axis=max(range(3),key=lambda i: abs(f.normal[i]))
    for i in f.loop_indices:
        v=data.vertices[data.loops[i].vertex_index].co
        uv.data[i].uv=(v[(axis+1)%3]/200+.5,v[(axis+2)%3]/200+.5)
obj=bpy.data.objects.new('Witness',data)
sc.collection.objects.link(obj)
for child in list(rig.children): bpy.data.objects.remove(child,do_unlink=True)
bpy.data.objects.remove(rig,do_unlink=True)
bpy.ops.object.armature_add()
rig=bpy.context.object
rig.name='Armature'
rig.data.bones[0].name='root'
obj.vertex_groups.new(name='root').add(list(range(len(verts))),1,'REPLACE')
obj.parent=rig
obj.modifiers.new('Skin','ARMATURE').object=rig
obj.shape_key_add(name='Basis')
for name,coords in shapes.items():
    key=obj.shape_key_add(name=name,from_mix=False)
    key.value=0
    for v,p in zip(key.data,coords): v.co=p
print('FACE',shift@head@Vector((0,-8,162)),min(p.z for p in verts),flush=True)
bpy.ops.export_scene.fbx(filepath=str(out/'SK_TaraSeat.fbx'),object_types={'ARMATURE','MESH'},
    axis_forward='-Y',axis_up='Z',use_mesh_modifiers=False,add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE')
sc.render.engine='BLENDER_WORKBENCH'
sc.display.shading.color_type='MATERIAL'
sc.display.shading.show_specular_highlight=False
sc.world=bpy.data.worlds.new('Slate')
sc.world.color=(.045,.07,.105)
sc.view_settings.view_transform='Standard'
aim=shift@head@Vector((0,-8,162))
bpy.ops.object.camera_add(location=aim+Vector((72,70,2)))
sc.camera=bpy.context.object
sc.camera.rotation_euler=(aim-sc.camera.location).to_track_quat('-Z','Y').to_euler()
sc.camera.data.lens=85
sc.render.resolution_x=sc.render.resolution_y=420
for name in ['Rest','Speak','Blink']:
    for n in shapes: obj.data.shape_keys.key_blocks[n].value=0
    if name!='Rest': obj.data.shape_keys.key_blocks[name].value=1
    bpy.context.view_layer.update()
    sc.render.filepath=str(out/(name+'.png'))
    bpy.ops.render.render(write_still=True)
