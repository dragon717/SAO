"""Metre-scale structural members, with the same datum as the asset GM."""
from math import sin, cos, tau
from pathlib import Path
import json
import bpy
from mathutils import Vector,Matrix

C=Matrix(((1,0,0),(0,0,-1),(0,1,0)))
PLACES={"meadow":"风见原野","arena":"回廊竞技场","coast":"风见海岸","room":"现实空间"}
GROUPS={"cottage":"河畔木屋","farm":"农舍","arcade":"石拱廊","tower":"瞭望塔",
        "bridge":"木桥","waystone":"转移水晶","arena":"回廊","freight":"站台木箱"}
PALETTE=["stone-1","stone-2","stone-3","stone-4","stone-5","timber","beam","plaster","tile","glass","gold","blue","crystal"]
TITLES=["砂岩一","砂岩二","砂岩三","砂岩四","砂岩五","木构","收边木","抹灰","瓦片","玻璃","铜件","蓝布","晶心"]
GM={"cottage","farm","arcade","tower"}

def linear(c):
    return tuple(((v/255.+.055)/1.055)**2.4 if v>10 else v/3294.6 for v in bytes.fromhex(c[:6]))

def material(key,color,rough=.76):
    mat=bpy.data.materials.new(key)
    mat.diffuse_color=(*color,1.)
    if not mat.node_tree:mat.use_nodes=True
    stem=next(n for n in mat.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
    stem.inputs['Base Color'].default_value=(*color,1.)
    stem.inputs['Roughness'].default_value=rough
    return mat,stem

def collection(label,parent):
    obj=bpy.data.collections.new(label)
    parent.children.link(obj)
    return obj

def attach(name,mesh,group):
    obj=bpy.data.objects.new(name,mesh)
    group.objects.link(obj)
    return obj

def frame(numbers):
    transform=(C@Matrix((numbers[3:6],numbers[6:9],numbers[9:12])).transposed()@C.transposed()).to_4x4()
    transform.translation=C@Vector(numbers[:3])
    return transform

def cube(name,stone):
    m=bpy.data.meshes.new(name)
    if not stone:
        points=[(x*.5,y*.5,z*.5) for z in (-1,1) for y in (-1,1) for x in (-1,1)]
        faces=[(0,2,3,1),(4,5,7,6),(0,1,5,4),(3,2,6,7),(2,0,4,6),(1,3,7,5)]
    else:
        points=[(.5*cos(tau*i/5),.5*sin(tau*i/5),0.) for i in range(5)]+[(0,0,.5),(0,0,-.5)]
        faces=[(i,(i+1)%5,5) for i in range(5)]+[(i,6,(i+1)%5) for i in range(5)]
    m.from_pydata(points,[],faces)
    m.update()
    return m

def author(scene,part,layout):
    building=collection("01 · 可破坏构件",scene.collection)
    templates={}
    for code,srgb in enumerate(part['palette']+['65e8de']):
        mat,stem=material(TITLES[code],linear(srgb),.46 if code in (9,10,12) else .77)
        mat["windward"]=PALETTE[code]
        if code==9:
            stem.inputs['Alpha'].default_value=.277
            mat.diffuse_color=(*linear(srgb),.277)
        if code==12:
            stem.inputs["Emission Color"].default_value=(*linear(srgb),1.)
            stem.inputs["Emission Strength"].default_value=.51
        model=cube(TITLES[code],code==12)
        model.materials.append(mat)
        templates[code]=model
    roots={}
    for i,row in enumerate(part['blocks']):
        key,idx=row[:2]
        if idx<0:idx=12
        label=GROUPS[key]
        if key not in roots:
            layer=collection(label,building)
            root=attach(label+" · 定位",None,layer)
            root.empty_display_type='CUBE'
            root.empty_display_size=.14
            root["group_key"]=key
            root["managed"]=key in GM
            if key in GM:
                root.location=C@Vector(layout[key]["position"])
                root.lock_location=(True,True,True)
                root.lock_rotation=root.lock_scale=(True,True,True)
            roots[key]=(layer,root)
        layer,root=roots[key]
        obj=attach("%s · %03d · %s"%(label,i,TITLES[idx]),templates[idx],layer)
        obj.parent=root
        obj["piece"]=i
        obj["family"]=key
        obj["kind"]=PALETTE[idx]
        transform=frame(row[2:14])
        obj.location=transform.translation-root.location
        obj.rotation_mode="QUATERNION"
        obj.rotation_quaternion=transform.to_quaternion()
        # Block edge lengths stay in the editable scale channels. The crystal
        # keeps its existing separate, smaller collision envelope.
        dx,dy,dz=row[14:17]
        if idx==12:
            obj["proxy"]=(dx,dy,dz)
            dx,dy,dz=[v*2. for v in row[17:20]]
        obj.scale=(dx,dz,dy)
        obj["source_position"]=row[2:5]
        obj["source_basis"]=row[5:14]
        obj["source_size"]=row[14:17]
    return roots

def close_to(value,seed,*,axes=False):
    # Avoid tiny float drift across the GDScript to Blender axis conversion.
    # The source transform is reused only for actually unchanged coordinates.
    if axes:
        # An edit to X must not re-quantize Y and Z. A rotation, on the
        # other hand, is a single orthonormal matrix and must stay coupled.
        return [float(b) if abs(a-b)<2.5e-6 else round(a,7) for a,b in zip(value,seed,strict=True)]
    if len(value)==len(seed) and max(abs(a-b) for a,b in zip(value,seed))<2.5e-6:
        return [float(v) for v in seed]
    return [round(v,7) for v in value]

def export(scene):
    scene.view_layers[0].update()
    pieces=[]
    for obj in scene.objects:
        if obj.type!="MESH" or "piece" not in obj:continue
        key=obj["family"]
        root=obj.parent
        if not root or root.get("group_key")!=key:raise ValueError("Unexpected parent for "+obj.name)
        src=root.matrix_world.inverted()@obj.matrix_world if key in GM else obj.matrix_world
        pos,rot,scale=src.decompose()
        if min(scale)<=.0001:raise ValueError("Check non-positive scale in "+obj.name)
        if max(abs((src-Matrix.LocRotScale(pos,rot,scale))[i][j]) for i in range(4) for j in range(4))>.0001:
            raise ValueError("Structural collision supports rotation and sizing, not shear: "+obj.name)
        material_key=obj.active_material.get("windward") if obj.active_material else ''
        if material_key not in PALETTE:raise ValueError("Material needs windward id: "+obj.name)
        original=Vector(obj["source_position"])
        base=C.transposed()@root.location if key in GM else Vector((0.,0.,0.))
        xyz=close_to(list(C.transposed()@pos),list(original-base),axes=True)
        mat=C.transposed()@rot.to_matrix()@C
        columns=close_to([n for column in mat.transposed() for n in column],obj["source_basis"])
        size=close_to([scale.x,scale.z,scale.y],obj["source_size"],axes=True)
        if material_key=="crystal":
            volume=list(obj['proxy'])
            scale=[.5*scale.x,.5*scale.z,.5*scale.y]
            size=volume+scale
        pieces.append((int(obj["piece"]),obj.name,[key,material_key,*xyz,*columns,*size]))
    pieces.sort()
    assert pieces
    return [row for _,_,row in pieces]

def write_plan(path):
    result={"version":1}
    for scene in bpy.data.scenes:
        if "windward" in scene:
            region=scene["windward"]
            if region in result:raise ValueError("Duplicate region "+region)
            result[region]=export(scene)
    if set(result)!={"version",*PLACES}:raise ValueError("Expected the four existing regions")
    for key in ("meadow","arena","room"):
        if sum(line[1]=="crystal" for line in result[key])!=1:raise ValueError("Check "+key+" crystal")
    text='{\n "version":1'
    for key in PLACES:
        text+=',\n "'+key+'":[\n  '+',\n  '.join(json.dumps(row,separators=(',',':'),allow_nan=False) for row in result[key])+'\n ]'
    path=Path(path)
    path.parent.mkdir(exist_ok=True,parents=True)
    temp=path.with_suffix('.pending')
    temp.write_text(text+'\n}\n',encoding='utf8')
    temp.replace(path)
    print('EXPORTED',path,{key:len(result[key]) for key in PLACES},flush=True)
