"""Reconstruct the world around the structural collections in editable metres.

A single Geometry Nodes modifier keeps each family of identical placements
instanced. Animations, weather, collision and gameplay remain in Godot.
"""
from pathlib import Path
import math
import numpy as np
import bpy
from mathutils import Matrix
from stage_solids import C,attach,material,collection,linear,frame

ROOT=Path(__file__).resolve().parents[2]
CAST={'hero':'原野剑士','mask':'无脸男','forest':'龙猫','broom':'琪琪','turnip':'稻草人'}
TITLE={'meadow':'河谷地形','grass':'草簇','pebble':'浅滩与岸石','blossom':'草花',
       'plain':'木构与布景','highlands':'山岭','elm':'树冠','spruce':'冷杉','water':'溪流',
       'strand':'海岛','flowers':'站台花草','sea':'海面','paint':'海岸构件','linen':'车帘',
       'glazing':'车窗','wood':'车厢座椅','arena_stone':'竞技场地面','cloud_sea':'云层'}
DYE={'grass':'759b3a','pebble':'73796a','water':'419e9e','blossom':'ffdeb2','meadow':'86a058',
     'highlands':'809d85','strand':'91a958','flowers':'c0cc67','cloud_sea':'ccdee9','sea':'518f9e',
     'arena_stone':'a3947e','linen':'efe1be','glazing':'8bcbde','wood':'967248'}
AX=np.array(C,dtype=np.float32)

