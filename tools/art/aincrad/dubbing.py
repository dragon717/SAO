"""Picture-locked dynamic mix. Holds space for dialogue-range ambience and separate sound effects."""
from pathlib import Path
import numpy as np
import math,json,os,subprocess as sp
from scipy.io import wavfile as wav
from scipy import ndimage,signal
from epic import DEST
from music import SR,STUDIO,FRAMES,empty,amp,filter_sound,room,envelope,wave
from master_sound import loudness

def limit(x,threshold,ratio,knee=6.,attack=.024,release=.237):
    # Stereo linked broad-knee compression, with true synchronised gain through pauses.
    step=240;samples=len(x)//step
    blocks=x[:step*samples].reshape(samples,step,2)
    peak=np.max(np.abs(blocks),axis=(1,2));rms=np.sqrt(np.mean(blocks**2,axis=(1,2)))
    detector=peak*.227+rms*.773
    detector=ndimage.maximum_filter1d(detector,size=5,mode='nearest')
    amount=20.*np.log10(detector+1.e-8)-threshold
    reduction=np.where(amount>knee*.5,amount,np.maximum(.0,amount+knee*.5)**2/(2.*knee))*(1.-1./ratio)
    a=math.exp(-.005/attack);r=math.exp(-.005/release);old=0.
    result=[]
    for q in reduction:
        w=a if q>old else r
        old=w*old+(1-w)*q
        result.append(old)
    smooth=ndimage.gaussian_filter1d(result,1.87)
    gain=np.interp(np.arange(len(x),dtype=np.float32)/step,np.arange(samples),amp(-smooth)).astype('f')
    return x*gain[:,None]

def load(base,name):
    sr,v=wav.read(base/(name+'.wav'))
    assert sr==SR and v.shape==(FRAMES,2)
    return v
def colour(source,cutoff,amount):
    low=filter_sound(source,cutoff)
    return low+(source-low)*amp(amount)
def build(groups=None):
    # High pass, low pass, direct trim, hall tail, return, presence.
    sources={
      'low':(37,8361,-.37,2.73,-10.82,-.847),
      'motion':(71,11419,2.64,1.97,-12.61,-.937),
      'bows':(89,12741,-.47,3.21,-8.97,-1.576),
      'brass':(46,11622,-1.74,3.92,-7.61,-1.988),
      'solo':(102,14721,1.481,2.89,-9.639,-.994),
      'skins':(38,11844,.317,2.771,-8.487,-.679),
      'metal':(75,13573,-2.18,4.781,-11.318,-.883),
      'foundation':(28,186,-.147,0.,-90.,.0)}
    master=empty()
    for j,(key,(hp,lp,gain,space,ret,presence)) in enumerate(sources.items()):
        track=load(DEST,key)
        track=filter_sound(filter_sound(track,hp,'highpass'),lp)
        if presence:track=colour(track,1940.,presence)
        if space:
            back=room(track,space,ret,3791+19*j)
            back=filter_sound(filter_sound(back,114,'highpass'),7861)
            track+=back
            del back
        if key in ('brass','bows'):
            track=limit(track,-20.41,1.41,6.2,.029,.31)
        if key=='skins':
            track=limit(track,-18.3,1.49,5.7,.041,.23)
        if groups is not None:
            bus='hymn' if key in ('bows','solo') else 'summit' if key in ('brass','metal') else 'stride'
            groups[bus]+=track*amp(gain)
        master+=track*amp(gain)
        del track
    # Leave air ahead of the reveal. Do not hard-gate the early room returns.
    contour=[(0,.0),(.916,.74),(2.,.893),(6.81,1.),(7.04,.943),(7.265,.017),(7.399,.014),
        (7.478,.26),(7.527,.917),(8.,1.),(16.2,1.02),(16.74,1.),(20.79,.96),(22.443,.767),
        (23.81,.83),(26.26,.88),(28.56,.984),(35.33,1.),(38.83,.966),(41.396,.74),
        (41.65,.67),(42.82,.948),(45.,.993),(50.,1.),(53.841,.87),(55.068,.988),
        (60.,1.),(61.52,.89),(66.,1.),(67.547,1.),(70.54,.94),(72.461,.99),(72.751,.719),
        (72.983,.102),(73.332,.051),(73.437,.219),(73.497,1.),(80.,1.031),(83.64,1.),(86.371,.987),
        (87.113,.96),(88.166,.738),(89.246,.338),(89.866,.026),(89.984,.0)]
    gain_curve=envelope(contour)[:,None]
    balance=envelope([(0.,1.),(7.,1.),(8.,1.092),(14.,1.067),(16.,1.),(22.6,1.103),
                      (27.1,1.123),(30.16,1.129),(34.7,1.),(37.,1.),(41.31,.92),(41.824,1.19),(47.7,1.221),
                      (50.66,1.081),(55.4,1.042),(61.1,1.),(69.,.984),(72.,.983),(73.5,1.043),(90.,1.046)])[:,None]
    master*=gain_curve
    master*=balance
    if groups is not None:
        for part in groups.values():
            part*=gain_curve
            part*=balance
    else:wave(DEST/'score_raw.wav',master)
    return master
