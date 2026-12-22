"""Original AAJ 406 interior modules. Blender units are centimetres, +X faces the seated passenger's knees."""
import bpy, bmesh, math
from pathlib import Path
from mathutils import Matrix, Vector
from math import sin, cos, pi
from functools import lru_cache

out = Path(__file__).resolve().parents[2]/'Saved/Row09'
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.scale_length = .01
ink='101926'
edge='273948'
shell='344b62'
blue='223c56'
cloth='315476'
trim='48969e'
mist='93abb7'
alloy='788b96'
gold='b5894e'
cream='dbd7c3'
black='080e16'

@lru_cache(None)
def rgba(code, rough):
    return tuple((int(code[i:i+2],16)/255)**2.2 for i in (0,2,4))+(rough,)

def start():
    global bm, palette, uv
    bm=bmesh.new()
    palette=bm.loops.layers.color.new('Finish')
    uv=bm.loops.layers.uv.new('Woven')

def paint(f, code, rough, fabric):
    major=max(range(3),key=lambda i:abs(f.normal[i]))
    for loop in f.loops:
        v=loop.vert.co
        loop[palette]=rgba(code,rough)
        # Solids sample the white corner of the woven tile.
        loop[uv].uv=(v[(major+1)%3]/12,v[(major+2)%3]/12) if fabric else (.03125,.03125)

def part(pos,size,code,r=0,rot=(0,0,0),rough=.62,fabric=False,n=2):
    from mathutils import Euler
    m=Euler(tuple(math.radians(k) for k in rot)).to_matrix()
    existing=set(bm.faces) if r else None
    verts=[bm.verts.new(Vector(pos)+m@Vector(tuple((.5 if i&(1<<j) else -.5)*size[j] for j in range(3)))) for i in range(8)]
    for face in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]:
        bm.faces.new([verts[i] for i in face])
    faces=set(f for v in verts for f in v.link_faces)
    if r:
        edges=set(e for v in verts for e in v.link_edges)
        bmesh.ops.bevel(bm,geom=list(edges)+verts,offset=min(r,min(size)*.48),segments=n,profile=.5,affect='EDGES')
        # Parts do not share vertices. Enumerate only the newly added faces.
        faces=set(bm.faces)-existing
    for f in faces:
        f.normal_update()
        f.smooth=bool(r)
        paint(f,code,rough,fabric)

def cylinder(pos,r,depth,code,axis='Z',rough=.44,count=16):
    rot=Matrix.Rotation(pi/2,4,'Y' if axis=='X' else 'X') if axis!='Z' else Matrix.Identity(4)
    verts=bmesh.ops.create_cone(bm,cap_ends=True,segments=count,radius1=r,radius2=r,depth=depth,
        matrix=Matrix.Translation(pos)@rot)['verts']
    for f in set(f for v in verts for f in v.link_faces):
        f.normal_update()
        f.smooth=len(f.verts)==4
        paint(f,code,rough,False)

