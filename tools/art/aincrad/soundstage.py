"""Location stems and designed effects. All seconds are absolute, 48 kHz stereo for the 24 fps edit."""
from pathlib import Path
from functools import lru_cache
import subprocess as sp,zipfile,json,math,os
import numpy as np
import scipy.signal as sig
import scipy.io.wavfile as wav
from music import amp,shape,empty,resample,filter_sound,reference,mix,room,envelope,wave,SR,FRAMES,STUDIO,ROOT
files=ROOT/'sources/location'
rng=np.random.default_rng(553174)
def interpolate(t,keys):return np.interp(t,[k for k,v in keys],[v for k,v in keys]).astype('f')
def curve(t,p):
    a,b,c,d=p
    return interpolate(t,[(a,0.),(b,1.),(c,1.),(d,.0)])
def seconds(d):return np.arange(int(round(d*SR)),dtype='f')/SR
@lru_cache(None)
def read(file,cut=0.,length=0.):
    if file.startswith('steps/'):
        archive=zipfile.ZipFile(files/'DifferentSteps.zip')
        data=archive.read(file[6:])
        cmd=['ffmpeg','-v','error','-threads','1','-i','pipe:0']
    else:
        cmd=['ffmpeg','-v','error','-threads','1','-ss',str(cut),'-i',str(files/file)]
        if length>0:cmd+=['-t',str(length)]
        data=None
    result=sp.run(cmd+['-f','f32le','-ac','2','-ar',str(SR),'-'],input=data,stdout=sp.PIPE,check=True)
    return np.frombuffer(result.stdout,dtype='<f4').reshape(-1,2)
def recorded(track,key,t,level,speed=1.,pan=0.,offset=0.,dur=0.,attack=.004,release=.052,lp=16000.,hp=65.,width=.81):
    x=read(key,offset,dur) if not key.startswith('steps/') else read(key)
    x=resample(x,speed) if abs(1.-speed)>.0001 else x.copy()
    if lp<15000:x=filter_sound(x,lp)
    if hp>0:x=filter_sound(x,hp,'highpass')
    ref=reference(x,.09)
    shape(x,attack,release)
    mix(track,x,t,amp(level)/ref,pan,width)
def wavelet(t,freq,ratio=1.):
    hz=interpolate(t,freq) if isinstance(freq,list) else freq
    return np.sin(np.cumsum(np.ones(len(t),dtype=np.float64)*(hz*ratio))*math.tau/SR).astype('f')
def tone(track,t0,d,frequency,level,pan=.0,attack=.017,released=.31,overtones=(1.,.16,.03),decay=0.):
    t=seconds(d)
    v=np.zeros(len(t),np.float32)
    for j,a in enumerate(overtones):
        v+=a*wavelet(t,frequency,(j+1)*(1.+.000126*j**2))*np.exp(-t*decay*(1.+.54*j))
    v*=curve(t,(.0,attack,max(attack,d-released),d))
    mix(track,v,t0,amp(level),pan)
def filtered_noise(t,bands):
    white=rng.standard_normal(len(t),dtype='f')
    x=np.zeros_like(white)
    for a,b,g in bands:
        y=filter_sound(white,[a,b],'bandpass')
        x+=y*(g/max(float(np.std(y)),1.e-5))
    return x/max(float(np.std(x)),1e-6)
def air(track,t0,d,level,bands,attack,release,shape_in=None,pan=.0):
    t=seconds(d)
    weight=interpolate(t,shape_in) if shape_in else np.sin(np.pi*np.clip(t/d,.0,1.))**.73
    x=filtered_noise(t,bands);y=filtered_noise(t,bands)
    signal=np.column_stack((x*.84+y*.34,y*.84+x*.34))
    signal*=weight[:,None]
    shape(signal,attack,release)
    mix(track,signal,t0,amp(level),pan=pan)
def glass(track,t0,f,level,pan,seconds_ring=2.1):
    for ratio,weight,speed in [(1.,1.,1.39),(1.00079,.62,1.239),(2.019,.29,2.23),(2.767,.147,2.61),(4.227,.091,3.41),(5.81,.064,3.927)]:
        tone(track,t0,seconds_ring,f*ratio,level+20*math.log10(weight),pan if ratio>1.003 else -pan,.003,.471,(1.,),speed)
