#!/usr/bin/env python3
"""Original procedural stereo soundtrack. All sample times originate in tour frames."""
import argparse
import csv
import subprocess
from functools import lru_cache
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

RATE = 48000
TAU = np.pi * 2
def seconds(span):
    return np.arange(round(span*RATE), dtype=np.float64)/RATE

def hz(midi):
    return 440*2**((midi-69)/12)

def smooth(x):
    x = np.clip(x,0.,1.)
    return x*x*(3.-2.*x)

@lru_cache(maxsize=16)
def field(name,channels=1):
    folder=Path(__file__).resolve().parents[1]/'Art'/'Field'
    raw=subprocess.check_output(['ffmpeg','-nostdin','-v','error','-i',str(folder/name),
                '-ar',str(RATE),'-ac',str(channels),'-f','f32le','-'])
    return np.frombuffer(raw,dtype='<f4').reshape(-1,channels)

def film(out, cue, trace, duration, stems):
    rng = np.random.default_rng(381575)
    if trace:
        data = np.genfromtxt(trace, delimiter=',', names=True)
        dt = data['time'][1]
        duration = len(data)*dt
        if duration > 320:
            raise ValueError("Use a real-time trace rather than a survey time-lapse")
    samples = round(RATE*duration)
    marks = []
    bus = {k:np.zeros((samples,2), dtype=np.float32) for k in ('air','foley','motion','music')}
    def noise(n,lo,hi):
        s = butter(2, [lo,hi], btype='bandpass', fs=RATE,output='sos')
        values = sosfilt(s,rng.standard_normal(n))
        return values/(1e-6+np.std(values))
    def emit(layer,key,t,mono,pan=0,verb=0):
        if t>=duration or t<0:return
        marks.append([round(t,5),layer,key,round(pan,4)])
        track = bus[layer]
        gain = np.array([np.sqrt(.5*(1.-pan)),np.sqrt(.5*(1.+pan))])
        taps = [(0.,1.)]
        if verb>0:
            taps += [(.036,.263*verb),(.073,.186*verb),(.134,.13*verb),(.213,.083*verb),(.330,.04*verb)]
        for j,(delay,weight) in enumerate(taps):
            first=round((t+delay)*RATE)
            n=min(len(mono),len(track)-first)
            if n<=0:continue
            stereo=gain if j%2==0 else gain[::-1]
            for channel in (0,1):
                track[first:first+n,channel]+=weight*stereo[channel]*mono[:n]
    def note(t,midi,amp,decay,spread,voice='harp'):
        bell = voice=='bell'
        u=seconds(min(duration-t,max(.16,decay*5.45)))
        if not len(u):return
        modes = [(1.,1.),(2.003,.37),(3.009,.20),(4.031,.081),(6.007,.04)]
        if bell:modes=[(.499,.41),(1,.78),(1.188,.17),(1.492,.33),(2.005,.47),(2.65,.234),(3.024,.14),(4.173,.09)]
        wave=np.zeros_like(u)
        f0=hz(midi)
        for multiple, level in modes:
            f=f0*multiple
            d=decay/(.64+.44*multiple)
            wave+=level*np.exp(-u/d)*np.sin(TAU*(f*u+.0041*np.sin(8*u)))
            wave+=.17*level*np.exp(-u/(d*1.47))*np.sin(TAU*f*1.00168*u)
        wave*=amp*(1.-np.exp(-u*(470 if bell else 183)))
        emit('motion' if bell else 'music',voice,t,wave,spread,.99)
    def breath(t,span,low,high,start,end,gain,pan,key='wind'):
        u=seconds(span); r=u/span
        amp=np.maximum(0.,np.sin(np.pi*r))**1.28
        a=noise(len(u),low,high)
        b=noise(len(u),start,end)
        emit('motion',key,t,amp*(a*(1.-r)+b*r)*gain,pan,.51)
    def garden(time,start,span,amplitude=1.0):
        # Exclude the voices and microphone movements at the tail of the field recording.
        recording = field('798842_17200815-hq.mp3',2)
        n=min(round(RATE*span),samples-round(time*RATE))
        if n<1:return
        at=round(start*RATE)
        n=min(n,len(recording)-at)
        cue=recording[at:at+n]
        filt=butter(2,478,btype='highpass',fs=RATE,output='sos')
        signal=sosfilt(filt,cue,axis=0)
        shape=smooth(np.minimum(np.arange(n),np.arange(n)[::-1])/(RATE*.67))
        offset=round(time*RATE)
        bus['air'][offset:offset+n]+=signal*shape[:,None]*amplitude
        marks.append([round(time,4),'air','garden',0])
    def step(t,side,weight,stairs,wet,hall,wood):
        u=seconds(.393)
        impact=weight*rng.uniform(.89,1.12)
        base=rng.uniform(76,98)+(22 if stairs else 0)
        heel=np.sin(TAU*(base*u+.99*(1-np.exp(-u*61))))*np.exp(-u*29.6)
        leather=noise(len(u),132,498)*np.exp(-u*30.5)
        grit=noise(len(u),791,3200)*np.exp(-abs(u-.016)*73)
        toe=noise(len(u),264,1245)*np.exp(-abs(u-.077)*45)
        lift=noise(len(u),1079,5900)*np.exp(-abs(u-.132)*37)
        strike=(heel*.129+leather*.16+.102*grit+.125*toe+(.019+.038*wet)*lift)*(1-np.exp(-u*817))
        foot='wood' if wood else 'concrete'
        sample=field(f"footstep_{foot}_{rng.integers(0,5):03d}.ogg")[:,0]
        speed=rng.uniform(.85,1.08)
        pulse=np.interp(np.arange(len(strike))*speed,np.arange(len(sample)),sample,right=0.)
        strike+=pulse*.249
        if wood:
            strike+=.081*np.sin(TAU*154*u)*np.exp(-u*26)
        emit('foley','wood-step' if wood else ('stone-step' if stairs else 'footstep'),t,strike*impact,side*.154,.33+hall*.58)
        if wet>.46:
            drop=noise(len(u),735,3820)*np.exp(-u*48)*np.sin(u*371)
            emit('foley','wet-edge',t+.04,.053*impact*drop,-side*.21,.16)
    def pad(t,span,notes,amp,pan):
        u=seconds(min(span,duration-t))
        if not len(u):return
        r=u/span
        envelope=smooth(r*3.8)*smooth((1.-r)*2.52)
        for i,midi in enumerate(notes):
            f=hz(midi)
            phase=TAU*(f*u+.012*np.sin(TAU*4.1*u+.913*i))
            wav=(np.sin(phase)+.16*np.sin(phase*2.006)+.083*np.sin(phase*3.001))
            wav+=.54*np.sin(phase*.9981+rng.uniform(0,TAU))
            emit('music','bow-'+str(midi),t,wav*amp*envelope/(1+i*.19),pan*(-1)**i,.22)
    opening=cue=='welcome'
    # Independent, overlapping bands keep the air uncorrelated across ears.
    # Block processing avoids three minutes of double-precision noise at once.
    for i in range(int(duration/3.)+1):
        t=i*3.
        u=seconds(6.); time=t+u
        env=np.sin(np.pi*u/6.)**2
        motion=.75+.14*np.cos(time*1.243)+.16*np.sin(time*.733)
        gain=(.0039 if cue=='flight' else .00245)*env*motion
        if opening:gain*=.14+.86*smooth((time-4.85)*.84)
        if trace:
            y=np.interp(time,data['time'],data['y'])
            z=np.interp(time,data['time'],data['z'])
            gain*=1.-.71*smooth((y-4683)/19.)*(1.-smooth((z-93)/15.))
            gain*=1.-.61*smooth((34-np.abs(y+4667))/9.)
        for side in (-1,1):
            air=.58*noise(len(u),83,396)+.26*noise(len(u),271,1477)+.14*noise(len(u),1860,4730)
            emit('air','breeze',t,gain*air,side*.71)
    if opening:
        breath(.05,1.68,3140,8730,390,2750,.014,-.19,'unfold')
        breath(.12,2.77,100,431,951,4610,.015,.32,'unfold')
        t=seconds(2.51)
        emit('motion','wire',.31,.037*np.sin(TAU*(307*t-34*t*t))*np.exp(-t*1.58)*smooth(t*81),-.03,.76)
        for start in [.7,1.71,2.56,4.28,4.8]:
            breath(start,.211,857,1999,3157,7841,.0018,-.36,'trace')
        breath(4.51,1.58,280,917,1725,4321,.013,-.34,'stone')
        breath(4.83,1.95,114,398,911,3358,.015,.54,'stone')
        for j in range(19):
            start=5.16+.132*j+rng.uniform(-.07,.07)
            note(start,[76,81,88,92,95,100][j%6],rng.uniform(.0028,.008),.389,rng.uniform(-.84,.84),'bell')
        garden(5.28,.1,10.72,1.23)
        garden(15.51,12.4,10.54,.73)
        garden(25.61,25.12,8.78,.84)
        garden(44.56,3.27,6.39,.86)
        garden(49.6,22.,7.1,.97)
        # A gentle halo close to the crystal, driven by the actual walk.
        if trace:
            radius=np.hypot(data['x'],data['y']+4800)
            tau=seconds(duration)
            height=np.interp(tau,data['time'],np.clip(1.-(radius-3.)/5.,0,1))
            lift=.5+.5*np.cos(tau*1.63)
            ring=np.sin(TAU*hz(81)*tau)+.32*np.sin(TAU*hz(88)*tau)
            emit('motion','crystal',0,ring*height*(.0017+.0023*lift),-.14,.614)
        for i in range(15):
            t=rng.uniform(6.9,23.)
            u=seconds(.16)
            drip=np.sin(TAU*(u*rng.uniform(656,1176)+1822*u*u))*np.exp(-u*55)*smooth(u*1350)
            emit('air','eaves-drop',t,drip*rng.uniform(.001,.003),rng.uniform(-.84,.84),.62)
        note(12.36,62,.020,2.15,.25,'bell')
        note(43.59,62,.042,2.31,.31,'bell')
        note(45.32,69,.014,1.67,.24,'bell')
    if cue=='flight':
        breath(2.9,15.42,84,383,175,1300,.018,-.22)
        breath(14.92,5.71,211,824,126,366,.014,.52,'edge')
        note(17.84,50,.046,2.8,.21,'bell')
        garden(20.5,2.,7.31,1.34)
    if trace:
        x,y,z,stamp=(data[key] for key in ('x','y','z','time'))
        travel=np.hypot(np.diff(x),np.diff(y))
        phase=0.;side=1
        for i,distance in enumerate(travel,1):
            stairs=4705<y[i]<4931 and abs(x[i])<3.5
            speed=distance/dt
            stride=np.clip(.393+.226*speed,.520,1.17)*(1+.024*np.sin(stamp[i]*2.11))
            if stairs:stride=max(.65,stride*.895)
            prev=phase
            phase+=distance/stride
            if phase<1 or speed<.012:continue
            when=stamp[i-1]+(1-prev)*dt/max(phase-prev,.00001)
            wet=float(np.clip((43-np.hypot(x[i],y[i]+4800))/8,0,1))
            hall=float(stairs or np.hypot(x[i],y[i]+4667)<29)
            wood=242<x[i]<367 and abs(y[i]+2510)<2.3
            step(when,side,.070*(.42+.58*min(1.,speed/2.4)),stairs,wet,hall,wood)
            phase-=1.
            side=-side
        if not opening:
            for i in np.flatnonzero(np.diff(np.signbit(y-4948.))):
                if z[i]>100:note(stamp[i],74,.026,1.44,.13,'bell')
            for i in np.flatnonzero(np.diff(np.signbit(y+4803.))):
                if abs(x[i])<8:note(stamp[i],62,.023,1.35,.26,'bell')
            for start in np.arange(3.71,duration-1,11.99):
                idx=int(start/dt)
                if (y[idx]<4682 and abs(y[idx]+4667)>42) or z[idx]>107.2:
                    garden(start,rng.uniform(0.,24.8),rng.uniform(5.2,9.1),rng.uniform(.61,.92))
    # An original, sparse lyre phrase. The four bars leave the bell space to ring.
    if trace and not opening and np.min(data['y'])>-2700 and np.max(data['y'])<-2310:
        for start in np.arange(.25,duration,.85):
            k=int(start/dt)
            proximity=smooth((data['x'][k]-247)/58)
            pan=rng.uniform(-.81,.81)
            if proximity>.02:
                breath(start,rng.uniform(.73,3.64),84,424,945,3900,
                       proximity*rng.uniform(.0007,.0044),pan,'lapping')
    if cue in ('welcome','flight'):
        offset=10.82 if opening else .28
        for i,notes in enumerate([[38,57,64],[35,54,62],[31,55,62],[33,52,59],[38,57,64],[35,54,62],[31,50,59],[33,52,62],[38,57,64]]):
            start=offset+i*4.92
            if start>=duration:break
            pad(start,6.87,notes,.00475,.32)
            if i in (0,3,6,8):continue
            phrase={1:[69,73,76,78],2:[74,69,66,64],4:[69,76,81,78],5:[76,73,69,66],7:[64,69,71,73]}[i]
            for j,m in enumerate(phrase):
                note(start+[.04,.86,2.241,3.69][j],m,.0164-j*.00115,1.08-.04*j,[-.31,.16,.39,-.21][j])
        if opening:note(50.32,74,.0205,2.13,-.02)
    total=sum(bus.values())
    peak=np.max(np.abs(total));scale=min(8.0,.764/max(.001,peak))
    fade=smooth(np.minimum(np.arange(samples),np.arange(samples-1,-1,-1))/(RATE*.78)).astype('f')
    fade[:round(.78*RATE)]=smooth(np.arange(round(.78*RATE))/(RATE*.06))
    def write(file,signal):
        pcm=np.rint(np.clip(signal*fade[:,None]*scale,-1.,1.)*32767.).astype('<i2')
        wavfile.write(str(file),RATE,pcm)
    out.parent.mkdir(parents=True,exist_ok=True)
    write(out,total)
    if stems:
        for key,pcm in bus.items():write(out.with_name(out.stem+'-'+key+'.wav'),pcm)
    with out.with_suffix('.events.csv').open('w',encoding='utf8',newline='') as dest:
        writer=csv.writer(dest);writer.writerow(['time_s','stem','cue','pan']);writer.writerows(sorted(marks))
    print(out,len(marks),'events',samples,'samples',round(scale,3),'gain')

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('out',type=Path)
    ap.add_argument('--cue',choices=['welcome','flight','walk'],default='walk')
    ap.add_argument('--trace',type=Path)
    ap.add_argument('--duration',type=float,default=28.)
    ap.add_argument('--stems',action='store_true')
    args=ap.parse_args()
    if args.cue!='flight' and not args.trace:ap.error('supply a 30 Hz trace for this cue')
    film(args.out,args.cue,args.trace,args.duration,args.stems)
