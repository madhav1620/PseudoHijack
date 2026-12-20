"""Bake interchangeable cabin parts in centimetres. No per-seat textures or skeletons."""
import bpy, math, json
from mathutils import Matrix, Vector
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=root/'Saved/Passengers'
out.mkdir(parents=True,exist_ok=True)
stats={}

def rotate(name,axis,angle):
    b=rig.pose.bones[name]
    p=b.head.copy()
    b.matrix=Matrix.Translation(p)@Matrix.Rotation(math.radians(angle),4,axis)@Matrix.Translation(-p)@b.matrix
    bpy.context.view_layer.update()

def color(hexcode):
    if hexcode=='cloth': return (.45,.45,.45,0)
    return tuple((int(hexcode[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)

def oval(center,radius,code):
    start=len(points)
    for j in range(9):
        phi=math.pi*j/8
        for i in range(16):
            a=math.pi*i/8
            pos=(math.sin(phi)*math.cos(a),math.sin(phi)*math.sin(a),math.cos(phi))
            points.append(tuple(x+y*z for x,y,z in zip(center,radius,pos)))
            if j:
                k=start+16*j+i
                q=start+16*j+(i+1)%16
                faces.append((k-16,k,q,q-16)); tints.append(code)

def box(center,size,code,angle=0):
    n=len(points)
    for i in range(8):
        p=Vector([v*(.5 if (i>>j)&1 else -.5) for j,v in enumerate(size)])
        points.append(Vector(center)+Matrix.Rotation(math.radians(angle),3,'Y')@p)
    for f in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]:
        faces.append(tuple(n+i for i in f)); tints.append(code)

# Parts share a collar pivot at (0,0,133). The alpha channel marks tintable fabric.
for idx,name in enumerate(['Faiz','Leela','Joseph','Tara','Arjun','Meera']):
    female=idx%2==1
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.unit_settings.scale_length=.01
    bpy.ops.import_scene.gltf(filepath=str(root/f'ArtSource/Cast/{name}.glb'))
    rig,=[o for o in sc.objects if o.type=='ARMATURE']
    for side,sign in [('l',1),('r',-1)]:
        rotate('thigh_'+side,'X',-69)
        rotate('calf_'+side,'X',66)
        rotate('upperarm_'+side,'Y',sign*(78 if female else 76))
        rotate('upperarm_'+side,'X',[-14,-21,-25,-17,-14,-14][idx])
        rotate('lowerarm_'+side,'X',[-52,-48,-65,-45,-45,-45][idx])
        rotate('lowerarm_'+side,'Z',-sign*[44,35,29,49,35,35][idx])
    shift=Matrix.Rotation(math.pi/2,4,'Z')
    cut=151 if female else 155
    for head in [False,True]:
        if not head and idx>=4: continue
        points=[]; faces=[]; tints=[]
        for obj in rig.children:
            mesh=obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
            first=len(points)
            for v in mesh.vertices:
                p=shift@v.co
                p.z-=cut if head else cut-133
                if not head:
                    # Keep elbows inside the armrests. Shift the calves just beyond the cushion.
                    p.y*=.83
                    if p.z<68:
                        p.x+=max(0,min(1,(68-p.z)/19))*8
                        p.z-=max(0,min(1,(60-p.z)/45))*(9.5 if female else 4.65)
                points.append(p)
            for poly in mesh.polygons:
                z=obj.data.polygons[poly.index].center.z
                is_head=z>cut and abs(obj.data.polygons[poly.index].center.x)<13
                if head!=is_head: continue
                code=obj.data.materials[poly.material_index].name.split('_')[-1][:6]
                if code in ['343e49','51553a','182e4d','8ab4cb','742239','542032','a94629','464c32','66684b']: code='cloth'
                if head and code=='efebe1': code='674737'
                if head and code in ['271c19','241c1c','2b2322','bdbbb3','251c1b','2a1b1c']:
                    code=['302321','733e29','654b3c','201919','252227','473632'][idx]
                if head and code in ['c98963','ab6949','bf825d','a66749','b87e59','b87750']:
                    code=['935538','d79769','b57954','894c36','ac6547','d19773'][idx]
                faces.append(tuple(first+i for i in poly.vertices)); tints.append(code)
        if head:
            if idx in (0,3):
                for s in (-1,1):
                    oval((-1,s*10,14),(4,2.6,5),'18232e')
                    oval((-1,s*12,14),(3,1.2,3.6),'768799')
                oval((-1,0,23),(2.4,10.8,4.8),'18232e')
            if idx==4:
                oval((0,0,22),(13.3,11.7,9.7),'cloth')
                oval((10,0,20),(9,9,1.2),'cloth')
            if idx==5:
                oval((-8,0,12),(6.6,9.4,13),'473632')
        else:
            oval((0,0,130),(9.3,9.5,5.1),'cloth')
            if idx==0:
                # Cross-body satchel and brass closure.
                box((21,0,85),(16,28,15),'623e31')
                box((29,0,87),(2,27,11),'81533b')
                box((30.5,0,85),(1,5,4),'c6a776')
            if idx==2:
                for s in (-1,1):
                    box((35,s*8,102),(21,16,2),'283c51',-30)
                    box((34,s*8,103),(20,15,1.4),'e4dbc9',-30)
            if idx==3:
                oval((24,0,85),(12,16,8),'393749')
                oval((26,0,89),(9,14,5),'615978')
        label='SM_'+('Head' if head else 'Seat')+str(idx)
        data=bpy.data.meshes.new(label)
        data.from_pydata(points,[],faces)
        data.update()
        col=data.color_attributes.new(name='Palette',type='BYTE_COLOR',domain='CORNER')
        for f,code in zip(data.polygons,tints):
            f.use_smooth=len(f.vertices)<=4
            for i in f.loop_indices: col.data[i].color=color(code)
        obj=bpy.data.objects.new(label,data)
        sc.collection.objects.link(obj)
        bpy.context.view_layer.objects.active=obj
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.mesh.delete_loose()
        bpy.ops.mesh.remove_doubles(threshold=.0001)
        bpy.ops.object.mode_set(mode='OBJECT')
        mod=obj.modifiers.new('Cabin budget','DECIMATE')
        mod.ratio=min(1,(2250 if head else 2650)/sum(len(p.vertices)-2 for p in data.polygons))
        bpy.ops.object.modifier_apply(modifier=mod.name)
        uv=data.uv_layers.new(name='Planar')
        for f in data.polygons:
            axis=max(range(3),key=lambda i: abs(f.normal[i]))
            for i in f.loop_indices:
                v=data.vertices[data.loops[i].vertex_index].co
                uv.data[i].uv=(v[(axis+1)%3]/200+.5,v[(axis+2)%3]/200+.5)
        stats[label]=dict(triangles=sum(len(f.vertices)-2 for f in data.polygons),
                          bounds=[[round(fn(v.co[i] for v in data.vertices),2) for i in range(3)] for fn in (min,max)])
        print('PART',label,stats[label],flush=True)
        bpy.ops.export_scene.fbx(filepath=str(out/(label+'.fbx')),use_selection=True,object_types={'MESH'},
            axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',colors_type='SRGB')
(out/'parts.json').write_text(json.dumps(stats,indent=2))