def machine():
    set_=empty()
    air(set_,.0,7.274,-44,[(36.,141.,.317),(172.,541.,.56),(4200.,10400.,.16)],.426,.374,[(0,.23),(2.,.58),(4.45,1.),(6.91,.62),(7.21,.0)])
    for freq,db,pan in [(49.89,-46.,-.14),(100.04,-51.,.181),(180.3,-54.,-.55)]:
        tone(set_,.0,6.63,freq,db,pan,.516,1.83)
    for k,(t,v) in enumerate([(.673,.71),(1.284,1.02),(1.973,1.18),(2.116,.66),(3.079,1.29),(3.634,.95),(4.17,.77),(4.61,1.44),(5.472,.93),(6.433,.78),(6.726,1.11)]):
        recorded(set_,'singlewind1.wav' if k%3 else 'singlewind3.wav',t,-33.71 if k in (0,2,3,6) else -40.16,v,rng.uniform(-.327,.35),lp=5844.)
    recorded(set_,'multiwind1.wav',1.948,-44.,.71,-.14,lp=2380.,release=.233)
    # Relay, energisation and transmission. The final stop leaves room for the square to open.
    tone(set_,1.642,4.36,[(.0,129.3),(.7,196.),(2.19,220.),(4.36,462.)],-41.5,.12,.21,.73,(1.,.176,.087))
    glass(set_,1.59,1397.,-48.3,.316)
    glass(set_,3.317,931.,-47.4,-.617)
    for k in range(42):
        t0=3.146+(k/42.)**.715*3.714
        p=rng.uniform(-.97,.969)
        f=rng.choice([293.,438.,586.,657.,882.,1171.,1321.,1753.,2346.])
        length=rng.uniform(.054,.314)*(1.17-.36*k/41)
        tone(set_,t0,length,[(0.,f),(length,f*(.67 if k%3 else 1.35))],rng.uniform(-57,-49),p,.009,length*.73,(1.,.133,.043))
    tone(set_,2.741,4.511,[(.0,46.),(1.239,50.),(3.59,89.),(4.43,128.)],-30.71,-.04,2.731,.131,(1.,.17,.078))
    air(set_,3.041,4.196,-26.,[(88,219,.63),(319,1517,.673),(2412,7263,.276)],.715,.131,
                 [(0,.0),(1.42,.19),(2.16,.559),(2.46,.37),(3.57,.61),(4.01,1.),(4.196,.0)])
    for j,(t0,p) in enumerate([(4.84,-.81),(5.348,.76),(5.773,-.53),(6.063,.69),(6.271,-.71),(6.67,.41)]):
        air(set_,t0-.197,.433,-37.7+j*.68,[(71.,364.,.97),(560.,3371.,.59)],.169,.29,pan=p)
    set_+=room(set_,.661,-16.,193)
    set_*=envelope([(0,.0),(.49,1.),(7.14,1.),(7.271,.0),(90.,.0)])[:,None]
    # Air pressure change at the cut. A small click precedes the resonance.
    tone(set_,7.427,2.267,[(.0,102.),(.111,56.4),(.51,37.1),(2.26,31.)],-22.4,.0,.014,1.43,(1.,.39,.167),1.31)
    air(set_,7.451,2.117,-28.71,[(117,407,.829),(683,2917,.537),(3123,9581,.314)],.034,1.891,
       [(0.,.61),(.119,1.),(.451,.79),(.91,.34),(2.1,.0)])
    air(set_,7.49,1.68,-39.4,[(1320,2334,.831),(3600,7200,.27)],.013,1.56,pan=.39)
    glass(set_,7.563,587.4,-36.28,-.236,3.71)
    for i in range(14):
        t=rng.uniform(7.59,14.023)
        glass(set_,t,rng.choice([1318.,1759.,1993.,2343.]),rng.uniform(-61.,-54.8),rng.uniform(-.91,.91),rng.uniform(.49,1.39))
    return set_
