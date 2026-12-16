"""Print an exactly 90 s 48k stereo mix with conservative headroom for the AAC encode."""
from pathlib import Path
import re,json,subprocess as sp
from music import STUDIO,FRAMES,SR
from scipy.io import wavfile
def loudness(path):
    r=sp.run(['ffmpeg','-nostdin','-hide_banner','-loglevel','info','-i',str(path),'-af',
              'loudnorm=I=-16.5:LRA=12:TP=-1.75:print_format=json','-f','null','-'],text=True,stdout=sp.PIPE,stderr=sp.PIPE,check=True)
    return json.loads(r.stderr[r.stderr.rindex('{'):r.stderr.rindex('}')+1])
def print_mix():
    src=STUDIO/'mix-lin.wav';dest=STUDIO/'master.wav'
    values=loudness(src)
    measured='measured_I={input_i}:measured_TP={input_tp}:measured_LRA={input_lra}:measured_thresh={input_thresh}:offset={target_offset}'.format(**values)
    chain=f'loudnorm=I=-16.5:LRA=12:TP=-1.75:{measured}:linear=true:print_format=summary,aresample=48000,apad=whole_len={FRAMES},atrim=end_sample={FRAMES}'
    sp.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(src),'-af',chain,'-ar',str(SR),'-ac','2','-c:a','pcm_s24le',str(dest)],check=True)
    hz,clip=wavfile.read(dest)
    assert hz==SR and clip.shape==(FRAMES,2)
    result=loudness(dest)
    print('Stereo master',result['input_i'],'LUFS',result['input_tp'],'dBTP',result['input_lra'],'LU range',len(clip),'samples',flush=True)
    (STUDIO/'levels.json').write_text(json.dumps({'pre':values,'print':result},indent=2))
if __name__=='__main__':print_mix()
