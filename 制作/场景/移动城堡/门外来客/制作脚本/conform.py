"""Join the editorial reels without another picture encode. All paths are relative."""
import sys,os,subprocess as sp,json,math
from pathlib import Path
home=Path(__file__).resolve().parents[1]
reels=home/'剪辑底片'
timeline=[('01',223),('02',89),('03',228),('04',252),('05',72),('06',120),('07a',168),('07b',120),('08',180),('09a',153),('09b',75),('10',84),('11',216),('12',60),('13',120)]
assert sum(n for key,n in timeline)==2160
lines=['ffconcat version 1.0']
for key,count in timeline:
 f=reels/(key+'.mp4')
 assert f.exists(),f
 meta=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(f)]))['streams'][0]
 assert (meta['width'],meta['height'],int(meta['nb_frames']),meta['avg_frame_rate'])==(3840,2160,count,'24/1'),(key,meta['nb_frames'])
 lines.append("file '"+f.name+"'")
 lines.append("duration %.9f"%(count/24))
lst=reels/'剪辑顺序.ffconcat';lst.write_text('\n'.join(lines)+'\n',encoding='utf8')
dest=home/'放映'/'门外来客·城堡鸟·90秒.mp4'
sp.run(['ffmpeg','-v','error','-nostdin','-y','-f','concat','-safe','0','-i',str(lst),'-i',str(home/'声音'/'门外来客.wav'),'-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-b:a','320k','-ar','48000','-af','afade=t=in:d=0.06,afade=t=out:st=89.21:d=0.79','-movflags','+faststart','-metadata','title=门外来客 · 城堡鸟','-metadata','comment=Blender / Godot 混合剪辑 · 24 fps · UHD 输出 · 包含低采样补帧和放大镜头',str(dest)],check=True)
print(dest, dest.stat().st_size)