def town():
    street=empty()
    # Multiple distant groups with independent offsets, filtered to remove identifiable dialogue.
    # Two perspectives change as the lens leaves the open square and reaches the awnings.
    for section,(start,end,db) in enumerate([(7.83,23.3,-40.26),(21.74,36.79,-37.84),(34.73,42.7,-45.18)]):
        for j in range(6):
            pan=rng.uniform(-.851,.852)
            speed=rng.uniform(.861,1.091)
            length=end-start
            x=read('murmur.mp3')
            p=int(rng.uniform(0.,len(x)))
            v=np.vstack((x[p:],x,x[:p]))[:int(length*speed*SR)]
            v=filter_sound(resample(v,speed),freq=rng.uniform(1117,2417))
            v=filter_sound(v,142,'highpass')
            t=seconds(len(v)/SR)
            v*=((.663+.29*np.sin(t*rng.uniform(.391,.871)+j*.87))[:,None])
            level=amp(db+rng.uniform(-.683,.68))/reference(v,.144)
            shape(v,rng.uniform(.71,1.317),rng.uniform(1.58,2.81))
            mix(street,v,start,level,pan,width=.439)
    for j,(time,speed,n,p0,p1,power) in enumerate([(8.09,1.04,9,-.717,.293,-38.5),(9.44,.89,8,.74,-.137,-40.14),
         (11.7,1.11,12,-.21,.814,-42.31),(15.06,1.201,10,.75,-.51,-39.9),(17.41,.963,8,-.91,.341,-39.12),
         (18.76,1.028,8,.194,.496,-43.79),(28.86,1.106,13,.723,-.23,-37.91),(29.73,.938,9,-.76,.45,-40.37),(32.4,1.009,8,.831,-.038,-40.09)]):
        for i in range(n):
            off=i/(n-1)
            step_time=time+i*.478/speed+.035*math.sin(1.76*i+.34*j)
            volume=power-2.86-7.3*abs(off-.54)+rng.uniform(-2.73,1.71)
            recorded(street,'steps/stone01.ogg',step_time,volume,speed*rng.uniform(.87,1.16),p0+(p1-p0)*off,lp=rng.uniform(2470,5900),hp=91.)
            if i%2:recorded(street,'steps/gravel.ogg',step_time+.023,volume-8.7,rng.uniform(.927,1.427),p0+(p1-p0)*off,lp=4301)
    # Two bell towers answer one another. Pitch ratios include inharmonic partials.
    for t,p,f,db in [(11.32,-.57,220.,-41.),(14.283,.42,293.7,-41.5),(17.14,.126,146.83,-35.47),(20.47,-.43,220.,-39.54),(36.5,-.53,293.7,-44.)]:
        for ratio,g in [(.5,-4.),(1.,.0),(1.193,-6.23),(1.486,-8.7),(2.01,-5.61),(2.518,-12.),(3.44,-13.),(4.17,-16.)]:
            tone(street,t,4.21,ratio*f,db+g,p,.01,1.68,(1.,.051),.71+.49*ratio)
    for t0 in (22.96,25.73,27.386,31.63,34.183):
        recorded(street,'steps/wood0'+str(1+int(t0*3)%3)+'.ogg',t0,-40.2,rng.uniform(.637,1.038),rng.uniform(-.56,.51),lp=3681.)
    for k,t in enumerate([23.37,23.546,24.738,25.296,25.49,26.283,27.67]):
        glass(street,t,[1391.,1660.,1829.][k%3],-43.72-rng.random()*3.,-.264+k*.117,.721)
        recorded(street,'singlewind3.wav',t,-48.61,1.39,-.13)
    for i in range(4):
        recorded(street,'steps/wood02.ogg',30.27+i*.37,-43.1,rng.uniform(.76,.93),.53-i*.17,lp=1981.)
    street+=room(street,1.794,-13.88,52951)
    return street
