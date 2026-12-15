"""Editable Blender-native component library. Authoring coordinates are Y-up
in metres. The Blender file is right-handed Z-up. No external linked assets.
"""
import bpy,math,os,base64,json,hashlib,zlib
from mathutils import Vector,Matrix
from pathlib import Path
import numpy as np
from collections import defaultdict
from math import sin,cos,pi
from mathutils import Vector as V
O=V((0,0,0))
def to_zup(q):
    return V((q[0],-q[2],q[1]))
def to_game(q):
    return V((q[0],q[2],-q[1]))
def section(name,parent=None):
    existing=bpy.data.collections.get(name)
    if existing:return existing
    block=bpy.data.collections.new(name)
    (parent or bpy.context.scene.collection).children.link(block)
    return block

def image(path):
    raw=bpy.data.images.load(str(path.absolute()),check_existing=True)
    if not raw.packed_file:raw.pack()
    raw.filepath='//绘制/'+path.name
    return raw

def map_layer(material,tex):
    material.use_nodes=True
    nodes=material.node_tree.nodes
    shader=nodes.get('Principled BSDF')
    link=material.node_tree.links.new
    tone=tuple(material.diffuse_color)
    if tex:
        tx=nodes.new('ShaderNodeTexImage')
        tx.image=tex
        tx.location=(-820,174)
        mult=nodes.new('ShaderNodeMixRGB');mult.blend_type='MULTIPLY';mult.inputs[0].default_value=1.
        mult.location=(-396,170);mult.inputs[1].default_value=tone
        link(tx.outputs['Color'],mult.inputs[2]);link(mult.outputs[0],shader.inputs['Base Color'])
    else:shader.inputs['Base Color'].default_value=tone
    shader.inputs['Metallic'].default_value=material.metallic
    shader.inputs['Roughness'].default_value=material.roughness
    if material.get('surface',0) in [10,49]:
        shader.inputs['Emission Color'].default_value=tone
        shader.inputs['Emission Strength'].default_value=1.28
    return shader

def asset(name,file):
    # Shader volumes, poses and the light probe live inside the standalone
    # file as packed byte streams. Avoid dependency on any staging directory.
    data=file.read_bytes()
    store=file.parent/(name+'.b64')
    raw=base64.b64encode(zlib.compress(data,4))
    store.write_bytes(b'\n'.join(raw[j:j+768] for j in range(0,len(raw),768)))
    item=bpy.data.texts.load(str(store),internal=True)
    item.name='资源·'+name
    store.unlink()
    item.use_fake_user=True

def restore(folder):
    for item in bpy.data.texts:
        if item.name.startswith('资源·'):
            name=item.name.split('·',1)[-1]
            if not name or Path(name).name!=name:raise ValueError(name)
            (folder/name).write_bytes(zlib.decompress(base64.b64decode(item.as_string())))
    for img in bpy.data.images:
        if img.packed_file and img.name.endswith('.png'):
            (folder/img.name).write_bytes(img.packed_file.data)

def empty(name,center,container,diameter=.16):
    ob=bpy.data.objects.new(name,None)
    ob.empty_display_type='PLAIN_AXES'
    ob.empty_display_size=diameter
    ob.location=to_zup(center)
    container.objects.link(ob)
    return ob

def emission(c,name,strength=1.):
    material=bpy.data.materials.new(name)
    material.diffuse_color=tuple(c)+(1.,)
    material.use_nodes=True
    links=material.node_tree.links;nodes=material.node_tree.nodes
    shade=nodes.new('ShaderNodeEmission')
    shade.inputs[0].default_value=tuple(c)+(1.,);shade.inputs[1].default_value=strength
    links.new(shade.outputs[0],nodes['Material Output'].inputs[0])
    return material

