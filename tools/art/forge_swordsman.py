"""Generate the original meter-scale swordsman in Blender's background mode."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Quaternion, Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
out = Path(sys.argv[sys.argv.index("--")+1]).resolve()
palette = {}
def material(name, color, metal=0., rough=.63):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    shader=m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value=(*color,1)
    shader.inputs["Metallic"].default_value=metal
    shader.inputs["Roughness"].default_value=rough
    palette[name]=m
material("Midnight wool",(.033,.069,.102))
material("Tunic",(.083,.17,.21))
material("Leather",(.102,.06,.041))
material("Dark steel",(.16,.22,.26),.86,.28)
material("Silver",(.62,.74,.77),.91,.22)
material("Amber",(.68,.42,.14),.85,.26)
material("Sea silk",(.075,.40,.42))
material("Skin",(.85,.58,.44))
material("Hair",(.042,.037,.054))
material("Eyelash",(.033,.027,.034))
material("Eye white",(.90,.87,.79))
material("Iris",(.075,.23,.24))
material("Lips",(.54,.27,.23))
material("Tongue",(.60,.20,.22))
keys=list(palette)

class Mesh:
    def __init__(self):
        self.v=[]; self.faces=[]; self.mats=[]; self.bones=[]; self.labels=[]
    def rings(self, rings, mat, bone, label="", sides=14):
        offset=len(self.v)
        for x,y,z,rx,ry in rings:
            for i in range(sides):
                t=2*math.pi*i/sides
                self.v.append((x+rx*math.cos(t),y+ry*math.sin(t),z))
                self.bones.append(bone); self.labels.append(label)
        for j in range(len(rings)-1):
            for i in range(sides):
                a=offset+j*sides+i; b=offset+j*sides+(i+1)%sides
                self.faces.append((a,b,b+sides,a+sides)); self.mats.append(mat)
        for row,reverse in [(0,True),(len(rings)-1,False)]:
            f=list(range(offset+row*sides,offset+(row+1)*sides))
            self.faces.append(tuple(reversed(f) if reverse else f)); self.mats.append(mat)
    def gem(self,p,scale,mat,bone,label="",sides=12):
        x,y,z=p; sx,sy,sz=scale
        levels=[(-1,.06),(-.73,.67),(-.28,.96),(.29,.96),(.73,.67),(1,.06)]
        self.rings([(x,y,z+h*sz,sx*k,sy*k) for h,k in levels],mat,bone,label,sides)
    def limb(self,a,b,radius,mat,bone,ratio=.76,sides=12):
        off=len(self.v); axis=Vector(b)-Vector(a)
        self.rings([(0,0,z*axis.length,radius*r,radius*r*.9) for z,r in [(0,.8),(.13,1),(.72,ratio+.07),(1,ratio)]],mat,bone,sides=sides)
        rotation=Vector((0,0,1)).rotation_difference(axis.normalized())
        self.v[off:]=[tuple(Vector(a)+rotation@Vector(v)) for v in self.v[off:]]
    def object(self,name):
        mesh=bpy.data.meshes.new(name);mesh.from_pydata(self.v,[],self.faces);mesh.update()
        obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj)
        for m in palette.values():mesh.materials.append(m)
        for poly,mat in zip(mesh.polygons,self.mats):
            poly.material_index=keys.index(mat);poly.use_smooth=mat not in ["Amber","Silver"]
        uv=mesh.uv_layers.new(name="Surface")
        for polygon in mesh.polygons:
            for loop in polygon.loop_indices:
                x,y,z=self.v[mesh.loops[loop].vertex_index]
                if name=="Face":
                    uv.data[loop].uv=(.5+x/.32,(z-1.52)/.34)
                else:
                    uv.data[loop].uv=(.5+math.atan2(y,x)/math.tau,z/1.88)
        for bone in sorted(set(self.bones)):
            vg=obj.vertex_groups.new(name=bone)
            vg.add([i for i,b in enumerate(self.bones) if b==bone],1.,"REPLACE")
        return obj

body=Mesh(); face=Mesh(); armor=Mesh()
bones={}
def bone(name,start,end,parent=None):bones[name]=(start,end,parent)
for n,z,e,parent in [('Root',0,.08,None),('Hips',.84,1.00,'Root'),('Spine',1.,1.18,'Hips'),('Chest',1.18,1.34,'Spine'),('UpperChest',1.34,1.48,'Chest'),('Neck',1.48,1.55,'UpperChest'),('Head',1.55,1.84,'Neck')]:
    bone(n,(0,0,z),(0,0,e),parent)
body.rings([(0,0,.80,.185,.124),(0,0,.96,.152,.105),(0,0,1.12,.158,.105),(0,0,1.30,.208,.132),(0,0,1.42,.216,.115),(0,0,1.48,.093,.089)],"Midnight wool","Spine")
body.rings([(0,-.006,1.42,.113,.096),(0,-.006,1.48,.104,.09),(0,-.006,1.515,.087,.088)],"Tunic","UpperChest")
body.rings([(0,0,.946,.169,.116),(0,0,.975,.168,.119),(0,0,.992,.16,.114)],"Leather","Hips")
body.gem((0,-.119,.972),(.030,.009,.023),"Amber","Hips",sides=6)
body.gem((0,-.005,1.51),(.068,.059,.075),"Skin","Neck")
for sign,side in [(1,"Left"),(-1,"Right")]:
    def v(x,y,z):return (sign*x,y,z)
    hip=v(.105,0,.88);knee=v(.113,-.015,.49);ankle=v(.112,0,.105)
    shoulder=v(.177,0,1.42);elbow=v(.455,0,1.42);wrist=v(.686,0,1.42)
    bone(side+'Shoulder',v(.040,0,1.40),shoulder,'UpperChest')
    bone(side+'UpperArm',shoulder,elbow,side+'Shoulder')
    bone(side+'LowerArm',elbow,wrist,side+'UpperArm')
    bone(side+'Hand',wrist,v(.797,0,1.42),side+'LowerArm')
    bone(side+'UpperLeg',hip,knee,'Hips');bone(side+'LowerLeg',knee,ankle,side+'UpperLeg')
    bone(side+'Foot',ankle,v(.112,-.13,.058),side+'LowerLeg')
    bone(side+'Toes',v(.112,-.13,.058),v(.112,-.20,.054),side+'Foot')
    body.limb(hip,knee,.108,'Tunic',side+'UpperLeg')
    body.limb(knee,ankle,.082,'Leather',side+'LowerLeg')
    body.limb(v(.113,0,.395),v(.112,0,.145),.085,'Dark steel',side+'LowerLeg')
    body.gem(v(.112,-.061,.074),(.089,.154,.073),'Leather',side+'Foot')
    body.limb(shoulder,elbow,.084,'Midnight wool',side+'UpperArm')
    body.limb(elbow,wrist,.066,'Leather',side+'LowerArm')
    body.limb(v(.535,0,1.42),v(.628,0,1.42),.066,'Dark steel',side+'LowerArm')
    body.gem(v(.733,-.004,1.418),(.083,.051,.033),'Skin',side+'Hand')
    for f,(name,y) in enumerate([('Index',-.034),('Middle',-.012),('Ring',.012),('Little',.034)]):
        start=.759
        for j,segment in enumerate(['Proximal','Intermediate','Distal']):
            end=start+(.036 if j==0 else .023)*(1.-f*.055)
            n=side+name+segment
            parent=side+'Hand' if j==0 else side+name+['Proximal','Intermediate'][j-1]
            bone(n,v(start,y,1.417),v(end,y,1.414),parent)
            body.limb(v(start,y,1.417),v(end,y,1.414),.012,'Skin',n,sides=7)
            start=end
    for j,part in enumerate(['Metacarpal','Proximal','Distal']):
        n=side+'Thumb'+part
        a=v(.704+j*.025,-.028-j*.016,1.413-j*.006)
        b=v(.729+j*.025,-.044-j*.016,1.407-j*.006)
        bone(n,a,b,side+'Hand' if not j else side+'Thumb'+['Metacarpal','Proximal'][j-1])
        body.limb(a,b,.016,'Skin',n,sides=7)
    # Coat is split at the hip so the hem follows each leg on a long stride.
    body.rings([(*v(.132,.049,.53),.112,.090),(*v(.125,.038,.69),.125,.107),(*v(.108,.008,.92),.105,.112)],'Midnight wool',side+'UpperLeg')
    body.limb(v(.15,-.11,1.38),v(.054,-.105,1.04),.011,'Sea silk','Spine',sides=6)
    armor.gem(shoulder,(.125,.125,.084),'Dark steel',side+'UpperArm')
    armor.gem(v(.20,-.003,1.422),(.122,.12,.045),'Silver',side+'UpperArm')
    armor.gem(v(.201,-.002,1.465),(.114,.111,.063),'Dark steel',side+'UpperArm')
    armor.gem(v(.114,-.07,.48),(.075,.046,.091),'Dark steel',side+'LowerLeg')
    armor.gem(v(.114,-.105,.49),(.055,.018,.053),'Silver',side+'LowerLeg')
# Ring loops narrow toward the chin and project the cheeks and brow.
face.rings([(0,-.027,1.535,.037,.048),(0,-.020,1.558,.072,.076),(0,-.014,1.592,.102,.093),(0,-.007,1.638,.119,.109),(0,0,1.68,.13,.119),(0,.005,1.73,.131,.121),(0,.009,1.784,.117,.113),(0,.013,1.814,.078,.080),(0,.01,1.832,.025,.04)],'Skin','Head','face',32)
face.gem((0,-.117,1.632),(.019,.019,.032),'Skin','Head','nose')
for sg,label in [(1,'L'),(-1,'R')]:
    face.gem((sg*.054,-.107,1.68),(.038,.015,.017),'Eye white','Head','eye'+label)
    face.gem((sg*.054,-.123,1.679),(.014,.004,.015),'Iris','Head','iris'+label)
    face.gem((sg*.054,-.127,1.68),(.007,.002,.010),'Eyelash','Head','iris'+label)
    face.gem((sg*.047,-.129,1.687),(.004,.002,.004),'Eye white','Head','iris'+label)
    face.gem((sg*.055,-.118,1.694),(.041,.007,.004),'Eyelash','Head','lid'+label)
    face.gem((sg*.057,-.109,1.712),(.038,.006,.006),'Hair','Head','brow'+label)
    face.gem((sg*.129,.003,1.65),(.02,.024,.034),'Skin','Head','ear'+label)
face.gem((0,-.111,1.598),(.037,.005,.005),'Lips','Head','upperlip')
face.gem((0,-.110,1.59),(.033,.005,.005),'Lips','Head','lowerlip')
face.gem((0,-.095,1.588),(.020,.006,.005),'Tongue','Head','tongue')
body.rings([(0,.016,1.715,.134,.124),(0,.014,1.775,.135,.138),(0,.012,1.83,.091,.098),(0,.016,1.851,.034,.042)],'Hair','Head',sides=24)
for k in range(22):
    a=math.tau*k/22;front=max(0,-math.sin(a))
    x=.115*math.cos(a);y=.015+.112*math.sin(a)
    low=1.589+.107*front+.012*math.sin(k*2.3)
    body.rings([(x+.013*math.sin(a),y-.007,low,.004,.004),(x,y,low+.059,.034,.028),(x*.95,y*.97,1.776,.038,.044),(x*.78,y*.80,1.814,.021,.024)],'Hair','Head',sides=7)

rig=bpy.data.armatures.new("Humanoid"); arm=bpy.data.objects.new("AincradHumanoid",rig)
bpy.context.collection.objects.link(arm);bpy.context.view_layer.objects.active=arm
bpy.ops.object.mode_set(mode='EDIT')
for n,(a,b,parent) in bones.items():
    edit=rig.edit_bones.new(n);edit.head=a;edit.tail=b
    if parent:edit.parent=rig.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
obj=body.object("FieldCoat");mask=face.object("Face");plate=armor.object("Plate")
for mesh in (obj,mask,plate):
    mesh.parent=arm
    modifier=mesh.modifiers.new("Humanoid skin","ARMATURE");modifier.object=arm
mask.shape_key_add(name="Basis")
names="""browDownLeft browDownRight browInnerUp browOuterUpLeft browOuterUpRight cheekPuff cheekSquintLeft cheekSquintRight eyeBlinkLeft eyeBlinkRight eyeLookDownLeft eyeLookDownRight eyeLookInLeft eyeLookInRight eyeLookOutLeft eyeLookOutRight eyeLookUpLeft eyeLookUpRight eyeSquintLeft eyeSquintRight eyeWideLeft eyeWideRight jawForward jawLeft jawOpen jawRight mouthClose mouthDimpleLeft mouthDimpleRight mouthFrownLeft mouthFrownRight mouthFunnel mouthLeft mouthLowerDownLeft mouthLowerDownRight mouthPressLeft mouthPressRight mouthPucker mouthRight mouthRollLower mouthRollUpper mouthShrugLower mouthShrugUpper mouthSmileLeft mouthSmileRight mouthStretchLeft mouthStretchRight mouthUpperUpLeft mouthUpperUpRight noseSneerLeft noseSneerRight tongueOut""".split()
for name in names:
    key=mask.shape_key_add(name=name)
    for i,((x,y,z),label) in enumerate(zip(face.v,face.labels)):
        dx=dy=dz=0.
        if name.endswith("Left") and x<0 or name.endswith("Right") and x>0:continue
        side=1 if x>=0 else -1
        if name.startswith('brow') and label.startswith('brow'):
            dz=-.015 if 'Down' in name else .016*(max(0,1-abs(x)/.11) if 'Inner' in name else abs(x)/.09)
        elif name.startswith('eye') and label.startswith(('eye','iris','lid')):
            if 'Blink' in name:dz=(1.678-z)*.98
            elif 'Squint' in name:dz=(1.68-z)*.56
            elif 'Wide' in name:dz=(z-1.679)*.38
            elif label.startswith('iris'):
                dz=.008 if 'Up' in name else -.008 if 'Down' in name else 0
                dx=.01*side if 'Out' in name else -.01*side if 'In' in name else 0
        elif name.startswith('jaw') and z<1.63:
            w=min(1,(1.63-z)/.075)
            dx=(.024 if 'Left' in name else -.024 if 'Right' in name else 0)*w
            dy=-.018*w if 'Forward' in name else 0
            dz=-.035*w if 'Open' in name else 0
        elif name.startswith('cheek') and label=='face' and y<-.02 and 1.59<z<1.69:
            if 'Puff' in name:dx=.014*side;dy=-.011
            else:dz=.014;dx=-.005*side
        elif name.startswith('mouth') and label in ['lowerlip','upperlip','tongue']:
            lower=label!='upperlip'; w=min(1,abs(x)/.036)
            if 'Smile' in name:dz=.017*w;dx=.007*side*w
            elif 'Frown' in name:dz=-.012*w
            elif 'Dimple' in name:dy=.008*w;dx=.007*side*w
            elif 'Stretch' in name:dx=.015*side*w
            elif 'Pucker' in name or 'Funnel' in name:dx=-x*.45;dy=-.014;dz=(-.006 if lower else .007) if 'Funnel' in name else 0
            elif 'Roll' in name and (('Lower' in name)==lower):dy=.008;dz=.005 if lower else -.005
            elif 'Shrug' in name and (('Lower' in name)==lower):dz=.009
            elif 'UpperUp' in name and not lower:dz=.014
            elif 'LowerDown' in name and lower:dz=-.014
            elif 'Close' in name or 'Press' in name:dz=(1.594-z)*(.95 if 'Close' in name else .68)
            elif name in ['mouthLeft','mouthRight']:dx=.015 if name=='mouthLeft' else -.015
        elif name.startswith('nose') and (label=='nose' or (label=='face' and 1.62<z<1.65 and y<-.08)):dz=.009;dx=.004*side
        elif name=='tongueOut' and label=='tongue':dy=-.041;dz=-.009
        key.data[i].co+=(Vector((dx,dy,dz)))
    assert any((v.co-mask.data.vertices[i].co).length>1e-5 for i,v in enumerate(key.data)), name

# Animate in armature space, converting each rotation to that bone's rest-local axes.
def rotate(name,axis,angle):
    p=arm.pose.bones[name];rest=rig.bones[name].matrix_local.to_quaternion()
    p.rotation_quaternion=rest.inverted()@Quaternion(Vector(axis),angle)@rest
arm.animation_data_create()
for clip,end in [('Idle',49),('Walk',25),('Sword',14),('Invoke',37)]:
    action=bpy.data.actions.new(clip);arm.animation_data.action=action
    frames=[1,1+(end-1)//4,1+(end-1)//2,1+3*(end-1)//4,end]
    for frame in frames:
        wave=math.sin(math.tau*(frame-1)/(end-1))
        for side,sg in [('Left',1),('Right',-1)]:
            rotate(side+'UpperArm',(0,1,0),sg*(1.08 if clip=='Invoke' else 1.31))
            p=arm.pose.bones[side+'UpperArm']
            rest=rig.bones[side+'UpperArm'].matrix_local.to_quaternion()
            pitch=(wave*.34*sg if clip=='Walk' else .035*wave)
            if clip=='Invoke':pitch=(-.99 if side=='Right' else -.72)+wave*.055
            if clip=='Sword' and side=='Right':pitch=[.06,-.72,-1.39,-.43,.06][frames.index(frame)]
            p.rotation_quaternion=rest.inverted()@Quaternion((1,0,0),pitch)@rest@p.rotation_quaternion
            rotate(side+'LowerArm',(1,0,0),-.21-(.48*abs(wave) if clip=='Sword' and side=='Right' else 0))
            if clip=='Invoke':
                rotate(side+'LowerArm',(1,0,0),-.75 if side=='Right' else -.64)
                p=arm.pose.bones[side+'LowerArm']
                rest=rig.bones[p.name].matrix_local.to_quaternion()
                p.rotation_quaternion=rest.inverted()@Quaternion((0,0,1),sg*.58)@rest@p.rotation_quaternion
            rotate(side+'UpperLeg',(1,0,0),-wave*.52*sg if clip=='Walk' else 0)
            rotate(side+'LowerLeg',(1,0,0),.59*max(0,wave*sg) if clip=='Walk' else 0)
        rotate('Chest',(0,0,1),(.07 if clip=='Walk' else .12 if clip=='Sword' else .014)*wave)
        for b in arm.pose.bones:
            if b.name.endswith(('UpperArm','LowerArm','UpperLeg','LowerLeg')) or b.name=='Chest':
                b.keyframe_insert('rotation_quaternion',frame=frame)
    track=arm.animation_data.nla_tracks.new();track.name=clip
    track.strips.new(clip,1,action);track.mute=True
    arm.animation_data.action=None
for p in arm.pose.bones:p.rotation_quaternion=Quaternion()
out.parent.mkdir(exist_ok=True,parents=True)
# Continuous signed threshold for the cheek, brow and nose shadow on a frontal face UV.
size=96
image=bpy.data.images.new("FaceShadow",size,size,alpha=False)
pixels=[]
for v in range(size):
    for u in range(size):
        x=(u+.5)/size; z=(v+.5)/size
        contour=.73*x+.12+.115*math.exp(-((z-.46)/.17)**2)-.084*math.exp(-((z-.66)/.09)**2)
        value=max(0,min(1,contour))
        pixels.extend((value,value,value,1))
image.colorspace_settings.name="Non-Color"
image.pixels.foreach_set(pixels)
image.filepath_raw=str(out.with_name("face_shadow.png"));image.file_format="PNG";image.save()
bpy.ops.export_scene.gltf(filepath=str(out),export_format='GLB',export_animations=True,export_animation_mode='ACTIONS',export_morph=True,export_morph_normal=False,export_yup=True)
print(f"Generated {len(bones)} bones, {len(names)} facial shapes and four clips at {out}")
