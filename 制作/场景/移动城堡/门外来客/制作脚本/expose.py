"""Expose a saved Blender shot, rendering only missing frames.
blender -b shot.blend -P expose.py -- OUT 3840 9 1-240 raw
"""
import bpy,sys,time,os,math
from pathlib import Path
s=bpy.context.scene
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]);out.mkdir(exist_ok=True,parents=True)
w=int(args[1]);n=int(args[2]);ff=args[3] if len(args)>3 else '1-'+str(s.frame_end)
flags=set(args[4:])
frames=[]
for name in ff.split(','):
 if '-' in name:
  a,b=map(int,name.split('-'));frames+=list(range(a,b+1))
 else:frames.append(int(name))
p=bpy.context.preferences.addons['cycles'].preferences
if 'cpu' not in flags:
 p.compute_device_type='METAL';p.refresh_devices()
 for v in p.devices:v.use=v.type=='METAL'
 s.cycles.device='GPU'
else:s.cycles.device='CPU'
if 'eevee' in flags:s.render.engine='BLENDER_EEVEE';s.eevee.taa_render_samples=n
s.render.resolution_percentage=100;s.render.resolution_x=w;s.render.resolution_y=2*round(w*67/320)
s.cycles.use_denoising='raw' not in flags
s.cycles.samples=n;s.cycles.use_auto_tile=True;s.cycles.tile_size=int(os.getenv('BIRD_TILE','896'))
s.cycles.use_adaptive_sampling=n>5;s.cycles.adaptive_min_samples=max(2,n//3);s.cycles.adaptive_threshold=.072
s.render.use_persistent_data=True
if 'steady' in flags:s.render.use_motion_blur=False
if 'nooptics' in flags:s.camera.data.dof.use_dof=False
if 'flat' in flags:s.cycles.max_bounces=2;s.cycles.glossy_bounces=1;s.cycles.diffuse_bounces=1
if 'exr' in flags:
 s.render.image_settings.file_format='OPEN_EXR';s.render.image_settings.color_depth='16';s.render.image_settings.exr_codec='DWAA';s.render.image_settings.quality=94
 ext='exr'
elif 'png' in flags:
 s.render.image_settings.file_format='PNG';s.render.image_settings.color_depth='16';s.render.image_settings.compression=12;ext='png'
else:
 s.render.image_settings.file_format='JPEG';s.render.image_settings.quality=99 if w>1800 else 95;ext='jpg'
s.render.image_settings.color_mode='RGB'
if 'speed' in flags:
 s.cycles.max_bounces=3;s.cycles.diffuse_bounces=1;s.cycles.glossy_bounces=2;s.cycles.transmission_bounces=2
print('CAMERA',s.name,w,n,flags,s.render.engine,s.cycles.device,flush=True)
for f in frames:
 if not 1<=f<=s.frame_end:raise ValueError(f)
 path=out/f'{f:04d}.{ext}'
 if path.is_file() and path.stat().st_size>5000 and 'redo' not in flags:continue
 if (out/'STOP').exists():break
 t=time.time();s.frame_set(f);s.render.filepath=str(out/f'next{f:04d}.{ext}')
 bpy.ops.render.render(write_still=True)
 os.replace(s.render.filepath,path)
 print('FRAME',f,round(time.time()-t,3),path.stat().st_size,flush=True)