def fire_and_lift(folder,offset,size):
    # The reading view in Blender contains a three-dimensional isosurface
    # extracted from the original density field. Godot ray-marches that field.
    for name in ['densityMap.bin','turbulenceMap.bin','spirit.json']:
        asset(name,folder/name)
    col=section('03  火炉厨房 · 体积火焰')
    pivot=empty('炉火 · 局部坐标',offset,col)
    pivot.scale=(size*1.1,)*3
    preview=np.load(folder/'preview.npz')
    mesh=bpy.data.meshes.new('轮廓 · 等密度面')
    mesh.from_pydata([tuple(to_zup(a)) for a in preview['points']],[],preview['faces'].tolist())
    mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),dtype=bool))
    mesh.update()
    obj=bpy.data.objects.new('炉火 · 密度表面',mesh)
    obj.parent=pivot;col.objects.link(obj)
    mat=emission((1.,.14,.025),'火焰 · 炽热渐变',2.66)
    nodes=mat.node_tree.nodes;link=mat.node_tree.links.new
    tex=nodes.new('ShaderNodeTexCoord');tex.location=(-670,44)
    separate=nodes.new('ShaderNodeSeparateXYZ');separate.location=(-470,44)
    ramp=nodes.new('ShaderNodeValToRGB');ramp.location=(-276,44)
    cr=ramp.color_ramp;cr.elements[0].color=(1,.129,.021,1);cr.elements[1].color=(.621,.008,.005,1)
    for at,c in [(.212,(1.,.451,.051,1)),(.42,(1.,.217,.006,1)),(.714,(1.,.037,.003,1))]:
        e=cr.elements.new(at);e.color=c
    link(tex.outputs['Generated'],separate.inputs[0]);link(separate.outputs['Z'],ramp.inputs[0])
    link(ramp.outputs[0],next(n for n in nodes if n.type=='EMISSION').inputs[0])
    mesh.materials.append(mat)
    # Shapekeys displace only the rising tips. No frame planes.
    obj.shape_key_add(name='静态火身')
    for i in range(2):
        key=obj.shape_key_add(name='焰尖 · '+str(i+1))
        for p in key.data:
            z=max(0.,p.co.z-.531)
            p.co.x+=.161*z*sin(4.*z+i*2.4+p.co.x*2.9)
            p.co.y+=.071*z*cos(5*z+i*2.73)
        for t in range(0,241,8):
            key.value=.49+.48*sin(t*.131+i*3.02)
            key.keyframe_insert('value',frame=t+1)
    ink=emission((.024,.009,.008),'煤墨',1.)
    white0=emission((1,.815,.623),'象牙',1.093)
    def ball(name,p,r,mat,parent=pivot):
        import bmesh
        bm=bmesh.new()
        bmesh.ops.create_uvsphere(bm,u_segments=24,v_segments=12,radius=1.)
        me=bpy.data.meshes.new(name)
        bm.to_mesh(me);bm.free();me.materials.append(mat)
        me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),dtype=bool))
        ob=bpy.data.objects.new(name,me);col.objects.link(ob);ob.parent=parent
        ob.location=to_zup(p);ob.scale=(r[0],r[2],r[1])
        return ob
    beads=[]
    for s in [-1.,1.]:
        eye=empty('眼睑',(.246*s,.691,.481),col)
        eye.parent=pivot
        ball('眼线',(0,0,0),(.122,.128,.037),ink,eye)
        ball('眼白',(0,0,.019),(.113,.119,.035),white0,eye)
        beads.append(ball('瞳孔',(0,.002,.053),(.036,.04,.014),ink,eye))
    mouth=ball('嘴',(.01,.251,.534),(.134,.013,.017),ink)
    lamp=bpy.data.lights.new('火光','POINT');lamp.color=(1.,.261,.067);lamp.shadow_soft_size=.234
    bulb=bpy.data.objects.new('火光',lamp);col.objects.link(bulb);bulb.parent=pivot
    bulb.location=to_zup((0,.66,.718))
    def sm(a,b,t):
        u=max(0,min(1,(t-a)/(b-a)))
        return u*u*(3.-2*u)
    shell=bpy.data.objects['MoveShell']
    for f in range(0,241,3):
        t=f/60.
        pop=sm(2.6,2.89,t)*(1.-sm(3.11,3.61,t))
        q=sm(.55,1.4,t)
        r=(1.-sm(1.385,2.378,t))*sm(.398,.558,t)
        shell.location=to_zup(offset+V((-.667*(1.-q),.13+.735*(1.-q)+.194*sin(q*pi),.389-.168*q)))
        shell.scale=(max(.001,r),)*3
        shell.rotation_euler[1]=q*2.69-1.6
        for attr in ['location','scale','rotation_euler']:shell.keyframe_insert(attr,frame=f+1)
        for bead in beads:
            bead.location.x=-.052*(1.-q)*sm(.062,.586,t)
            bead.location.z=.061*sin(q*4.25+.598)*r
            bead.keyframe_insert('location',frame=f+1)
        mouth.scale.z=.012+.139*sm(.847,1.193,t)*(1.-sm(1.43,2.472,t))
        mouth.keyframe_insert('scale',frame=f+1)
        base=size*1.1
        pivot.scale=(base*(1.-.043*pop),base,base*(1.+.188*pop))
        pivot.keyframe_insert('scale',frame=f+1)
        lamp.energy=20+2.15*sin(t*6.11)+1.233*sin(t*8.91)+18*pop
        lamp.keyframe_insert('energy',frame=f+1)
    # The lift has its own parent and timeline in the same file as the cabin.
    rig=section('01  升降台与绞盘')
    shaft=empty('井道固定轴',(0,0,2.95),rig)
    car=empty('吊篮 · 升降',(0,0,2.95),rig)
    for n in [shaft,car]:n.rotation_euler.z=.5*pi
    for ob in list(bpy.context.scene.objects):
        if not ob.name.startswith('Car') or not ob.get('room_piece'):continue
        ob.parent=shaft if ob.name=='CarShaft' else car
        ob.location.x-=10.
        if ob.name=='CarRamp':
            ob.hide_render=True
            ob.hide_set(True)
    for f in range(0,241,6):
        car.location.z=-6.54*(1.-sm(.0,2.96,f/60.))
        car.keyframe_insert('location',frame=f+1)
        entry=bpy.data.objects['MoveEntry']
        entry.rotation_euler.z=1.496*sm(3.,3.86,f/60.)
        entry.keyframe_insert('rotation_euler',frame=f+1)
    return pivot

