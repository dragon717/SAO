"""Editable Blender camera/light collection. It is never exported to the game."""
import bpy
from math import pi
from mathutils import Vector, Quaternion
from pathlib import Path

def save_studio(path, height, centre=None, face=None, extent=None):
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.render.resolution_x=1080
    scene.render.resolution_y=1350
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'
    scene.world=bpy.data.worlds.new("天光")
    scene.world.color=(.15,.185,.25)
    scene.render.engine='CYCLES'
    scene.cycles.samples=12
    collection=bpy.data.collections.new("对照摄影 · 不导出")
    scene.collection.children.link(collection)
    def add(name,data,position,focus):
        obj=bpy.data.objects.new(name,data)
        collection.objects.link(obj)
        obj.location=position
        obj.rotation_euler=(Vector(focus)-obj.location).to_track_quat('-Z','Y').to_euler()
        obj.hide_set(True)
        return obj
    scale=height/1.81
    focus=Vector(centre or (0.,0.,height*.5))
    span=extent or height*1.19
    for name,direction in [('正面',(0,-1,0)),('左侧',(1,0,0)),('背面',(0,1,0)),
                           ('右侧',(-1,0,0)),('斜侧',(.62,-.84,.027))]:
        data=bpy.data.cameras.new(name)
        data.type="ORTHO"
        data.ortho_scale=span
        data.clip_start=.001
        cam=add(name,data,focus+Vector(direction)*4.1*scale,focus)
        if name=='正面':scene.camera=cam
    if face:
        data=bpy.data.cameras.new('表情')
        data.lens=77.
        data.clip_start=.003
        add('表情',data,Vector(face)+Vector((.045,-.839,.01))*scale,face)
    for name,pos,power,size,col in [('主光',(-2,-2.7,2.4),242,2.22,(1.,.877,.77)),
                                   ('柔光',(1.82,-1.75,1.14),132,2.6,(.74,.87,1.)),
                                   ('轮廓',(.21,1.6,2.5),366,1.91,(1.,.897,.74))]:
        data=bpy.data.lights.new(name,'AREA')
        data.energy=power*scale**2
        data.shape='DISK'
        data.size=size*scale
        data.color=col
        add(name,data,focus+Vector(pos)*scale,focus)
    for area in bpy.context.screen.areas if bpy.context.screen else []:
        if area.type!='VIEW_3D':continue
        area.spaces.active.shading.color_type='MATERIAL'
        area.spaces.active.overlay.show_extras=False
        area.spaces.active.overlay.show_floor=False
        area.spaces.active.overlay.show_axis_x=False
        area.spaces.active.overlay.show_axis_y=False
        region=area.spaces.active.region_3d
        region.view_distance=span*1.04
        region.view_rotation=Quaternion((1,0,0),pi/2)
        region.view_perspective='ORTHO'
        region.view_location=focus
    path=Path(path)
    path.parent.mkdir(parents=True,exist_ok=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
