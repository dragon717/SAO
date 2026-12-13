"""Rebuild the supplied player in a clean Blender scene.

blender -b --factory-startup -P tools/art/forge_swordsman.py -- <out.glb>
blender -b edited.blend -P tools/art/forge_swordsman.py -- <out.glb> --export-only
All distance arguments use metres. Blender geometry and the live runtime use
the same joint/shape contract, never rendered backgrounds or image cut-outs.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Quaternion, Vector

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import figure
from figure.surface import DYES
from figure.studio import save_studio

def dye(key):
    rgb,m,r=DYES[key]
    mat=bpy.data.materials.new(key)
    mat.diffuse_color=(*rgb,1)
    mat.metallic=m
    mat.roughness=r
    if not mat.node_tree:mat.use_nodes=True
    shader=next(n for n in mat.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value=(*rgb,1)
    shader.inputs["Metallic"].default_value=m
    shader.inputs["Roughness"].default_value=r
    if key=="Sclera":
        # Embed the same neutral iris in GLB and the editable source. The
        # game binds its live gaze shader in place of this preview texture.
        node=mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image=bpy.data.images.load(str(HERE/"figure/iris.png"))
        node.image.name="Iris"
        node.image.pack()
        node.location=(-430,277)
        mat.node_tree.links.new(node.outputs["Color"],shader.inputs["Base Color"])
    return mat

def link(name,data):
    obj=bpy.data.objects.new(name,data)
    bpy.context.collection.objects.link(obj)
    return obj

def create_mesh(arm,part,palette):
    data=bpy.data.meshes.new(part.name)
    data.from_pydata(part.p,[],part.polys)
    data.update()
    obj=link(part.name,data)
    colors=list(dict.fromkeys(part.mats))
    for key in colors:data.materials.append(palette[key])
    uv=data.uv_layers.new(name="Cut")
    for poly,key in zip(data.polygons,part.mats):
        poly.material_index=colors.index(key)
        poly.use_smooth=True
        for k in poly.loop_indices:
            u,v=part.uv[data.loops[k].vertex_index]
            uv.data[k].uv=(u,1.-v)
    index={}
    for i,bind in enumerate(part.bones):
        for bone,w in bind.items():
            index.setdefault(bone,{}).setdefault(round(w,7),[]).append(i)
    for bone,weights in index.items():
        vg=obj.vertex_groups.new(name=bone)
        for weight,indices in weights.items():vg.add(indices,weight,'REPLACE')
    if part.shapes:
        obj.shape_key_add(name="Basis")
        for name,moves in part.shapes.items():
            key=obj.shape_key_add(name=name,from_mix=False)
            for i,d in moves.items():key.data[i].co=data.vertices[i].co+Vector(d)
            key.value=0.
    if part.name=='Locks':
        sub=obj.modifiers.new("发束曲面","SUBSURF")
        sub.levels=1
        sub.render_levels=1
        sub.uv_smooth='PRESERVE_BOUNDARIES'
    obj.parent=arm
    skin=obj.modifiers.new("骨骼与蒙皮","ARMATURE")
    skin.object=arm
    return obj

def rig_model(model):
    rig=bpy.data.armatures.new("Humanoid")
    arm=link("AincradHumanoid",rig)
    bpy.context.view_layer.objects.active=arm
    bpy.ops.object.mode_set(mode="EDIT")
    for name,(start,end,parent) in model.joints.items():
        bone=rig.edit_bones.new(name)
        bone.head=start
        bone.tail=end
        if parent:bone.parent=rig.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    rig.display_type='STICK'
    palette={key:dye(key) for key in DYES}
    for part in model.parts.values():create_mesh(arm,part,palette)
    return arm

def animate(arm):
    """Quaternion channels local to the humanoid. Opposing hips and clavicles,
    toe-off, bent elbows, a brief anticipation and a decelerating recovery."""
    arm.animation_data_create()
    scene=bpy.context.scene
    scene.render.fps=24
    scene.frame_start=1
    scene.frame_end=73
    def turn(name,rotations):
        p=arm.pose.bones[name]
        rest=arm.data.bones[name].matrix_local.to_quaternion()
        q=Quaternion()
        for axis,angle in rotations:
            q=Quaternion(axis,angle)@q
        p.rotation_quaternion=rest.inverted()@q@rest
        p.keyframe_insert("rotation_quaternion",frame=frame)
    x=(1,0,0)
    y=(0,1,0)
    z=(0,0,1)
    for clip,end,n in [('Idle',73,24),('Walk',25,24),('Sword',14,13),('Invoke',49,24)]:
        action=bpy.data.actions.new(clip)
        arm.animation_data.action=action
        for index in range(n+1):
            frame=1+int(round(index*(end-1)/n))
            f=index/n
            wave=math.sin(math.tau*f)
            breath=math.sin(math.tau*f-.52)
            reach=math.sin(math.pi*f)**2
            gait=wave if clip=='Walk' else 0.
            tilt=.024*breath
            twist=.014*wave-.118*gait
            if clip=='Sword':
                twist+=.27*math.sin(math.tau*f)*reach
            turn("Spine",[(x,-.011*breath),(z,-twist*.24)])
            turn("Chest",[(x,tilt),(z,twist)])
            turn("UpperChest",[(x,-.009*breath),(y,.014*breath+.029*gait)])
            turn("Neck",[(z,-.39*twist),(x,-tilt*.6)])
            turn("Head",[(z,-.29*twist+.016*breath),(y,.011*breath),(x,-.009*wave)])
            for s,side in figure.anatomy.SIDES:
                g=gait*s
                pitch=.035-.37*g+.014*breath
                drop=1.43+.018*s+.015*wave*s-.019*abs(g)
                bend=.172+.237*max(0.,g)+.044*abs(g)
                if clip=='Invoke':
                    pitch=(-1.03 if s<0 else -.78)+.031*breath
                    drop=1.19-.083*s
                    bend=.861+.065*wave
                elif clip=='Sword' and s<0:
                    pitch+=.24*math.sin(math.tau*f)*reach-1.392*math.sin(math.pi*f**1.29)**2
                    bend+=.66*math.sin(math.pi*f**.76)**2
                    drop-=.46*reach
                turn(side+'Shoulder',[(y,s*(.017*breath+.023*s+.044*g)),(z,.046*gait)])
                turn(side+'UpperArm',[(y,s*drop),(x,pitch)])
                turn(side+'LowerArm',[(z,-s*bend),(x,-s*.021)])
                turn(side+'UpperLeg',[(x,.438*g),(y,-s*.018)])
                turn(side+'LowerLeg',[(x,.027+.583*max(0.,-math.cos(f*math.tau)*s)**1.28 if clip=='Walk' else .026)])
                for finger,(label,_,_) in enumerate(figure.anatomy.FINGERS):
                    for j,part in enumerate(figure.anatomy.JOINTS):
                        digit=arm.pose.bones[side+label+part]
                        curl=([.17,.214,.298,.394][finger]+.029*breath)*[.94,1.23,.61][j]
                        if clip=='Invoke':curl*=.38
                        if clip=='Sword' and s<0:curl=[.55,1.054,.831][j]
                        spread=[-.031,.012,.028,.067][finger]*s if j==0 else 0.
                        digit.rotation_quaternion=Quaternion(z,spread)@Quaternion(x,-curl)
                        digit.keyframe_insert('rotation_quaternion',frame=frame)
                for j,part in enumerate(figure.anatomy.THUMB):
                    digit=arm.pose.bones[side+'Thumb'+part]
                    digit.rotation_quaternion=Quaternion(x,-.198)@Quaternion(z,s*.105)
                    digit.keyframe_insert('rotation_quaternion',frame=frame)
        track=arm.animation_data.nla_tracks.new()
        track.name=clip
        track.strips.new(clip,1,action)
        track.mute=True
        arm.animation_data.action=None
    for p in arm.pose.bones:p.rotation_quaternion=Quaternion()
    scene.frame_set(1)
    # First opening in Blender shows the posed model. T-pose remains available
    # via the armature Rest Position toggle and for all four animation clips.
    arm.animation_data.nla_tracks[0].mute=False
    scene.frame_set(10)
    arm.hide_set(True)

def export(out):
    arm=bpy.data.objects["AincradHumanoid"]
    for track in arm.animation_data.nla_tracks:track.mute=True
    arm.animation_data.action=None
    for p in arm.pose.bones:p.rotation_quaternion=Quaternion()
    bpy.context.scene.frame_set(1)
    bpy.ops.object.select_all(action="DESELECT")
    arm.hide_set(False)
    arm.select_set(True)
    for obj in arm.children:
        obj.hide_set(False)
        obj.select_set(True)
        bpy.context.view_layer.objects.active=obj
        for modifier in list(obj.modifiers):
            if modifier.type=="SUBSURF":
                bpy.ops.object.modifier_apply(modifier=modifier.name)
    out.parent.mkdir(exist_ok=True,parents=True)
    bpy.ops.export_scene.gltf(filepath=str(out),export_format="GLB",use_selection=True,
        export_animations=True,export_animation_mode="ACTIONS",export_morph=True,
        export_morph_normal=False,export_yup=True,export_cameras=False,export_lights=False)
    print("53 bones, 52 facial shapes and 8 flexors exported",out)

def shadow_chart(out):
    # Signed shadow threshold in the frontal face UV chart. Direction is
    # mirrored by the illumination shader. Do not regenerate user edits on export.
    n=160
    tex=bpy.data.images.new("FaceShadow",n,n,alpha=False)
    pixels=[]
    for j in range(n):
        v=1.-(j+.5)/n
        for i in range(n):
            x=(i+.5)/n
            line=.105+.77*x+.111*math.exp(-((v-.346)/.142)**2)-.109*math.exp(-((v-.539)/.061)**2)
            line+=.123*math.exp(-((v-.29)/.039)**2-((x-.48)/.063)**2)
            value=min(1.,max(0.,line))
            pixels.extend((value,value,value,1.))
    tex.colorspace_settings.name="Non-Color"
    tex.pixels.foreach_set(pixels)
    tex.filepath_raw=str(out.with_name("face_shadow.png"))
    tex.file_format="PNG"
    tex.save()

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    dest=Path(args[0]).resolve()
    if '--export-only' not in args:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        model=figure.make()
        animate(rig_model(model))
        target=Path(args[args.index('--source')+1]).resolve() if '--source' in args else HERE.parents[1]/"制作/角色/原野剑士.blend"
        save_studio(target,1.813,face=(0,0,1.669))
        dest.parent.mkdir(exist_ok=True,parents=True)
        shadow_chart(dest)
    export(dest)
