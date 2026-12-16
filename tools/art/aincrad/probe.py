"""Capture a static environment reflection from the same square with the transfer stone removed."""
from pathlib import Path
import bpy,sys,os
sys.path.insert(0,str(Path(__file__).parent))
from cinema import *
s=bpy.context.scene
# All directions with the same 180 m radius, independent of the filming direction.
for ob in s.objects:
    if ob.get('game') in ('outskirts','perimeter','district','trees','garden') and ob.location.length>195:ob.hide_render=True
s.frame_set(298)
for ob in s.objects:
    if ob.get('game') in ('traveller','crystal') or ob.name.startswith(('Salt light','Return through','Dove ','Low mist')):
        ob.hide_render=True
    if ob.type=='LIGHT' and ob.data.type!='SUN':ob.hide_render=True
s.timeline_markers.clear()
data=bpy.data.cameras.new('Reflection')
cam=link('Probe',data,s.collection)
cam.location=(0,0,3.4);target(cam,(4,0,3.4))
s.camera=cam
data.type='PANO'
data.panorama_type='EQUIRECTANGULAR'
data.clip_end=12000.
prefs=bpy.context.preferences.addons['cycles'].preferences
try:
    prefs.compute_device_type='METAL'
    prefs.refresh_devices()
    for d in prefs.devices:d.use=d.type=='METAL'
    if any(d.use for d in prefs.devices):s.cycles.device='GPU'
except TypeError:pass
r=s.render;r.engine='CYCLES';r.use_compositing=False;r.use_motion_blur=False
r.resolution_x=2048;r.resolution_y=1024;r.resolution_percentage=100
r.image_settings.file_format='OPEN_EXR';r.image_settings.color_mode='RGB';r.image_settings.color_depth='16'
s.cycles.samples=8;s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1;s.cycles.use_denoising=True
s.cycles.use_adaptive_sampling=True;s.cycles.adaptive_threshold=.138
r.filepath=str(WORK/'library'/'square.exr')
bpy.ops.render.render(write_still=True)