def shape(data,raw,label):
    def read(key,dim,kind='<f4'):
        pos,size=data[key]
        return np.frombuffer(raw,dtype=kind,count=size//4,offset=pos).reshape(-1,dim)
    p=read('xyz',3)
    colors=read('tint',4)
    tris=read('faces',3,'<i4')
    tex=read('uv',2)
    model=bpy.data.meshes.new(label)
    model.vertices.add(len(p))
    model.vertices.foreach_set('co',np.ascontiguousarray(p@AX.T).ravel())
    model.loops.add(3*len(tris))
    model.loops.foreach_set('vertex_index',np.ascontiguousarray(tris[:,::-1]).ravel())
    model.polygons.add(len(tris))
    model.polygons.foreach_set('loop_start',np.arange(len(tris),dtype=np.int32)*3)
    model.update()
    if len(tex):
        layer=model.uv_layers.new(name='UV')
        loop=tex[tris[:,::-1].reshape(-1)].copy()
        loop[:,1]=1.-loop[:,1]
        layer.data.foreach_set('uv',np.ascontiguousarray(loop).ravel())
    if len(colors):
        colors=colors.copy()
        if label=='meadow':
            # Translate the game's grass / beach / bed weights into the
            # preview palette. Keep a second copy of the encoded weights.
            weights=model.color_attributes.new('ground_weights','FLOAT_COLOR','POINT')
            weights.data.foreach_set('color',colors.copy().ravel())
            a,b,c=[colors[:,j:j+1] for j in range(3)]
            grass=np.array(linear("8caa55"))
            sand=np.array(linear("ddc591"))
            bed=np.array(linear("779983"))
            field=grass*a+sand*b+bed*c
            path=np.minimum(abs(p[:,0]-1.8*np.sin(.14*p[:,2])),abs(p[:,2]+4.+1.35*np.sin(.26*p[:,0])))
            trail=(1.-np.clip((path-.73)/.93,0.,1.))[:,None]*a
            colors[:,:3]=field*(1.-trail)+np.array(linear("c59e72"))*trail
        tone=model.color_attributes.new('paint','FLOAT_COLOR','POINT')
        colors[:,3]=1.
        tone.data.foreach_set('color',colors.ravel())
        model.color_attributes.active_color=tone
    return model


def palette(label,hexadecimal,instanced,has_color,images):
    tint=DYE.get(label,hexadecimal)
    mat,shader=material(TITLE.get(label,label),linear(tint),.29 if label in ('water','glazing','sea') else .769)
    nodes=mat.node_tree.nodes
    wire=mat.node_tree.links.new
    if label in ('elm','spruce'):
        key='wind-fir' if label=='spruce' else 'elm'
        if key not in images:
            img=bpy.data.images.load(str(ROOT/'art/world'/(key+'.png')))
            img.pack()
            images[key]=img
        node=nodes.new("ShaderNodeTexImage")
        node.location=(-490,340)
        node.image=images[key]
        wire(node.outputs['Color'],shader.inputs['Base Color'])
        alpha=nodes.new("ShaderNodeMath")
        alpha.operation='GREATER_THAN'
        alpha.inputs[1].default_value=.45
        wire(node.outputs['Alpha'],alpha.inputs[0])
        wire(alpha.outputs[0],shader.inputs['Alpha'])
    elif instanced:
        source=nodes.new("ShaderNodeAttribute")
        source.attribute_type="INSTANCER"
        source.attribute_name='dye'
        source.location=(-368,255)
        wire(source.outputs["Color"],shader.inputs['Base Color'])
    elif has_color and label not in ('water','sea','linen'):
        source=nodes.new("ShaderNodeVertexColor")
        source.layer_name='paint'
        source.location=(-368,255)
        wire(source.outputs['Color'],shader.inputs['Base Color'])
    if label=='glazing':
        shader.inputs['Alpha'].default_value=.26
        mat.diffuse_color=(*linear(tint),.29)
    if label=='water':
        shader.inputs['Alpha'].default_value=.793
        mat.diffuse_color=(*linear(tint),.76)
    return mat


def instances(name,layer,source,data,colour,kind):
    points=bpy.data.meshes.new(name+' · 坐标')
    points.vertices.add(len(data))
    points.vertices.foreach_set('co',np.ascontiguousarray(data[:,:3]@AX.T).ravel())
    rotations=np.zeros((len(data),3),dtype=np.float32)
    scales=np.zeros_like(rotations)
    rot=AX@data[:,3:12].reshape(-1,3,3).transpose(0,2,1)@AX.T
    for i,r in enumerate(rot):
        m=Matrix(r.tolist())
        rotations[i]=m.to_euler()
        scales[i]=m.to_scale()
    for tag,values in [('angles',rotations),('size_m',scales)]:
        channel=points.attributes.new(tag,'FLOAT_VECTOR','POINT')
        channel.data.foreach_set('vector',values.ravel())
    dye=points.color_attributes.new('dye','FLOAT_COLOR','POINT')
    rgba=data[:,12:].copy()
    if kind in ('grass','blossom','pebble'):
        rgba[:,:3]=np.power(rgba[:,:3].clip(0,1),2.2)
    if kind=='plain':rgba[:,:3]*=np.array(linear(colour))
    dye.data.foreach_set('color',rgba.ravel())
    points.update()
    obj=attach(name,points,layer)
    obj['count']=len(data)
    tree=bpy.data.node_groups.new(name,'GeometryNodeTree')
    tree.interface.new_socket(name="Geometry",in_out='INPUT',socket_type='NodeSocketGeometry')
    tree.interface.new_socket(name="Geometry",in_out='OUTPUT',socket_type='NodeSocketGeometry')
    def node(k,x,y):
        item=tree.nodes.new(k)
        item.location=(x,y)
        return item
    wire=tree.links.new
    base=node("NodeGroupInput",-600,423)
    sink=node("NodeGroupOutput",334,432)
    seeds=node("GeometryNodeInstanceOnPoints",63,402)
    single=node("GeometryNodeObjectInfo",-302,223)
    single.inputs['Object'].default_value=source
    single.transform_space='ORIGINAL'
    wire(base.outputs[0],seeds.inputs['Points'])
    wire(single.outputs['Geometry'],seeds.inputs['Instance'])
    for tag,port,h in [('angles','Rotation',-82),('size_m','Scale',-267)]:
        lookup=node("GeometryNodeInputNamedAttribute",-301,h)
        lookup.data_type='FLOAT_VECTOR'
        lookup.inputs['Name'].default_value=tag
        wire(lookup.outputs['Attribute'],seeds.inputs[port])
    wire(seeds.outputs[0],sink.inputs[0])
    obj.modifiers.new('分区实例','NODES').node_group=tree
    return obj


def landscape(scene,raw,plan,region,images):
    setting=collection('02 · 环境与布景',scene.collection)
    source_layer=collection('单件 · 实例原件',setting)
    grouped={}
    buckets={}
    painted={}
    for entry in plan['surroundings'].get(region,[]):
        inst=bool(entry['data'])
        key=entry['shade'],entry['mesh'],entry['ink'],entry['group'],inst
        buckets.setdefault(key,[]).append(entry)
    for key,layers in buckets.items():
        shade,idx,color,area,batched=key
        label=TITLE.get(shade,shade)
        section="列车" if area=='train' else label
        if section not in grouped:grouped[section]=collection(section,setting)
        layer=grouped[section]
        mesh=shape(plan['shapes'][idx],raw,shade)
        name=label+f" · {idx:03d}"
        mesh.name=name
        attrkey=(shade,color,batched,len(mesh.color_attributes)>0)
        if attrkey not in painted:painted[attrkey]=palette(*attrkey,images)
        mesh.materials.append(painted[attrkey])
        if batched:
            unit=attach(name+' · 原件',mesh,source_layer)
            unit.hide_set(True)
            unit.hide_render=True
            parts=[]
            for item in layers:
                o,n=item['data']
                parts.append(np.frombuffer(raw,dtype='<f4',offset=o,count=n//4).reshape(-1,16))
            data=np.concatenate(parts,axis=0)
            # Match the runtime's exclusion under both timber floors.
            if shade in ("grass","blossom"):
                for building in ("cottage","farm"):
                    tile=next(row for row in plan["parts"]["meadow"]["blocks"] if row[0]==building)
                    origin=plan["layout"][building]["position"]
                    x=data[:,0]-origin[0]
                    z=data[:,2]-origin[2]
                    hidden=(abs(x*tile[5]+z*tile[7])<2.232)&(abs(-x*tile[7]+z*tile[5])<2.076)
                    data=data[~hidden]
            if len(data):instances(name,layer,unit,data,color,shade)
        else:
            for item in layers:
                obj=attach(name,mesh,layer)
                obj.matrix_world=frame(item['transform'])
    print('SET',region,len(buckets),'mesh groups',sum(o.get('count',0) for o in setting.all_objects),'placements',flush=True)


def actors(scene,plan,key):
    layer=collection('03 · 角色与人尺度',scene.collection)
    for region,subject,*xf in plan['actor']:
        if region!=key:continue
        label=CAST[subject]
        src=ROOT/'制作/角色'
        if subject!='hero':src=src/'来客'
        with bpy.data.libraries.load(str(src/(label+'.blend')),link=False) as (available,chosen):
            chosen.objects=[n for n in available.objects if n not in ('主光','柔光','轮廓','正面','左侧','背面','右侧','斜侧','表情')]
        pose=attach(label+' · 世界位置',None,layer)
        pose.empty_display_size=.18
        pose.matrix_world=frame(xf)
        if subject=='hero':pose.matrix_world=pose.matrix_world@Matrix.Rotation(math.pi,4,'Z')
        for obj in chosen.objects:
            if not obj:continue
            layer.objects.link(obj)
            if obj.parent is None:obj.parent=pose
            if obj.type=='ARMATURE':obj.hide_set(True)
            if obj.name.startswith('Smile'):obj.hide_render=True
            if obj.type=='ARMATURE' and obj.animation_data:
                for track in obj.animation_data.nla_tracks:track.mute=track.name!='Idle'
    scene.frame_set(10)
