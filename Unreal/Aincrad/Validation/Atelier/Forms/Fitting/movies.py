#!/usr/bin/env python3
from pathlib import Path
import re,json,subprocess,sys
film,report,dest=map(Path,sys.argv[1:])
data=report.read_text()
names=re.findall(r"^Start (\d+) at \S+ (.*)$",data,re.M)
sections=re.findall(r'^CHAPTER (\d+) frames=(\d+) margin_mm=(\S+) outside=(\d+)',data,re.M)
assert len(sections)==len(names) and len(sections)>0
meta=film.with_suffix('.ffmeta')
seq=[';FFMETADATA1','title=艾恩葛朗特 · 动作与试装','artist=风见原野']
n=0
for i,((m,title),(j,frames,margin,outside)) in enumerate(zip(names,sections)):
 assert m==j and int(outside)==0 and float(margin)>0
 seq.extend(['[CHAPTER]','TIMEBASE=1/60','START='+str(n),'END='+str(n+int(frames)),'title='+str(i+1).zfill(2)+'  '+title])
 n+=int(frames)
meta.write_text('\n'.join(seq)+'\n')
subprocess.run(['ffmpeg','-loglevel','error','-nostdin','-y','-i',str(film),'-f','ffmetadata','-i',str(meta),'-map','0:v:0','-map_metadata','1','-map_chapters','1','-c:v','copy','-movflags','+faststart',str(dest)],check=True)
out=json.loads(subprocess.check_output(['ffprobe','-v','error','-of','json','-show_chapters','-show_streams',str(dest)]))
s=out['streams'][0]
assert len(out['chapters'])==len(names) and s['r_frame_rate']=='60/1' and int(s['nb_frames'])==n and s['width']==1920 and s['height']==1080
print(n,s['duration'],dest.stat().st_size, 'bytes',len(out['chapters']),'chapters')