def premix(music,gain=-2.31):
    street=load(STUDIO,'town')
    field=load(STUDIO,'wind')
    # In the first treetop shot the bird chorus shares the solo violin's register.
    # Ease back only the high frequencies in that part of the location recording.
    soft=filter_sound(field,2176.)
    birds=envelope([(0.,.7),(38.,.7),(41.7,.453),(47.691,.413),(52.,.57),(56.,.73),(61.7,.813),(68.,1.),(90.,1.)])
    field=soft+(field-soft)*birds[:,None]
    fx=load(STUDIO,'relay')+street*.724+field*.904
    # Preserve the street and wind on the master bus. Near silence at 73.2 s is deliberate.
    ambience=envelope([(0.,1.36),(6.47,1.21),(7.52,1.),(9.33,1.48),(18.,1.34),(22.56,1.189),
        (28.47,1.239),(32.,1.32),(34.91,1.084),(38.,.911),(42.,.869),(54.,1.023),
        (61.3,1.23),(67.32,1.38),(72.79,1.236),(73.02,.34),(73.313,.197),(73.591,1.041),(84.,1.08),(89.99,.0)])
    dry=fx*ambience[:,None]
    voiced=music*amp(gain)
    full=limit(dry+voiced,-18.461,1.52,5.8,.019,.327)
    full=filter_sound(full,24.,'highpass')
    # A short look-ahead tames isolated transients before final integrated loudness measurement.
    clip=np.max(np.abs(full.reshape(-1,120,2)),axis=(1,2))
    guard=ndimage.maximum_filter1d(clip,19,mode='nearest')
    guard=ndimage.maximum_filter1d(guard,5)
    ratio=np.minimum(1.,.731/np.maximum(guard,.01))
    shape=np.interp(np.arange(len(full),dtype='f')/120.,np.arange(len(clip)),ndimage.gaussian_filter1d(ratio,1.13)).astype('f')
    full*=shape[:,None]
    for key,signal in [('ambience',dry),('score',voiced),('premix',full)]:
        wave(DEST/(key+'.wav'),signal)
    blocks=full.reshape(90,SR,2)
    level=10.*np.log10(np.mean(blocks**2,axis=(1,2))+1.e-9)
    print('Per second',[round(float(s),1) for s in level],flush=True)
    return level
def master(name='master'):
    src=DEST/'premix.wav';dest=DEST/(name+'.wav')
    target='loudnorm=I=-16.2:LRA=15:TP=-1.9'
    r=sp.run(['ffmpeg','-nostdin','-v','info','-i',str(src),'-af',target+':print_format=json','-f','null','-'],text=True,capture_output=True,check=True)
    values=json.loads(r.stderr[r.stderr.rindex('{'):r.stderr.rindex('}')+1])
    measured='measured_I={input_i}:measured_TP={input_tp}:measured_LRA={input_lra}:measured_thresh={input_thresh}:offset={target_offset}'.format(**values)
    chain=target+':'+measured+f':linear=true:print_format=summary,aresample=48000,apad=whole_len={FRAMES},atrim=end_sample={FRAMES}'
    sp.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(src),'-af',chain,'-ar',str(SR),'-ac','2','-c:a','pcm_s24le',str(dest)],check=True)
    hz,data=wav.read(dest)
    assert hz==SR and data.shape==(FRAMES,2)
    result=loudness(dest)
    print('Calibrated master',result['input_i'],'LUFS',result['input_tp'],'dBTP',result['input_lra'],'LU range',len(data),'sample frames',flush=True)
    (DEST/'levels.json').write_text(json.dumps({'pre':values,'print':result},indent=2))
if __name__=='__main__':
    score=build()
    premix(score)
    master()
