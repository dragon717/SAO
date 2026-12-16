"""Original chamber score for the 90 s cut. CC0 source performances from Versilian Studios.
No soundtrack, dialogue or audio from the reference videos is used.
"""
from pathlib import Path
from functools import lru_cache
from fractions import Fraction
import os,re,json,math,warnings
import numpy as np
import scipy.signal as sig
import scipy.io.wavfile as wav
from chamber import ROOT as LIB,sha
SR=48000
FRAMES=90*SR
ROOT=Path(os.environ.get('AINCRAD_WORK','build/sky100'))
STUDIO=ROOT/'sound'
STUDIO.mkdir(exist_ok=True,parents=True)
warnings.filterwarnings('ignore',category=wav.WavFileWarning)
rng=np.random.default_rng(89113)
def amp(db):return 10.**(db/20.)
def empty():return np.zeros((FRAMES,2),np.float32)
def pitch(p):
    if isinstance(p,(int,float)):return p
    name,sign,octave=re.fullmatch(r'([A-G])([#b]?)([0-9])',p).groups()
    return (int(octave)+1)*12+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[name]+{'#':1,'':0,'b':-1}[sign]
def resample(x,speed):
    f=Fraction(1./speed).limit_denominator(487)
    return sig.resample_poly(x,f.numerator,f.denominator,axis=0).astype('f')
def filter_sound(wave,freq,mode='lowpass',order=2):
    return sig.sosfilt(sig.butter(order,freq,mode,fs=SR,output='sos'),wave,axis=0).astype('f')
