"""Recover three clock-locked orchestral buses from the film's eight dry tracks.
Environmental recordings and on-screen cues remain spatial sources in the game.
"""
from pathlib import Path
from dubbing import build,load,empty,amp,DEST,FRAMES,SR,loudness,limit
import numpy as np
from scipy.io import wavfile
import subprocess as sp,hashlib,json
from cue_sheet import D
base=DEST/'game'
base.mkdir(parents=True,exist_ok=True)
groups={k:empty() for k in ('hymn','stride','summit')}
x=build(groups)
residual=np.max(np.abs(sum(groups.values())-x))
assert residual<3e-6,residual
# Keep the full orchestral phrase in sync in all zones. Use one volume envelope
# for the three stems so their phase and relative gain never pump independently.
def peak(x):return np.max(np.abs(x).reshape(-1,120,2),axis=(1,2))
x1=limit(x,-19.,1.47,5.8,.014,.42)
weights=np.divide(x1,x,out=np.ones_like(x),where=np.abs(x)>1.e-8)
rms=np.sqrt(np.sum(x*x,axis=1))
i=np.flatnonzero(rms>1.e-6)
gain=np.interp(np.arange(len(x)),i,weights[i,np.argmax(abs(x[i]),axis=1)]).astype('f')
gain*=amp(20*np.log10(.906/max(.001,np.max(np.abs(x1)))))
summed=empty();report={'max_abs_dry_error':float(residual),'tracks':[]}
for key,v in groups.items():
    v*=gain[:,None]
    maximum=float(np.max(np.abs(v)))
    assert maximum<1.,maximum
    p=base/(key+'.mp3')
    sp.run(['ffmpeg','-v','error','-nostdin','-y','-f','f32le','-ar','48000','-ac','2','-i','-','-c:a','libmp3lame','-b:a','192k','-ar','48000',p],input=v.astype('<f4',copy=False).tobytes(),check=True)
    raw=sp.check_output(['ffmpeg','-v','error','-nostdin','-i',p,'-f','f32le','-'])
    dec=np.frombuffer(raw,'<f4').reshape(-1,2)
    assert len(dec)==FRAMES
    summed+=dec
    report['tracks'].append(dict(name=key,frames=len(dec),channels=2,rate=SR,peak=float(abs(dec).max()),
        mp3_sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
    print(key,len(dec),maximum,flush=True)
wavfile.write(base/'test.wav',SR,summed)
report['decoded_sum']=loudness(base/'test.wav')
print(report['decoded_sum'],flush=True)
(D/'实机三轨校验.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
