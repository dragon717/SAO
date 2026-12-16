"""Decode the actual film, checking timelines, pictures and decoded sound.
The reduced pictures here are QA data only. Do not feed them to the encoder.
"""
import numpy as np, subprocess as sp, csv,json,os,time,sys,argparse
from pathlib import Path
from release import SHOTS,R,M,OUTPUT,AUDIO,QA,PRESS,sha,validate,save,bounds
from PIL import Image
def decode(path,size=(224,126)):
    w,h=size
    command=['ffmpeg','-nostdin','-v','error','-xerror','-threads','3','-hwaccel','videotoolbox',
        '-i',str(path),'-map','0:v:0','-fps_mode','passthrough','-filter_threads','3',
        '-vf',f'scale=w={w}:h={h}:flags=area:in_range=tv:out_range=full:in_color_matrix=bt709:out_color_matrix=bt709',
        '-pix_fmt','gray','-f','rawvideo','-']
    return np.frombuffer(sp.check_output(command),np.uint8).reshape((-1,h,w))
def audio(path,seconds):
    def mono(p):
        return np.frombuffer(sp.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-i',p,'-map','0:a:0','-ac','1',
              '-t',str(seconds),'-ar','48000','-f','f32le','-']),'<f4')
    ref=mono(AUDIO);decoded=mono(path)
    assert len(ref)==len(decoded)==round(48000*seconds),(len(ref),len(decoded))
    assert np.isfinite(decoded).all()
    # Closest waveform match in half-second windows near the start and end and at the main cues.
    offsets=[]
    for t in [1.3,7.5,16.5,22.5,34.8,41.5,61.5,73.5,82,86.25,seconds-.87]:
        if t+.36>seconds:continue
        pos=round(t*48000)
        source=ref[pos-12000:pos+12000]
        sample=decoded[pos-14048:pos+14048]
        corr=np.correlate(sample,source,mode='valid')
        d=int(np.argmax(corr))-2048
        offsets.append({'s':t,'offset_samples':d,'coherence':round(float(np.corrcoef(source,sample[2048+d:2048+d+24000])[0,1]),7)})
    r=sp.run(['ffmpeg','-nostdin','-hide_banner','-i',path,'-map','0:a:0','-af',
       'loudnorm=I=-16:LRA=12:TP=-1.9:print_format=json','-f','null','-'],capture_output=True,check=True)
    s=r.stderr.decode('utf-8',errors='replace')
    loud=json.loads(s[s.rindex('{'):s.rindex('}')+1])
    return {'program_samples_per_channel':len(decoded),'time_alignment':offsets,'loudness':{k:v for k,v in loud.items() if k.startswith('input')}}
def shots(path,seq,out):
    indices=[i for group in seq for i in range(bounds(group)[0],bounds(group)[1]+1)]
    stream,_=validate(path,len(indices))
    print('Container OK',len(indices),flush=True)
    videos=decode(path)
    assert len(videos)==len(indices)
    lum=videos.mean((1,2));spread=videos.std((1,2))
    diff=np.zeros(len(lum));diff[1:]=np.abs(videos[1:].astype(np.int16)-videos[:-1]).mean((1,2))
    repeated=np.where(diff[1:]==0)[0]+1
    all_rows=[]
    data={'name':path.name,'sha256':sha(path),'bytes':path.stat().st_size,
        'decoded_count':len(lum),'checks':'224x126 BT.709 full range gray, average absolute frame difference',
        'exact_gray_repeats':[indices[j] for j in repeated],
        'uniform_frames':[indices[j] for j in np.flatnonzero(spread<.5)],'shots':[]}
    # Detect single-frame outliers independently from flat white transition frames.
    flashes=[]
    for i in range(1,len(lum)-1):
        if indices[i-1]+1!=indices[i] or indices[i+1]!=indices[i]+1:continue
        if indices[i] in [bounds(j)[0] for j in seq] or indices[i] in [bounds(j)[1] for j in seq]:continue
        excursion=min(abs(lum[i]-lum[i-1]),abs(lum[i]-lum[i+1]))
        if excursion>21 and (lum[i]-lum[i-1])*(lum[i]-lum[i+1])>0:
            flashes.append({'frame':indices[i],'amount':round(float(excursion),4)})
    data['isolated_level_spikes']=flashes
    print('Level spikes',flashes,flush=True)
    start=0
    for i in seq:
        a,b=bounds(i);n=b+1-a;stop=start+n
        frames=np.arange(a,b+1)
        changes=diff[start+1:stop]
        top=np.argsort(changes)[::-1][:4]+1
        stats=dict(shot=i,first=a,last=b,mean_level=float(np.round(np.mean(lum[start:stop]),3)),
            low=float(np.round(np.min(lum[start:stop]),3)),high=float(np.round(np.max(lum[start:stop]),3)),
            cut_delta=round(float(diff[start]),3),median_motion=round(float(np.median(changes)),3),
            max_motion=[[int(a+k),round(float(diff[start+k]),3)] for k in top])
        data['shots'].append(stats)
        all_rows.extend([[a+k,i,round(lum[start+k],4),round(spread[start+k],4),round(diff[start+k],4),int(k==0)] for k in range(n)])
        start=stop
    print('Video OK',len(videos),'repeat',data['exact_gray_repeats'],'uniform',data['uniform_frames'],flush=True)
    data['sound']=audio(path,len(indices)/24.)
    print(data['sound'],flush=True)
    with (out/'逐帧解码.csv').open('w',encoding='utf-8-sig',newline='') as f:
        t=csv.writer(f);t.writerow(['绝对帧号','镜号','平均亮度','帧内标准差','与前帧平均绝对差','分镜首帧'])
        t.writerows(all_rows)
    save(out/'放映复验.json',data)
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--test',type=int,nargs='+')
    arg=ap.parse_args()
    if arg.test:shots(M/'test.mp4',arg.test,M)
    else:shots(OUTPUT,list(range(1,len(SHOTS)+1)),QA)
