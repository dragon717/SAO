"""Master timeline, Blender 5.2 Video Sequencer. Media is relative to master."""
import bpy,os
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene;s.name='门外来客 · 24 fps'
s.render.fps=24;s.render.fps_base=1.
s.render.resolution_x=3840;s.render.resolution_y=2160;s.render.resolution_percentage=100
s.view_settings.view_transform='Standard';s.frame_start=1;s.frame_end=2160
s.render.image_settings.media_type='VIDEO';s.render.ffmpeg.format='MPEG4';s.render.ffmpeg.codec='H264';s.render.ffmpeg.audio_codec='AAC'
s.render.filepath='//放映/重剪.mp4'
seq=s.sequence_editor_create()
f=1
keys=['01','02','03','04','05','06','07a','07b','08','09a','09b','10','11','12','13']
marks=['荒野之钥','第一缕风','脚下的重量','升空','传动','穿窗','炉火','茶','反拍','星盘','床幔','高窗','花海','河湾','余光']
counts=[223,89,228,252,72,120,168,120,180,153,75,84,216,60,120]
for name,key,n in zip(marks,keys,counts):
 path=root/'剪辑底片'/(key+'.mp4')
 if path.is_file():
  clip=seq.strips.new_movie(key+' '+name,str(path),2,f)
  clip.filepath='//剪辑底片/'+path.name
  clip.frame_final_duration=n
  s.timeline_markers.new(name,frame=f)
 f+=n
snd=seq.strips.new_sound('山风与钟声',str(root/'声音'/'门外来客.wav'),1,1)
snd.sound.filepath='//声音/门外来客.wav'
for f,v in [(1,0.),(3,1.),(2142,1.),(2160,0.)]:snd.volume=v;snd.keyframe_insert('volume',frame=f)
s.frame_set(86)
for area in bpy.context.screen.areas:
 if area.type=='VIEW_3D':
  area.type='SEQUENCE_EDITOR'
  area.spaces.active.view_type='SEQUENCER_PREVIEW'
bpy.context.preferences.filepaths.save_version=0
print('Edit',len(seq.strips),'strips',s.frame_end,flush=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'门外来客·剪辑台.blend'),relative_remap=False,compress=True)