def wilderness():
    valley=empty()
    for t,db,offset,speed,d,lp in [(7.84,-43.,4.,1.07,31.,9347),(34.38,-36.81,7.19,.87,27.,8511.),
                                  (53.17,-36.71,13.18,.79,21.,7826.),(62.91,-32.1,3.75,.737,21.23,5771.)]:
        recorded(valley,'wind_background_noise_2.wav',t,db,speed,-.167,offset,d,3.016,3.55,lp,49.)
    recorded(valley,'birds-isaiah658.ogg',9.11,-46.,.889,.47,4.4,6.17,.68,1.31,10136.,366.)
    recorded(valley,'birds-isaiah658.ogg',39.733,-40.13,.98,-.371,2.724,12.4,1.9,2.14,9351.,371.)
    recorded(valley,'birds-isaiah658.ogg',50.043,-44.32,.764,.378,16.,9.12,1.24,2.7,8223.,273.)
    air(valley,40.6,9.4,-39.18,[(318,1493,.37),(1873,4396,.75),(6291,12000,.386)],1.87,3.19,
                 [(0.,.0),(1.53,.67),(2.51,.94),(4.28,.52),(5.36,.99),(7.25,.31),(9.4,.0)])
    for j in range(11):
        t=rng.uniform(41.627,48.36)
        recorded(valley,'steps/leaves0%d.ogg'%(1+j%2),t,rng.uniform(-48.7,-43.11),rng.uniform(.71,1.51),rng.uniform(-.88,.83),lp=5176.,hp=531.)
    for j in range(10):
        recorded(valley,'steps/gravel.ogg',48.16+j*.587,-43.36+1.1*math.cos(j),rng.uniform(.728,.997),math.sin(j*1.17)*.36,lp=4218.)
    air(valley,50.2,2.23,-35.8,[(68.,203.,.32),(256.,614.,.79),(1691.,4702.,.26)],1.08,1.123)
    recorded(valley,'VistulaShort.mp3',54.21,-39.13,.89,.279,27.46,6.407,.967,2.693,6694.,103.)
    recorded(valley,'VistulaShort.mp3',55.59,-42.73,.758,-.62,55.544,4.184,1.438,2.39,3922.,133.)
    for k,t in enumerate((62.014,63.443,64.981,65.778)):
        air(valley,t-.34,.963,-35.8+(k%2)*1.23,[(58,163,.63),(184,416,.81),(561,2107,.238)],.39,.461,pan=-.61 if k%2 else .53)
        recorded(valley,'steps/wood0%d.ogg'%(k%3+1),t,-42.76,.478,.21,lp=3144.)
    for t0,dur,f0,power in [(65.813,3.98,58.27,-34.),(68.07,7.48,73.41,-32.),(73.05,11.83,36.71,-30.14),(81.01,8.12,49.01,-33.2)]:
        tone(valley,t0,dur,[(0,f0*.814),(dur*.267,f0),(dur,f0*.982)],power,.0,1.67,2.36,(1.,.33,.128,.077))
    air(valley,65.922,23.577,-30.79,[(44,129,.94),(133,407,.51),(1936,6391,.141)],1.98,2.13,
       [(0.,.0),(2.47,.848),(3.71,.56),(6.22,.798),(7.51,.211),(9.02,.66),(13.41,.78),(17.36,.58),(21.11,.33),(23.47,.0)])
    air(valley,72.92,4.143,-34.29,[(34.,84.,.73),(137.,621.,.841),(671.,1740.,.331)],.861,2.98)
    shape(valley,.211,2.217)
    return valley
def main():
    lens=machine();wave(STUDIO/'relay.wav',lens)
    city=town();wave(STUDIO/'town.wav',city)
    field=wilderness();wave(STUDIO/'wind.wav',field)
    fx=lens+city+field
    wave(STUDIO/'location.wav',fx)
    sr,music=wav.read(STUDIO/'music.wav')
    assert sr==SR
    final=fx+music
    final=filter_sound(final,27.,'highpass')
    peak=np.max(np.abs(final))
    if peak>.954:final*=.954/peak
    wave(STUDIO/'mix-lin.wav',final)
if __name__=='__main__':main()