def finish(label):
    finishes={tuple(loop[palette]) for f in bm.faces for loop in f.loops}
    print('Distinct finishes',len(finishes))
    assert len(finishes)>=6, label
    bm.normal_update()
    mesh=bpy.data.meshes.new(label)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    obj=bpy.data.objects.new(label,mesh)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    weighted=obj.modifiers.new('Broad panel normals','WEIGHTED_NORMAL')
    weighted.weight=75
    bpy.ops.object.modifier_apply(modifier=weighted.name)
    print('ROW09', label, sum(len(f.vertices)-2 for f in mesh.polygons),tuple(obj.dimensions),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out/(label+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',colors_type='SRGB')

start()
# Rail mounts and cantilever supports, with clearance for bags.
for s in (-1,1):
    y=s*20
    part((0,y,2.1),(72,5,3),edge,.8)
    for x in (-25,24):
        part((x,y,5),(13,6,5),ink,1)
        part((x*.81,y,24),(6,4,40),alloy,1,(0,-x*.55,0),.34)
        cylinder((x*.64,y,42),4.2,5,edge,'Y')
    part((0,y,43),(69,5,7),edge,1.5)
part((3,0,48),(71,59,7),ink,3)
part((4,0,54.5),(69,57,13),blue,5,rough=.93,fabric=True,n=4)
part((4,0,58),(68,57.3,1.1),trim,.5)
part((4,0,59.6),(67.8,57,5.5),cloth,2.6,rough=.93,fabric=True,n=3)
# The back is reclined seven degrees. All bezels and stitches follow its local frame.
def back(x,y,h,d,w,t,code,r=0,angle=0,rough=.65,fabric=False,n=2):
    p=Vector((-31,0,89))+Matrix.Rotation(math.radians(-7),3,'Y')@Vector((x,y,h-89))
    part(p,(d,w,t),code,r,(angle,-7,0),rough,fabric,n)

back(-1,0,98,13,59,111,shell,6,n=4)
back(3,0,100,8,58.6,104,trim,3.8,n=3)
back(7,0,99,12,57.8,104,blue,5.6,rough=.92,fabric=True,n=4)
back(12,0,98,7,41,76,cloth,3.4,rough=.96,fabric=True,n=3)
for s in (-1,1):
    back(13,s*23.5,99,10,9.4,76,blue,4.5,rough=.91,fabric=True,n=3)
    back(16.9,s*19.7,99,1,1.05,65,trim,.44)
    for i in range(21):
        back(15.65,s*18,70+i*2.8,.28,.23,1.45,'70a4ae')
    for x in range(-14,32,3):
        part((x,s*20,62.39),(1.9,.26,.12),'7496a3')
for z in (74,86,98,110,122):
    back(15.48,0,z,.35,35,.46,'182f46')
    back(15.55,0,z+.45,.32,35,.24,'50718a')
# Side bolsters, folded antimacassar and the original three-feather mark.
back(8,0,139,18,57,36,ink,8,n=4)
back(13,0,139,14,55,34,blue,6.6,rough=.95,fabric=True,n=4)
for s in (-1,1):
    back(17,s*23.5,140,6,9.6,28,ink,2.75,n=3)
    back(19,s*23.5,140,12.8,9.8,30,blue,4.65,rough=.94,fabric=True,n=5)
    back(23,s*20.1,140,1.25,1.35,23,trim,.6,n=3)
back(19.2,0,145,3.8,35,23,mist,1.8,rough=.9,fabric=True,n=3)
back(20.99,0,136,.36,32,.48,'496675')
for i in range(3):
    back(21.2,0,142.5+2.35*i,.45,9-i*1.6,1.32,'18384c',.16,27)
# Back shell, stowed tray, recessed latch and literature pocket.
back(-7,0,137,5,54,34,edge,2.4,n=3)
back(-9,0,138,2.4,45,24,ink,1.1)
back(-10,0,138,1.2,42,21,'192f43',.55)
for i in range(3):
    back(-10.7,0,136+2*i,.3,8-i*1.35,1.1,gold,.12,-27)
back(-7.6,0,103,3,49,37,ink,1.4)
back(-9.3,0,103,2.8,46.5,34.5,'73899b',1.3)
back(-10.6,0,103,1.2,44,32,'50677b',.56)
back(-11,0,117,2,10,5,ink,.95)
back(-12,0,117,1.6,8,2.6,mist,.7,rough=.33)
for s in (-1,1):
    back(-9,s*25,91,3,2,28,alloy,.9,rough=.35)
    back(-10,s*24,79,2,4,4,ink,.9)
back(-8,0,65,4,44,25,ink,1.9)
back(-10,-5,71,1.2,24,20,cream,.4,-5)
back(-10.8,-5,77,1,23,3.2,'8b3c3e',.25,-5)
back(-10.6,0,63,3.3,44,21,blue,1.5,rough=.92,fabric=True)
back(-12,0,73,2,44,2.4,edge,.9)
for i in range(11):
    back(-12.2,-19+i*3.8,63,.3,.45,15,'4d7085',0,17)
finish('SM_MonsoonSeat')

start()
part((-15,0,62),(9,5,27),edge,2,(0,-18,0))
part((0,0,74),(73,6,8.7),edge,2.8,n=3)
part((0,0,76.4),(73,6.4,2.6),alloy,1.25,rough=.31)
part((-1,0,79),(69,6.7,4.2),ink,2,rough=.75,n=3)
part((24,0,81),(14,4.9,.8),edge,.38)
for x in (20,24,28):
    cylinder((x,0,81.52),1.35,.38,alloy)
    cylinder((x,0,81.74),.96,.12,trim if x==24 else black)
for y in (-3,3):
    cylinder((-26,y,73),3.5,.75,alloy,'Y')
    cylinder((-26,y,73),2,.9,ink,'Y')
    part((24,y,74),(8,.52,1.15),gold,.25)
finish('SM_MonsoonArm')
"""Window, luggage bin and passenger service panel for a single 130 cm bay."""
# The cabin interior faces Blender -Y. UE's FBX conversion reflects the Y axis.
start()
def panel(x,y,z,w,d,h,c,r=0,tilt=0,rough=.66):
    part((x,-y,z),(w,d,h),c,r,(-tilt,0,0),rough)

panel(0,1,145,129.6,2,288,'7d919e',.9)
panel(0,3,59,129.4,4,111,'506578',1.8)
panel(0,6,8,129,7,14,edge,2)
panel(0,6,104,128,6,9,alloy,2)
panel(0,7,109,128,6,1.25,'b2d9e5',.58,rough=.24)
panel(0,7,251,129.4,7,76,mist,3,-10)
# Curved window reveal with a recessed blue hour horizon. No lights or collision in the glass.
def ring(width,height,y):
    def rounded(k):
        return math.copysign(abs(k)**.68,k)
    return [bm.verts.new((width*.5*rounded(cos(i*pi/24)),-y,161+height*.5*rounded(sin(i*pi/24)))) for i in range(48)]
last=None
for w,h,y,c in [(88,117,1,ink),(81,111,5,mist),(78,108,8,'c1cbd1'),(71,101,10,'93acbd'),
                (67,97,10.4,'bacad5'),(65,95,10,edge),(62,92,7,'364d61'),(58,88,4,ink)]:
    curr=ring(w,h,y)
    if last:
        for i in range(48):
            face=bm.faces.new([last[i-1],last[i],curr[i],curr[i-1]])
            face.normal_update()
            face.smooth=True
            paint(face,c,.49,False)
    last=curr
sky=[(-44,'152c4c'),(-27,'365575'),(-10,'69849e'),(-7,'b79487'),(-5,'edc59e'),
    (0,'b6c8cb'),(12,'779cb8'),(29,'3a688f'),(44,'204367')]
for (z0,c0),(z1,c1) in zip(sky,sky[1:]):
    # Overscan behind the recessed bezel so the rounded corners mask the horizon.
    f=bm.faces.new([bm.verts.new((x,-3.9,161+z)) for x,z in [(-31,z0),(31,z0),(31,z1),(-31,z1)]])
    for loop,c in zip(f.loops,[c0,c0,c1,c1]):
        loop[palette]=tuple(v*.14 for v in rgba(c,.22)[:3])+(.22,)
        loop[uv].uv=(.03125,.03125)
panel(0,8.3,204,37,5,7,edge,2)
panel(0,11,202,18,3,3,mist,1.2)
# Service spine beneath the existing bin and reading lights.
panel(0,140,315,129.6,131,12,'677e91',5)
panel(0,140,309,127,78,5,edge,2)
panel(0,140,306,121,66,4,'8198a8',1.85)
for x in (-38,0,38):
    panel(x,140,304,34,54,4,shell,1.8)
    for y,r in [(129,7.5),(151,6.2)]:
        for radius,z,c in [(r+1.5,302,ink),(r,301,alloy),(r-1,300,cream if y==129 else black)]:
            cylinder((x,-y,z),radius,1.3,c,'Z',.17 if c==cream else .46,24)
        if y==151: cylinder((x,-y,299),3.4,2,mist)
    for j in range(7):
        panel(x-11+j*3.65,166,301.8,1.25,5,1.3,ink,.5)
# Satin overhead face, recessed release handle and illuminated row identifier.
panel(0,215,342,129,14,55,'3f566c',5,8)
panel(0,220,343,127,8,49,mist,3.6,8)
panel(0,225,331,33,5,8,edge,2)
panel(0,228,332,25,3,3.5,'97afbb',1.35)
panel(0,222,315,126,4,2,'e9c18f',.9,rough=.17)
panel(41,225,345,37,6,23,ink,2)
for k,segments in enumerate(('abcdef','abcdfg')):
    x=34.5+k*13
    for a,dx,dz in [('a',0,7),('b',4,3.5),('c',4,-3.5),('d',0,-7),('e',-4,-3.5),('f',-4,3.5),('g',0,0)]:
        if a in segments:
            panel(x+dx,228.3,345+dz,1.7 if dx else 8,.9,6.6 if dx else 1.7,'cfdddb',.35,rough=.2)
finish('SM_MonsoonBay')

# Repeating twill swatch in real centimetres. The white corner is reserved for non-cloth surfaces.
tile=bpy.data.images.new('Twill',width=256,height=256,alpha=False)
pixels=[]
for y in range(256):
    for x in range(256):
        direction=1 if (x//32)%2 else -1
        warp=((x+direction*y)%12)/12
        value=.58+.22*math.sin(warp*pi)+.09*cos(x*pi/2)+.07*sin(y*pi)
        if x<16 and y>=240: value=1
        pixels.extend([value,value,value,1])
tile.pixels=pixels
tile.filepath_raw=str(out/'T_MonsoonTwill.png')
tile.file_format='PNG'
tile.save()