def lighting_and_lenses(out,kitchen,origin,scale):
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=24
    scene.render.resolution_x=1600;scene.render.resolution_y=900
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.12
    scene.render.fps=60
    scene.frame_start=1;scene.frame_end=229
    world=bpy.data.worlds.new('晨雾')
    scene.world=world;world.color=(.36,.46,.58)
    col=section('10  日光与镜头')
    def fixture(name,src,target,power,size,color):
        data=bpy.data.lights.new(name,type='AREA')
        data.energy=power;data.color=color;data.size=size;data.shape='DISK'
        ob=bpy.data.objects.new(name,data);col.objects.link(ob);ob.location=to_zup(src)
        ob.rotation_euler=(to_zup(target)-ob.location).to_track_quat('-Z','Y').to_euler()
    def lens(name,src,dst,angle):
        data=bpy.data.cameras.new(name);data.sensor_fit='VERTICAL'
        data.lens=18/math.tan(angle*pi/360);data.sensor_height=36.;data.clip_start=.032
        ob=bpy.data.objects.new(name,data);col.objects.link(ob)
        ob.location=to_zup(src);ob.rotation_euler=(to_zup(dst)-ob.location).to_track_quat('-Z','Y').to_euler()
        return ob
    def pt(a):return origin+V(a)*scale
    cam=lens('01 推门入室',(.094,1.603,1.182),(-.032,1.302,-5.991),54.)
    scene.camera=cam
    lens('02 与炉火打招呼',(.63,1.048,-3.733),(.763,.807,-5.122),42.8)
    lens('03 窗前早餐',(-1.159,1.654,-1.401),(-2.109,.873,-2.643),48.)
    lens('04 星图与床幔',(-1.045,5.06,1.249),(1.82,4.721,2.72),61.)
    lens('05 两人茶座',(-8.044,5.091,1.711),(-7.027,4.489,2.176),55.)
    fixture('窗光',(-4.79,2.246,-3.051),(.0,.738,-4.31),185,3.44,(1.,.882,.728))
    fixture('餐桌反光',(-1.408,2.183,-.027),(-.081,.761,-4.608),44,2.301,(1.,.692,.408))
    fixture('二层暖光',(-.157,5.367,4.947),(1.231,4.421,1.849),179,2.872,(1.,.819,.61))
    for name,f in [('抬眼',1),('蛋壳',33),('咬住',84),('咽下',137),('火焰舒展',172),('推开绿门',193)]:scene.timeline_markers.new(name,frame=f)
    scene.frame_set(1)

