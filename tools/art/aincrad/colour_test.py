"""Find isolated chromatic discontinuities and exposed missing-texture colours in the encoded master."""
from pathlib import Path
import subprocess as sp,numpy as np
from release import OUTPUT,sha,QA,save,bounds,SEQ
def test():
    size=(320,180)
    cmd=['ffmpeg','-nostdin','-xerror','-v','error','-hwaccel','videotoolbox','-i',str(OUTPUT),
       '-map','0:v:0','-fps_mode','passthrough','-filter_threads','3',
       '-vf','scale=320:180:flags=area:in_range=tv:out_range=full:in_color_matrix=bt709',
       '-pix_fmt','rgb24','-f','rawvideo','-']
    means=[];area=[]
    with sp.Popen(cmd,stdout=sp.PIPE) as reader:
        while True:
            data=reader.stdout.read(320*180*3)
            if not data:break
            image=np.frombuffer(data,dtype=np.uint8).reshape(-1,3)
            means.append(image.mean(axis=0))
            r,g,b=image.T.astype(np.int16)
            magenta=(r>150)&(b>150)&(r-g>53)&(b-g>53)
            area.append(float(magenta.mean()))
        assert reader.wait()==0
    assert len(area)==2160
    rgb=np.array(means)
    reports=[]
    for i in SEQ:
        a,b=bounds(i)
        portion=rgb[a-1:b]
        deviation=np.abs(portion[1:-1]-.5*(portion[:-2]+portion[2:])).max(axis=1)
        peak=int(np.argmax(deviation))
        reports.append({'shot':i,'max_departure':round(float(deviation[peak]),3),'at_frame':a+1+peak,
          'max_magenta_fraction':max(area[a-1:b])})
    all_frames={'sha256':sha(OUTPUT),'decoded':len(area),'grid':size,
        'test':'Peak absolute per-channel departure from the average level of two neighbouring frames within each shot. Magenta mask R and B over 150 and both more than 53 above G.',
        'max_magenta_fraction':max(area),'over_1pct':[k+1 for k,f in enumerate(area) if f>.01],
        'opening_rgb_105_through_109':np.round(rgb[104:109],2).tolist(),'shots':reports}
    save(QA/'逐帧色偏检查.json',all_frames)
    print(all_frames['decoded'],all_frames['over_1pct'],all_frames['opening_rgb_105_through_109'])
    print('Largest departure',max(reports,key=lambda item:item['max_departure']))
    assert not all_frames['over_1pct'] and max(x['max_departure'] for x in reports)<31.
if __name__=='__main__':test()
