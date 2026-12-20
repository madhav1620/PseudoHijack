"""Blender background build of clothed mechanics proxies. No animation clips."""
from pathlib import Path
import bpy, math, sys, random, hashlib
from mathutils import Vector, Euler
from mathutils.kdtree import KDTree

HERE = Path(__file__).resolve().parent
CAST = {
    "Arjun": ("Male", "343e49", "bf825d", "241c1c", "ded6b6"),
    "Meera": ("Female", "a94629", "b87750", "251c1b", "efb16b"),
    "Faiz": ("Male", "51553a", "ab6949", "2b2322", "aa9a73"),
    "Leela": ("Female", "182e4d", "a66749", "271c19", "12abac"),
    "Joseph": ("Male", "8ab4cb", "b87e59", "bdbbb3", "e5ecee"),
    "Tara": ("Female", "742239", "c98963", "2a1b1c", "dfc8a5"),
}
PI=math.pi
sin,cos=math.sin,math.cos

def build(name):
    sex,cloth,skin,hair,accent=CAST[name]
    female=sex=="Female"
    rng=random.Random(name)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(HERE/'Base'/f'Superhero_{sex}_FullBody.gltf'))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    body=max((o for o in rig.children if o.type=='MESH'),key=lambda o:len(o.data.vertices))
    assert len(rig.data.bones)==65 and len(body.data.vertices)>7000
    eye=1.656 if female else 1.699
    arm=1.418 if female else 1.456
    wrist=.641 if female else .706
    mats={}
    def paint(color):
        if color not in mats:
            m=bpy.data.materials.new(name+'_'+color)
            m.diffuse_color=tuple((int(color[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
            m.use_nodes=True
            shader=m.node_tree.nodes.get("Principled BSDF")
            shader.inputs['Base Color'].default_value=m.diffuse_color
            shader.inputs['Roughness'].default_value=.78
            mats[color]=m
        return mats[color]

    # A closed coverage layer under the outer garment, including cuffs and shoes.
    trousers='202838' if name!='Meera' else '382f34'
    body.data.materials.clear()
    colors=[skin,cloth,trousers,'211f24',accent,hair,'eee8dc']
    colors.extend(['905c42','69635c'])
    for c in colors: body.data.materials.append(paint(c))
    for v in body.data.vertices:
        x,y,z=v.co
        if .17<z<.91:
            v.co.x+=.012*(x-math.copysign(.11,x))/.1
            v.co.y=.04+(y-.04)*1.12
        if abs(x)>.22 and abs(x)<wrist-.015 and abs(z-arm)<.14:
            v.co.y=.06+(y-.06)*1.17
            v.co.z=arm+(z-arm)*1.17
    body.data.update()
    for f in body.data.polygons:
        x,y,z=f.center
        hand=abs(x)>wrist-.006 and z>1.19
        face=(z>arm+.04 and abs(x)<.076) or z>arm+.105
        f.material_index=0 if hand or face else 1 if z>.95 else 2 if z>.14 else 3
        if .043<z<.069: f.material_index=6
        if wrist-.065<abs(x)<wrist-.032 and z>1.25: f.material_index=2
        if z>eye+.055 and (y>.004 or z>eye+.073): f.material_index=5
        if name in ('Arjun','Faiz') and eye-.123<z<eye-.077+abs(x)*.45 and abs(x)<.084 and y<-.022:
            f.material_index=7 if name=='Arjun' else (8 if z<eye-.092 else 5)
    for o in rig.children:
        if o==body: continue
        if o.name.startswith('Eyes'):
            o.data.materials.clear()
            o.data.materials.append(paint('eadccb'))
        if o.name.startswith('Eyebrows'):
            o.data.materials.clear()
            o.data.materials.append(paint(hair))
    for o in rig.children:
        for layer in list(o.data.color_attributes): o.data.color_attributes.remove(layer)
    body.name=name+'_Base'
    rig.name=name+'_Rig'
    # Transfer fitted fabric weights from nearest body vertex. Props can be pinned to a bone.
    tree=KDTree(len(body.data.vertices))
    for v in body.data.vertices: tree.insert(v.co,v.index)
    tree.balance()
    vertices=[]; faces=[]; tints=[]; pins=[]
    def add(p,bone):
        vertices.append(tuple(p)); pins.append(bone)
        return len(vertices)-1
    def face(ids,c):
        faces.append(ids); tints.append(c)
    def rings(rows,c,bone=None):
        loops=[[add(p,bone) for p in row] for row in rows]
        for lo,hi in zip(loops,loops[1:]):
            for j in range(len(lo)):
                k=(j+1)%len(lo)
                face([lo[j],lo[k],hi[k],hi[j]],c)
        face(loops[0][::-1],c); face(loops[-1],c)
    def oval(p,r,c,bone='Head',rot=(0,0,0),n=10):
        R=Euler(rot).to_matrix()
        rows=[]
        for i in range(7):
            a=(i/6-.5)*3.08
            rows.append([Vector(p)+R@Vector((r[0]*cos(a)*cos(2*PI*j/n),r[1]*cos(a)*sin(2*PI*j/n),r[2]*sin(a))) for j in range(n)])
        rings(rows,c,bone)
    def box(p,r,c,bone=None,tilt=0):
        R=Euler((0,tilt,0)).to_matrix()
        rings([[Vector(p)+R@Vector((i*r[0],j*r[1],k*r[2])) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in [-1,1]],c,bone)
    def loft(rows,c):
        rings([[(w*cos(j*PI/16),y+d*sin(j*PI/16),z) for j in range(32)] for z,w,d,y in rows],c)

    wide=1.09 if name=='Faiz' else 1
    hem=.72 if name=='Meera' else .927
    torso=[(hem,.242 if name=='Meera' else .212,.17,.026),(1.02,.195,.153,.023),
           (1.15,.174 if female else .19,.145,.008),(1.3,.192 if female else .218,.17,.006),
           (arm-.045,.218 if female else .259,.163,.022),(arm+.053,.19 if female else .225,.113,.046),
           (arm+.081,.079,.085,.033)]
    torso=[(z,w*wide,d,y) for z,w,d,y in torso]
    if female:
        torso=[(z,w,d+(.018 if z==1.3 else 0),y) for z,w,d,y in torso]
    loft(torso,cloth)
    if name not in ('Leela','Tara'):
        loft([(arm+.019,.13,.139,.043),(arm+.082,.109,.123,.046),(arm+.098,.092,.103,.045)],cloth)
    # Thin pocket and strap panels follow the fabric curvature instead of floating.
    def panel(x0,z0,x1,z1,width,color):
        rows=[]
        for j in range(17):
            u=j/16
            x=x0+(x1-x0)*u
            z=z0+(z1-z0)*u
            for a,b in zip(torso,torso[1:]):
                if a[0]<=z<=b[0]:
                    t=(z-a[0])/(b[0]-a[0])
                    _,w,d,y=[a[k]+t*(b[k]-a[k]) for k in range(4)]
                    row=[]
                    for off,depth in [(-width,-.012),(width,-.012),(width,-.004),(-width,-.004)]:
                        px=x+off
                        row.append((px,y-d*math.sqrt(max(0,1-(px/w)**2))+depth,z))
                    rows.append(row)
                    break
        rings(rows,color)
    # Narrow seam lines follow the garment profile.
    def front(z):
        for a,b in zip(torso,torso[1:]):
            if a[0]<=z<=b[0]:
                t=(z-a[0])/(b[0]-a[0])
                return (a[3]-a[2])*(1-t)+(b[3]-b[2])*t
        return -.08
    for i in range(6):
        z=1.005+i*.079
        if name not in ('Meera','Tara'): oval((0,front(z)-.003,z),(.006,.004,.006),accent,None,n=8)
    for s in [-1,1]:
        if name not in ('Meera','Tara'):
            box((s*.049,-.092,arm+.005),(.03,.013,.06),cloth,'spine_03',s*.55)
    for sign,side in ((1,'l'),(-1,'r')):
        cuff='242f43' if name=='Faiz' and sign<0 else cloth
        axis=.05 if female else .067
        rows=[]
        for shift,radius in [(-.069,.053),(.023,.042)]:
            rows.append([((wrist+shift)*sign,axis+radius*cos(j*PI/8),arm+sign*radius*sin(j*PI/8)) for j in range(16)])
        rings(rows,cuff,'lowerarm_'+side)
    if name=='Arjun':
        box((.18,.103,1.501),(.045,.077,.018),accent,'clavicle_l',.16)
        for i in range(4): box((.15+i*.018,.181,1.505),(.002,.002,.009),cloth,'clavicle_l')
    if name=='Faiz':
        for s in [-1,1]:
            panel(s*.105,1.211,s*.105,1.316,.046,'464c32')
            panel(s*.105,1.294,s*.105,1.324,.05,'66684b')
    if name=='Joseph':
        panel(.098,1.218,.098,1.304,.045,'759ab6')
        box((.113,-.151,1.314),(.005,.005,.027),'253c51','spine_03')
        for z in (1.008,1.085,1.162,1.239,1.316,1.393):
            for a,b in zip(torso,torso[1:]):
                if a[0]<=z<b[0]:
                    t=(z-a[0])/(b[0]-a[0])
                    row=[a[k]+t*(b[k]-a[k]) for k in range(4)]
                    loft([(z+v,row[1]+.002,row[2]+.002,row[3]) for v in [-.002,.002]],'618caa')
        for x in [-.07,0,.07]:
            for a,b in zip(torso[:5],torso[1:6]):
                p=Vector((x,a[3]-a[2]*math.sqrt(1-(x/a[1])**2)-.002,a[0]))
                q=Vector((x,b[3]-b[2]*math.sqrt(1-(x/b[1])**2)-.002,b[0]))
                oval((p+q)/2,(.002,.003,(p-q).length*.53),'d1e5e9',None,(-math.atan2(q.y-p.y,q.z-p.z),0,0),6)
    if name=='Leela':
        oval((0,.022,arm+.063),(.106,.114,.046),accent,'neck_01')
        panel(.079,1.284,.028,1.47,.022,accent)
        panel(-.094,1.31,-.094,1.327,.027,'d9ba86')
    if name=='Tara':
        oval((0,.079,arm-.009),(.154,.147,.119),cloth,'spine_03')
        oval((0,.019,arm+.049),(.118,.129,.057),'542032','spine_03')
        for s in [-1,1]:
            panel(s*.051,1.226,s*.04,1.409,.003,accent)
    if name=='Meera':
        box((.181,-.021,.886),(.082,.138,.114),'856144','pelvis')
        box((.184,-.158,.93),(.082,.011,.049),'af8a60','pelvis')
        panel(.165,.945,-.119,1.459,.016,'65432e')
        for i in range(6):
            for s in [-1,1]:
                z=.97+.078*i
                if abs(s*.049-(.165-.284*(z-.945)/.514))>.032:
                    box((s*.049,front(z)+.001,z),(.009,.005,.009),accent,None,.78)
    # Hair profiles and facial read at third-person scale.
    oval((0,.018,eye+.055),(.089,.11,.062 if name=='Faiz' else .073),hair,n=20)
    oval((0,.068,eye+.007),(.088,.07,.097),hair,n=18)
    if name=='Arjun':
        for i in range(11):
            oval(((i-5)*.012,-.045,eye+.087+rng.uniform(-.012,.012)),(.028,.059,.026),hair,rot=(.21,-.27,.84),n=12)
    if name in ('Joseph','Tara'):
        for i in range(32):
            a=i*2.4
            r=.096 if name=='Tara' else .084
            oval((r*cos(a),.019+r*sin(a),eye+.063+rng.uniform(-.024,.039)),(.031,.033,.033),hair)
        if name=='Tara':
            for s in [-1,1]:
                for i in range(5): oval((s*.093,.04,eye+.038-i*.028),(.034,.053,.034),hair)
    if name=='Meera':
        for i in range(11):
            oval((.088+.032*sin(i*.26),.086-.022*i,eye-.012-i*.028),(.031,.048,.044),hair,'Head' if i<4 else 'spine_03',rot=(.4,.24*(-1)**i,0))
    if name=='Leela': oval((0,.151,eye+.044),(.074,.072,.068),hair,n=16)
    if name=='Joseph':
        for s in [-1,1]:
            for v in [-1,1]:
                box((s*.038,-.099,eye+v*.021),(.032,.002,.002),'303747','Head')
                box((s*.038+v*.032,-.099,eye),(.002,.002,.021),'303747','Head')
            box((s*.073,-.043,eye+.006),(.002,.057,.002),'303747','Head')
            oval((s*.018,-.106,eye-.057),(.025,.009,.009),'efebe1',rot=(0,s*.19,0))
        box((0,-.107,eye+.004),(.009,.002,.002),'303747','Head')
    # Keep facial accents on the skinned surface.
    for s in [-1,1]:
        oval((s*(.035 if female else .033),-.075 if female else -.080,eye),(.006,.002,.006),'281f1d',n=12)
    if female:
        for s in [-1,1]:
            oval((s*.087,.003,eye-.032),(.006,.007,.01),'dfa956')

    mesh=bpy.data.meshes.new(name+'_Details')
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    details=bpy.data.objects.new(name+'_Details',mesh)
    bpy.context.collection.objects.link(details)
    details.parent=rig
    details.modifiers.new('Skin','ARMATURE').object=rig
    palette=list(dict.fromkeys(tints))
    for color in palette: mesh.materials.append(paint(color))
    for poly,color in zip(mesh.polygons,tints):
        poly.material_index=palette.index(color)
        poly.use_smooth=True
    groups={b.name:details.vertex_groups.new(name=b.name) for b in rig.data.bones}
    for index,(p,bone) in enumerate(zip(vertices,pins)):
        if bone:
            groups[bone].add([index],1.,'REPLACE')
        else:
            _,nearest,_=tree.find(p)
            for w in body.data.vertices[nearest].groups:
                groups[body.vertex_groups[w.group].name].add([index],w.weight,'REPLACE')
    bpy.ops.object.select_all(action='DESELECT')
    for o in [rig,*rig.children]: o.select_set(True)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.gltf(filepath=str(HERE/(name+'.glb')),export_format='GLB',
        use_selection=True,export_animations=False,export_skins=True,export_cameras=False,export_lights=False)
    print('BUILT',name)

for line in (HERE/'base.sha256').read_text().splitlines():
    digest,file=line.split()
    assert hashlib.sha256((HERE/'Base'/file).read_bytes()).hexdigest()==digest,file
for name in (sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else CAST):
    build(name)
