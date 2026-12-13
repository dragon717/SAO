"""Blender staging for the existing playable regions. No simulator or live
player is needed. --assembly only exports edited structural members.
"""
import argparse
import sys
from pathlib import Path
import json
import math
import bpy
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from stage_solids import author,write_plan,PLACES,C,attach,collection
from stage_land import landscape,actors

def cameras(scene,region,source):
    collection_=collection('04 · 尺度检查与灯光',scene.collection)
    world=bpy.data.worlds.new(PLACES[region]+" · 天光")
    world.color=(.407,.521,.685)
    if not world.node_tree:world.use_nodes=True
    background=next(node for node in world.node_tree.nodes if node.type=='BACKGROUND')
    background.inputs['Color'].default_value=(.418,.633,.911,1.)
    background.inputs['Strength'].default_value=.739
    scene.world=world
    scene.unit_settings.system='METRIC'
    scene.render.engine='CYCLES'
    scene.render.resolution_percentage=100
    scene.render.resolution_x=1536
    scene.render.resolution_y=864
    scene.cycles.samples=12
    scene.cycles.use_denoising=True
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    light=bpy.data.lights.new("山风",'SUN')
    light.energy=3.1
    light.angle=math.radians(4.)
    light.color=(1.,.894,.738)
    sun=attach('山风',light,collection_)
    sun.location=(12,-9,14)
    sun.rotation_euler=Vector((-.61,.31,-1.)).to_track_quat('-Z','Y').to_euler()
    sun.hide_set(True)
    def look(label,eye,target,lens):
        data=bpy.data.cameras.new(label)
        data.lens=lens
        data.clip_start=.015
        data.clip_end=750.
        obj=attach(label,data,collection_)
        obj.location=C@Vector(eye)
        obj.rotation_euler=(C@Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
        obj.hide_set(True)
        if scene.camera is None:scene.camera=obj
        return obj
    if region=='meadow':
        look('河畔全景',(28.,16.4,27.),(-1.,1.72,-4.6),37)
        look('看桥',(6.03,2.75,-.34),(11.6,.59,-4.8),31)
        look('侧看角色',(12.32,1.641,11.876),(11.69,1.426,10.22),40.)
        look('看塔',(13.8,7.,-5.4),(8.,4.84,-15.),42.)
        p=Vector(source['layout']['cottage']['position'])
        look('房内回望',p+Vector((-.3,1.33,-1.485)),p+Vector((.28,1.142,1.69)),18.)
        look('木屋入口',p+Vector((3.44,1.965,8.52)),p+Vector((0.,2.03,.76)),29.)
    elif region=='arena':look('回廊总场',(5.36,5.37,13.66),(0.,1.42,-3.2),29.)
    elif region=='coast':
        look('海岸站',(11.,8.,21.),(-3.,1.,3.6),32.)
        look('海上铁路',(23.,27.,46.),(45.,-.2,-65.),33.)
    else:look('转移水晶',(2.82,1.88,2.54),(1.05,1.12,-1.35),56.)

def build(path,output):
    survey=json.loads((path/'scene.json').read_text(encoding='utf8'))
    raw=(path/'geometry.bin').read_bytes()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    images={}
    for n,(key,title) in enumerate(PLACES.items()):
        scene=bpy.context.scene if n==0 else bpy.data.scenes.new(title)
        scene.name=title
        scene['windward']=key
        bpy.context.window.scene=scene
        author(scene,survey["parts"][key],survey["layout"])
        landscape(scene,raw,survey,key,images)
        actors(scene,survey,key)
        cameras(scene,key,survey)
        scene['placement_count']=sum(ob.get('count',0) for ob in scene.objects)
        scene['pieces']=len(survey["parts"][key]["blocks"])
    bpy.context.window.scene=bpy.data.scenes[PLACES['meadow']]
    for area in bpy.context.screen.areas:
        if area.type!='VIEW_3D':continue
        view=area.spaces.active
        view.overlay.show_floor=False
        view.overlay.show_axis_x=False
        view.overlay.show_axis_y=False
        view.overlay.show_extras=False
        view.shading.color_type='MATERIAL'
        view.region_3d.view_perspective='CAMERA'
    bpy.context.preferences.filepaths.save_version=0
    output.parent.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(output),compress=True)
    print('AUTHORED',output,flush=True)

def shoot(folder,shots):
    folder.mkdir(exist_ok=True,parents=True)
    for name in shots:
        target=next((s for s in bpy.data.scenes if name in s.objects),None)
        assert target,name
        bpy.context.window.scene=target
        target.camera=target.objects[name]
        target.render.threads_mode="FIXED"
        target.render.threads=4
        target.cycles.samples=6
        target.cycles.max_bounces=3
        target.cycles.transparent_max_bounces=11
        target.render.resolution_percentage=83
        target.render.filepath=str(folder/(name+'.png'))
        bpy.ops.render.render(write_still=True,scene=target.name)
        print('VIEW',name,flush=True)

def main(argv):
    cli=argparse.ArgumentParser()
    cli.add_argument('--survey',type=Path)
    cli.add_argument('--save-as',type=Path)
    cli.add_argument('--assembly',type=Path)
    cli.add_argument('--stills',type=Path)
    cli.add_argument('--view',nargs='+')
    opts=cli.parse_args(argv)
    if opts.survey:
        if not opts.save_as:cli.error("Select an explicit Blender output path")
        build(opts.survey.resolve(),opts.save_as.resolve())
    if opts.assembly:write_plan(opts.assembly.resolve())
    if opts.stills:shoot(opts.stills.resolve(),opts.view or ['河畔全景','海岸站','回廊总场'])
if __name__=="__main__":main(sys.argv[sys.argv.index('--')+1:])