def reference(x,seconds=.165):
    size=min(len(x),int(seconds*SR))
    samples=np.mean(x[:len(x)//size*size].reshape(len(x)//size,-1)**2,axis=1)
    return max(1.e-7,np.sqrt(np.percentile(samples,92)))
def shape(x,attack,release):
    a=min(len(x),int(attack*SR));r=min(len(x),int(release*SR))
    if a:x[:a]*=np.sin(np.linspace(0,np.pi*.5,a,dtype='f'))[:,None]**2
    if r:x[-r:]*=np.cos(np.linspace(0,np.pi*.5,r,dtype='f'))[:,None]**2
    return x
def mix(track,x,t,gain,pan=.0,width=.82):
    i=int(t*SR);start=max(0,i);n=min(len(x)+min(0,i),len(track)-start)
    if n<=0:return
    a=x[max(-i,0):max(-i,0)+n]
    if a.ndim==1:a=np.broadcast_to(a[:,None],(len(a),2))
    mid=(a[:,0]+a[:,1])*.5
    side=(a[:,0]-a[:,1])*.5*width
    track[start:start+n,0]+=(mid+side)*float(gain)*math.sqrt(max(0.,1.-pan))
    track[start:start+n,1]+=(mid-side)*float(gain)*math.sqrt(max(0.,1.+pan))
def envelope(events,samples=FRAMES):
    t=np.arange(samples,dtype=np.float32)/SR
    return np.interp(t,[e[0] for e in events],[e[1] for e in events]).astype('f')
def room(track,seconds,level,seed=184):
    r=np.random.default_rng(seed)
    n=int(SR*seconds)
    t=np.arange(n,dtype=np.float32)/SR
    mix_bus=empty()
    for j in range(2):
        # A distinct return for each side of the masonry hall. High frequencies decay first.
        white=r.standard_normal(n,dtype=np.float32)
        ir=filter_sound(white,4360)*np.exp(-6.9078*t/seconds)
        ir+=filter_sound(white,1150)*np.exp(-4.77*t/seconds)*.39
        ir+=filter_sound(white,10200)*np.exp(-13.9*t/seconds)*.236
        ir=filter_sound(ir,116,'highpass')
        ir[:int(SR*.031)]=.0
        ir/=max(1.e-6,np.linalg.norm(ir))
        for k,delay in enumerate([.0143,.0271,.0426,.0572,.069,.0817,.1013]):
            ix=round(SR*(delay+r.uniform(-.0027,.0028)))
            ir[ix]+=(-1)**k*.311*math.exp(-13.*delay)
        channel=track[:,j]*.79+track[:,1-j]*.21
        mix_bus[:,j]=sig.oaconvolve(channel,ir,mode='full')[:FRAMES]*amp(level)
    return mix_bus
def wave(path,data):
    assert data.shape==(FRAMES,2) and np.all(np.isfinite(data))
    wav.write(str(path),SR,data.astype(np.float32))
    print(path.name,'peak',round(20*np.log10(max(1.e-9,float(np.abs(data).max()))),1),'rms',round(20*np.log10(float((data**2).mean()))*.5,1),flush=True)
@lru_cache(maxsize=14)
def raw_sample(key):
    rate,a=wav.read(LIB/key)
    x=a.astype(np.float32)/(float(np.iinfo(a.dtype).max) if a.dtype.kind in 'iu' else 1.)
    if x.ndim==1:x=np.column_stack((x,x))
    row=round(rate*.011)
    chunks=np.mean(x[:len(x)//row*row].reshape(-1,row*2)**2,axis=1)
    onset=max(.0,(np.argmax(chunks>(chunks.max()*.00173))*row/rate)-.019)
    level=np.sqrt(max(.0000000001,np.percentile(chunks,98)))
    return x[round(onset*rate):],float(level),rate
class Stage:
    def __init__(self):
        self.events=[]
        self.buffers={k:empty() for k in ('chamber','upper','resonance')}
        self.bank={}
        for e in json.loads((LIB/'takes.json').read_text()):
            path=LIB/e['local']
            assert sha(path.read_bytes())==e['hash'],path.name
            event=dict(e)
            event['root']=pitch(e['pitch'])+12 if e['pitch'] else 0
            self.bank.setdefault(e['family'],[]).append(event)
        self.selected=set()
    def play(self,voice,time,tone=0,length=2.2,loud=-34.,pan=None,layer=1,opening=.12,tail=.31,rate=1.,tune=.0,breath=.06):
        p=pitch(tone)
        options=self.bank[voice]
        t=min(options,key=lambda e:abs(e['root']-p)+abs(e['layer']-layer)*1.497)
        raw,level,sr=raw_sample(t['local'])
        self.selected.add(t['local'])
        if voice=='harp' and t['pitch']=='G1':tune+=.198
        frequency=rate*2**((p-t['root']+tune+rng.normal(.0,.031))/12)
        # Use the recorded attacks, let the strings crossfade and retain the natural decay of harp and percussion.
        plucked=voice in ('glock','short','harp','chime','bronze','roll','timp1','timp3','timp5')
        if plucked:opening=.004 if voice not in ('bronze','roll') else opening
        duration=length+tail*.51
        x=resample(raw[:int((duration+.137)*sr*frequency)],frequency*sr/SR)[:int(SR*duration)]
        if len(x)<21:return
        release=tail if plucked else min(.49*len(x)/SR,tail)
        shape(x,opening,release)
        if not plucked:
            # Bow pressure and air alter the middle of the note.
            u=np.arange(len(x),dtype=np.float32)/len(x)
            phase=rng.uniform(-.52,.36)
            x*=((1.-breath)+breath*np.sin(u*np.pi+phase))[:,None]
        if voice in ('glock','flute','oboe','strings','harp','viola'):bus='upper'
        elif plucked:bus='resonance'
        else:bus='chamber'
        if pan is None:pan={'strings':-.313,'viola':.081,'bass':.237,'cello':.274,'flute':-.106,'oboe':.087,'harp':-.317,'horn':-.147,'glock':.33,'short':.241}.get(voice,.0)
        pan+=rng.uniform(-.043,.043)
        gain=amp(loud+float(rng.uniform(-.514,.514)))/level
        mix(self.buffers[bus],x,time+rng.uniform(-.017,.017),gain,pan,.73)
        self.events.append([round(time,4),voice,tone,round(length,4),round(loud,2),t['local']])
    def finish(self):
        theme=empty()
        for bus,x in self.buffers.items():
            if bus=='upper':x=filter_sound(x,87,'highpass')
            else:x=filter_sound(x,32,'highpass')
            x+=room(x,3.416 if bus!='resonance' else 4.716,-9.94 if bus!='resonance' else -12.42,417+len(bus))
            theme+=x
        release=envelope([(0.,.0),(.426,1.),(6.83,1.),(7.24,.16),(7.41,.041),(7.61,.681),(8.,1.),
                          (19.,1.),(22.53,.71),(28.51,.91),(32.,.93),(36.,.98),(41.47,.89),(44.,.77),
                          (51.,.93),(54.7,.86),(60.,1.),(67.,1.),(69.,1.),(74.,1.),(84.,1.),(86.71,.927),(88.11,.747),(89.56,.146),(89.992,.0)])
        theme*=release[:,None]
        wave(STUDIO/'music.wav',theme)
        (STUDIO/'score.json').write_text(json.dumps({'sample_rate':SR,'events':sorted(self.events),'samples_used':sorted(self.selected)},indent=1))
        print('Score',len(self.events),'cues',len(self.selected),'verified recordings',flush=True)

def score():
    stage=Stage();note=stage.play
    for voice,tone,t,d,db in [('bass','E1',.04,6.9,-41.),('viola','B3',.63,5.8,-47.),('tremolo','E4',2.48,4.4,-45.),
                               ('cello','A2',3.77,3.36,-39.),('strings','B4',5.256,1.86,-41.),('viola','F#4',6.051,1.1,-41.)]:
        note(voice,t,tone,d,db,opening=min(d*.5,1.51),tail=.41,breath=.23)
    note('glock',1.64,'E6',3.11,-44.5,pan=-.163)
    note('harp',3.374,'B4',3.11,-42.5,pan=.243)
    # Each cue begins at a camera cut or a physical turn in the move. The lowest note
    # remains legato through the roofline and drops away at blade height.
    bars=[
     (7.5,'D2 A2 F#3 E4 A4',-34.),(10.5,'G1 D3 G3 B3 D4',-34.7),(13.5,'B1 F#2 D3 A3 F#4',-33.2),
     (16.5,'A1 E2 C#3 B3 E4',-32.3),(19.5,'B1 F#2 D3 A3 D4',-32.8),
     (22.5,'G1 D3 B3 D4 A4',-38.6),(25.5,'F#1 A2 D3 A3 E4',-38.4),
     (28.5,'E1 B2 E3 G3 D4',-35.8),(31.5,'A1 E2 D3 B3 E4',-34.6),
     (35.,'G1 D2 B2 G3 D4',-32.2),(38.25,'D2 A2 D3 A3 F#4',-31.6),
     (41.5,'G1 D3 G3 A3 B4',-39.1),(44.75,'F#1 A2 D3 A3 E4',-36.1),
     (48.,'E1 B2 G3 D4 G4',-34.7),(51.5,'B1 F#2 A3 D4 F#4',-34.28),
     (55.,'G1 D2 A3 B3 F#4',-35.18),(58.25,'F#1 D3 A3 D4 A4',-33.71),
     (61.5,'E1 B2 E3 G3 B4',-31.85),(64.5,'A1 E2 A3 D4 E4',-31.26),
     (67.5,'B1 F#2 D3 A3 F#4',-30.91),(70.5,'G1 D2 G3 D4 A4',-30.34),
     (73.5,'D2 A2 F#3 E4 A4',-28.11),(76.5,'C#2 E2 A3 C#4 A4',-29.11),
     (79.5,'B1 F#2 D3 A3 F#4',-29.55),(82.,'G1 D2 B3 D4 B4',-31.26),
     (84.5,'A1 E2 G3 D4 E4',-31.92),(86.622,'D2 A2 D3 F#4 A4',-33.73),(90.,'',-90.)]
    for j,(t,chord,volume) in enumerate(bars[:-1]):
        tones=chord.split()
        length=bars[j+1][0]-t
        for k,voice in enumerate(('bass','cello','viola','strings','strings')):
            if k==0 and j in (5,6,11):continue
            if k==3 and j in (1,4,5,6,11,13,15):continue
            if k==4 and j in (5,6,7,10,12,14):continue
            attack=.213 if j in (0,3,9,17,21) else .44
            if k==4:attack+=.23
            delay=rng.uniform(-.08,.081)+k*.017
            if j==0:delay+=.187
            note(voice,t+delay,tones[k],length+.147,volume+(-2.31,.13,-2.863,-4.73,-6.19)[k],pan=[.14,.267,-.044,-.346,-.171][k],
                layer=2 if k>=2 and 19<=j<=24 else 1,opening=attack,tail=.47 if j!=26 else 1.62,breath=.219)
        if j in (7,8,13,14,17,18,19,20,21,22,23,24):
            for pulse in range(4):
                ll=t+length*pulse/4
                note('short',ll,tones[1 if pulse%2==0 else 2],.78,volume-4.13-(pulse%2)*3.28,tail=.36)
        if j in (0,1,2,5,6,9,10,11,12,15,16,18,20,21,23,24,25,26):
            sequence=([1,2,3,4,3] if j%3 else [1,3,2,4,3])
            for side,idx in enumerate(sequence):
                spacing=.104 if j in (0,9,21,26) else length*.123
                tick=t+.03+spacing*side
                voicing=pitch(tones[idx])+(12 if j in (5,6,11,15) and idx<4 else 0)
                note('harp',tick,voicing,2.07,volume+1.163-1.187*side,pan=-.34+.107*side,tail=.69)
    # A recurring five-note cell, introduced by the harp, later passed to the horn in a lower register.
    def melody(voice,db,events,pan,layer=1):
        for t,p,d,expression in events:
            note(voice,t,p,d,db+expression,pan=pan,layer=layer,opening=min(.146,d*.26),tail=min(.317,d*.41),breath=.116)
    melody('harp',-29.,[(8.337,'A4',2.,-1.),(9.151,'D5',2.8,.0),(10.21,'F#5',1.86,-1.),(11.33,'E5',2.63,-1.91),(12.19,'B4',1.86,-3.33)],-.247)
    melody('flute',-33.,[(10.67,'B4',1.34,-3.),(12.411,'A4',.67,-1.),(13.225,'D5',1.47,.4),(14.66,'F#5',.64,-1.6),(15.303,'E5',.91,-2.51)],-.169)
    melody('horn',-33.3,[(16.69,'D3',1.4,-1.),(18.137,'E3',1.12,-1.57),(19.39,'F#3',2.17,.0)],.069,2)
    melody('oboe',-34.73,[(22.751,'B3',.93,-.1),(23.948,'D4',.46,1.),(24.57,'A4',.77,-.4),(25.413,'F#4',1.27,-.59),(27.,'E4',1.016,-2.4)],.151)
    melody('flute',-32.63,[(29.31,'G4',1.07,-1.3),(30.41,'B4',.84,.0),(31.28,'A4',1.07,.1),(32.63,'E5',.93,-1.1),(33.561,'D5',.827,-1.6)],-.182)
    melody('strings',-31.4,[(35.134,'A4',.728,-1.),(35.912,'D5',1.309,.0),(37.326,'F#5',1.074,.0),(38.41,'E5',1.466,-1.),(40.07,'B4',1.031,-2.6)],-.348)
    melody('flute',-33.18,[(42.82,'D5',1.211,-1.),(44.272,'B4',.88,-1.),(45.283,'F#4',1.139,-2.63),(46.506,'A4',.94,-2.91)],.138)
    melody('cello',-31.39,[(48.21,'G3',1.38,-.3),(49.793,'B3',.761,-.91),(50.627,'A3',.76,-1.1),(51.535,'F#3',1.511,.9),(53.219,'D3',1.456,-1.23)],.318)
    melody('oboe',-33.67,[(55.583,'B4',1.319,-1.81),(57.052,'G4',.557,-.93),(57.73,'A4',1.49,.0),(59.325,'F#4',1.58,-1.37)],.123)
    melody('strings',-30.16,[(61.673,'G4',1.348,-.6),(63.134,'B4',1.34,.91),(64.538,'D5',1.168,.87),(65.761,'E5',1.41,.91),(67.587,'F#5',2.04,.5),(69.738,'E5',.76,-1.),(70.56,'D5',1.21,-1.),(71.934,'A4',1.354,-2.)],-.306,2)
    melody('horn',-30.67,[(61.7,'B2',1.941,-2.),(64.745,'A2',1.914,-1.),(67.603,'B2',2.11,.0),(70.69,'G2',2.313,-1.06)],.016,2)
    melody('horn',-26.3,[(73.49,'A3',.75,-.9),(74.272,'D4',1.284,-.43),(75.63,'F#4',1.066,-1.1),(76.767,'E4',1.373,-.9),(78.24,'B3',1.079,-1.6),(79.514,'D4',1.763,-.72),(81.544,'A3',1.214,-2.173),(82.887,'G3',1.183,-1.9),(84.57,'E3',1.621,-2.2),(86.603,'D3',2.36,-2.73)],.057,3)
    melody('strings',-28.33,[(73.532,'F#5',2.307,.0),(76.427,'E5',2.002,-.516),(78.437,'C#5',1.081,-1.),(79.611,'D5',2.051,.0),(82.072,'B4',2.13,-1.7),(84.507,'A4',1.884,-1.81),(86.704,'D5',2.381,-2.979)],-.412,2)
    for t,p,d in [(5.1,'A4',1.92),(33.3,'E4',1.741),(51.52,'F#4',2.72),(63.16,'A4',3.4),(69.197,'B4',3.83),(77.46,'A4',3.048)]:
        note('tremolo',t,p,d,-38.7 if t<60 else -34.01,pan=.264,opening=d*.57,tail=.436,breath=.33)
    for t,p,db in [(7.67,'A5',-35.),(10.2,'F#6',-44.),(16.61,'B5',-38.),(23.66,'B5',-42.),(35.18,'D6',-38.),(42.67,'B5',-43.),(55.4,'A5',-37.6),(73.63,'D6',-35.54),(86.78,'A5',-36.93)]:
        note('glock',t,p,3.74,db,tail=1.46)
    for t,k,db,r in [(7.632,1,-32.,.82),(16.563,1,-34.,1.03),(35.11,3,-35.,.882),(48.07,1,-35.,.96),
                     (61.58,1,-33.,.91),(64.57,3,-34.,1.),(66.83,3,-33.,1.),(67.564,1,-30.,.82),(70.57,1,-31.,.971),
                     (72.05,3,-31.17,.946),(72.807,5,-32.,.84),(73.52,1,-26.,.82),(73.591,3,-30.,1.023),
                     (76.47,1,-31.,.971),(79.53,1,-30.,.92),(82.16,3,-34.,.981),(86.65,1,-35.,.81)]:
        note('timp'+str(k),t,0,2.57,db,pan=.1,rate=r,tail=.77)
    note('roll',70.063,0,3.36,-34.,opening=2.83,tail=.23,rate=.876)
    for t in (35.147,67.538,73.543):note('bronze',t,0,5.63,-38. if t<71 else -32.8,opening=.024,tail=1.97,rate=.818)
    stage.finish()
if __name__=='__main__':score()