def inspection_view():
    """Soft fill only for the authoring file. The runtime uses the room bake."""
    s=bpy.context.scene
    s.render.resolution_x=1920;s.render.resolution_y=1440
    s.cycles.use_denoising=True
    s.cycles.samples=36
    s.cycles.max_bounces=7
    s.view_settings.exposure=.17
    def fixture(name,loc,target,energy,size,tint):
        light=bpy.data.lights.new(name,type='AREA')
        light.energy=energy;light.color=tint;light.size=size;light.shape='DISK'
        node=bpy.data.objects.new(name,light)
        section('10  日光与镜头').objects.link(node)
        node.location=to_zup(loc)
        node.rotation_euler=(to_zup(target)-node.location).to_track_quat('-Z','Y').to_euler()
    fixture('炉前柔光',(1.578,2.266,-2.134),(.17,1.205,-5.596),158.,3.353,(1.,.804,.711))
    fixture('早茶反光',(-1.571,2.342,-.03),(-2.711,1.458,-4.689),48.,1.905,(.759,.823,1.0))
    s.camera.location=to_zup((-.299,1.632,.926))
    s.camera.rotation_euler=(to_zup((-.52,.938,-5.623))-s.camera.location).to_track_quat('-Z','Y').to_euler()
    s.camera.data.lens=18/math.tan(70.9*pi/360)
    for ob in s.objects:
        if ob.name.startswith('眼睑'):ob.location.y=-.562
        if ob.name=='嘴':ob.location.y=-.583
        if ob.name.startswith('瞳孔'):ob.location.y=-.064
        if ob.name=='炉火 · 密度表面':
            mat=ob.data.materials[0]
            emitter=next(n for n in mat.node_tree.nodes if n.type=='EMISSION')
            emitter.inputs[1].default_value=1.566
    for mat in list(bpy.data.materials):
        k=mat.get('surface',0)
        if k in [21,22]:
            map_layer(mat,bpy.data.images.get('char.png' if k==21 else 'end.png'))
    # Keyed at the same zero-angle rest as the Godot meshes on frame one.
    for i in range(2):
        gate=bpy.data.objects['CarGate'+str(i)]
        for frame,value in [(1,0.),(180,0.),(225,1.575*(i*2-1))]:
            gate.rotation_euler.z=value
            gate.keyframe_insert('rotation_euler',frame=frame)
    for i in range(4):
        drum=bpy.data.objects['CarDrum'+str(i)]
        for frame in range(1,182,6):
            t=min(1.,(frame-1)/177.6)
            drum.rotation_euler.x=(2*(i%2)-1)*(t*t*(3-2*t))*6.54/.103
            drum.keyframe_insert('rotation_euler',frame=frame)
    s.frame_set(1)
    for screen in bpy.data.screens:
        for region in screen.areas:
            if region.type=='VIEW_3D':
                view=region.spaces.active
                view.overlay.show_overlays=False
                view.region_3d.view_perspective='CAMERA'
                view.region_3d.view_camera_zoom=5.
