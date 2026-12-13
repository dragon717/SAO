"""Render the actual meshes in the saved Blender file, without game shaders.
blender -b 制作/角色/原野剑士.blend -P tools/art/proof_sculpt.py -- OUT [angles...]
"""
import sys
from pathlib import Path
import math
import bpy
from mathutils import Vector

args=sys.argv[sys.argv.index('--')+1:]
directory=Path(args[0]).resolve()
directory.mkdir(parents=True,exist_ok=True)
views=args[1:] or ['face','left','profile','back','body','chest','turn','seam']
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=7
scene.cycles.use_adaptive_sampling=True
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.render.threads_mode="FIXED"
scene.render.threads=5
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.15
scene.view_settings.gamma=1.
scene.world.color=(.173,.202,.228)
scene.render.film_transparent=False
cam=scene.camera
arm=bpy.data.objects['AincradHumanoid']
cast=[item for item in arm.children if item.type=='MESH']
clay=bpy.data.materials.new('Plaster')
if not clay.node_tree:clay.use_nodes=True
shader=next(n for n in clay.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
shader.inputs['Base Color'].default_value=(.57,.555,.53,1.)
shader.inputs['Roughness'].default_value=.73
for obj in cast:
    for slot in obj.material_slots:slot.material=clay
for obj in scene.objects:
    if obj.type=='LIGHT':
        obj.data.color=(1.,.986,.965) if obj.name=='主光' else (.965,.981,1.)
        obj.data.energy={'主光':324,'柔光':71,'轮廓':285}[obj.name]
        obj.data.size={'主光':1.842,'柔光':2.661,'轮廓':2.193}[obj.name]
        if obj.name=='主光':
            obj.location=(-1.82,-2.21,3.09)
            obj.rotation_euler=(Vector((0.,0.,1.385))-obj.location).to_track_quat('-Z','Y').to_euler()
def edges():
    # A physical wire copy keeps the authoring quads visible instead of a
    # renderer-specific triangulation overlay.
    ink=bpy.data.materials.new("Topology")
    ink.diffuse_color=(.025,.034,.042,1.)
    if not ink.node_tree:ink.use_nodes=True
    surface=next(n for n in ink.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
    surface.inputs["Base Color"].default_value=(.013,.024,.033,1.)
    surface.inputs["Roughness"].default_value=.91
    for obj in cast:
        clone=obj.copy()
        clone.data=obj.data.copy()
        scene.collection.objects.link(clone)
        for slot in clone.material_slots:slot.material=ink
        for m in list(clone.modifiers):
            if m.type=='SUBSURF':clone.modifiers.remove(m)
        w=clone.modifiers.new("Control mesh","WIREFRAME")
        w.use_even_offset=False
        w.use_boundary=True
        w.use_relative_offset=False
        w.thickness=.000304 if obj.name in ('Face','Locks') else .00049
        w.offset=.93
        w.use_replace=True
shots={
    'face':(0.,.018,1.621,.431,820,918),
    'left':(44.,.061,1.621,.431,820,918),
    'profile':(90.,.016,1.623,.421,820,918),
    'opposite':(-65.,.046,1.621,.431,820,918),
    'back':(-139.,.112,1.626,.449,820,918),
    'chest':(12.3,.081,1.315,.938,853,1104),
    'turn':(-136.,.067,1.285,.988,853,1104),
    'seam':(-39.,.17,1.388,.673,917,884),
    'waist':(9.,.123,1.045,.571,853,918),
    'hip':(-52.,.082,.993,.672,853,918),
    'body':(-12.,.044,.903,1.966,740,1392),
    'reverse':(164.,.049,.903,1.966,740,1392),
    'plain':(-17.,.036,1.612,.389,820,918),
    'palm':(75.,.026,.789,.34,838,968),
    'wire':(29.,.04,1.574,.574,1120,1280)}
scene.frame_set(10)
for v in views:
    yaw,elev,h,span,w,h_px=shots[v]
    angle=math.radians(yaw)
    target=Vector((0.,.0,h))
    if v=='palm':target.x=.263; target.y=-.051
    cam.data.ortho_scale=span
    scene.render.resolution_x=w
    scene.render.resolution_y=h_px
    cam.location=target+Vector((math.sin(angle),-math.cos(angle),elev))*3.7
    cam.rotation_euler=(target-cam.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(directory/(v+".png"))
    if v=='wire': edges()
    for key in ("Locks","Flyaways"):
        if key in bpy.data.objects: bpy.data.objects[key].hide_render=v=='plain'
    bpy.ops.render.render(write_still=True)
    print("PROOF",v,"saved",flush=True)
