import numpy as np, subprocess, os
from scipy.io import wavfile
from scipy.signal import find_peaks
P=os.path.join(os.path.dirname(os.path.abspath(__file__)),'录音'); sr=48000; N=90*sr
mix=np.zeros((N,2),np.float32); cache={}; used=set()
def load(name):
 if name not in cache:
  raw=subprocess.check_output(['ffmpeg','-v','error','-i',f'{P}/{name}.mp3','-t','50','-f','f32le','-ac','2','-ar',str(sr),'-'])
  cache[name]=np.frombuffer(raw,np.float32).reshape(-1,2).copy()
 used.add(name+'.mp3'); return cache[name]
def add(name,start,duration,offset=0,gain=.1,fade=.2,pan=0):
 a=load(name); n=int(duration*sr); i=int(offset*sr); x=a[i:i+n].copy(); n=len(x)
 if not n:return
 # calibrate by RMS with bounded gain
 rms=np.sqrt(np.mean(x*x)+1e-12); x*=min(gain/max(rms,1e-5),5)
 f=min(int(fade*sr),n//2)
 if f: x[:f]*=np.linspace(0,1,f)[:,None]; x[-f:]*=np.linspace(1,0,f)[:,None]
 x[:,0]*=1-pan*.5; x[:,1]*=1+pan*.5
 j=int(start*sr); n=min(n,N-j); mix[j:j+n]+=x[:n]
def transient(name):
 a=load(name); m=np.max(np.abs(a),axis=1); block=480; e=np.array([m[i:i+block].max() for i in range(0,len(m)-block,block)])
 peaks,_=find_peaks(e,height=max(.08,np.max(e)*.35),distance=30)
 return peaks*.01
for name in ['doorlock','camera','chain','clink','ratchet','hinge','springs']:
 print(name,transient(name)[:20],flush=True)
# ambience
add('tick',0,5,0,.012,.5)
for t in [1.45,1.78,2.05,2.27,2.45,2.60,2.73,2.85,2.98,3.13,3.31,3.53,3.77]:
 add('ratchet',t,.10,.39,.035,.008)
# lock transient selected after inspection via dynamic peak
p=transient('doorlock'); off=max(0,float(p[0])-.02) if len(p) else 0
add('doorlock',3.87,1.0,off,.10,.01)
add('hinge',5.74,3.02,0,.045,.15)
add('gale',6.7,6.3,5,.035,1)
add('grass',9,4.4,8,.026,.7)
add('engine',13,25,8,.045,2)
add('chain',13,24,5,.024,2)
# metallic footfalls, deliberate repeated strikes from chain
p=transient('chain'); off=max(0,float(p[0])-.015) if len(p) else 0
for k in range(36):
 t=13+k*.69
 if t>37.5:break
 strength=.065*(1 if t<33 else max(.12,(38-t)/5))
 add('chain',t,.20,off,strength,.012,(-1 if k%2 else 1)*.25)
for t in [18.4,25.8,31.7]: add('steam',t,1.6,3,.045,.2)
add('fire',38,22,4,.035,1.5)
for t in [42,46.5,50]:add('clink',t,1,0,.035,.06, .3)
add('ratchet',54,1.4,5,.015,.2)
# shutter align strongest early transient
p=transient('camera'); off=max(0,float(p[0])-.01) if len(p) else 0
add('camera',60.04,.9,off,.11,.005)
add('grass',70,20,20,.032,2)
add('gale',70,20,20,.025,3)
add('birds',76,14,3,.035,2)
add('lapping',76,14,5,.030,2)
# restrained original struck tones
for t,f in [(61,659.25),(63.8,783.99),(66.7,587.33),(71,659.25),(74,783.99),(78,880),(82,659.25),(86,587.33)]:
 d=2.2; tt=np.arange(int(d*sr))/sr; env=np.exp(-tt*2.4)*np.minimum(1,tt/.008); tone=(np.sin(2*np.pi*f*tt)+.22*np.sin(2*np.pi*f*2.76*tt))*env*.012
 j=int(t*sr); mix[j:j+len(tone),0]+=tone; mix[j:j+len(tone),1]+=tone*.8
peak=np.max(np.abs(mix)); mix*=min(1,.89/peak)
wavfile.write(P+'/mix.wav',sr,(mix*32767).astype(np.int16))
open(P+'/used.txt','w').write('\n'.join(sorted(used))+'\n')
print('peak',np.max(np.abs(mix)),'duration',len(mix)/sr,flush=True)
