"""Generate spatial emitters and the four chords of the sky rite. No samples.

All events are mono until the scene places them in 3D. Re-render a single
voice with python3 tools/art/compose_elements.py <name>. Requires scipy/numpy.
"""
from pathlib import Path
import sys, zlib, wave
import numpy as np
from scipy import signal

OUT = Path(__file__).resolve().parents[2]/'art/sound'
OUT.mkdir(exist_ok=True, parents=True)
RATE = 32000
TAU = 2*np.pi
def time(duration):
    return np.arange(round(duration*RATE))/RATE

def noise(t, lo, hi):
    bp=signal.butter(2, (lo, hi), 'bandpass', fs=RATE, output='sos')
    x=signal.sosfilt(bp,rng.standard_normal(len(t)))
    return x/x.std()

def sine(hz, t):
    if np.isscalar(hz): return np.sin(TAU*t*hz)
    return np.sin(TAU/RATE*np.cumsum(hz))

def bump(t, a, peak, end):
    return np.sin(.5*np.pi*np.clip((t-a)/(peak-a),0,1))**2*np.cos(.5*np.pi*np.clip((t-peak)/(end-peak),0,1))**2

def flutter(t, rate):
    return np.interp(t, np.arange(0,t[-1]+1/rate,1/rate), rng.uniform(.13,1.,int(np.ceil(t[-1]*rate))+1))

def place(x, start, sound):
    a=round(RATE*start)
    n=min(len(sound),len(x)-a)
    if n>0: x[a:a+n]+=sound[:n]

def emit(key, data, loop=False):
    if len(sys.argv)>1 and key not in sys.argv[1:]: return
    # The generated loops contain a tail long enough for a circular overlap.
    if loop:
        n=round(.45*RATE)
        s=np.linspace(0,.5*np.pi,n)
        data[:n]=data[:n]*np.sin(s)+data[-n:]*np.cos(s)
        data=data[:-n]
    else:
        n=round(.035*RATE)
        data[:96]*=np.linspace(0,1,96)
        data[-n:]*=np.linspace(1,0,n)
    data=signal.sosfilt(signal.butter(1,28,'highpass',fs=RATE,output='sos'),data)
    gain=.19/np.sqrt(np.mean(data*data))
    data=np.tanh(data*min(gain,.95/np.percentile(abs(data),99.94)))
    with wave.open(str(OUT/(key+'.wav')),'wb') as f:
        f.setparams((1,2,RATE,len(data),'NONE','not compressed'))
        f.writeframes((data*30700).astype('<i2').tobytes())

def pebbles(x,duration,count,kind):
    for k in range(count):
        f=rng.uniform(.2,1.)
        t=time(.16 if kind=='stone' else .08)
        u=rng.uniform(.0,.98)
        if kind=='stone':
            # Irregular aftershocks and grit, quite separate from the deep initial crack.
            start=(.08+u*u*.88)*duration
            y=(noise(t,170,800)*.7+noise(t,1090,6400)*.6)*np.exp(-t*235)
            for h in [257,398,674,840]:
                y+=sine(h/f,t)*np.exp(-t*122/f)*.142
            vol=f*(1-u*.82)*.77
        elif kind=='water':
            start=u*duration
            y=sine((310/f**2)*(1+.36*np.minimum(1,t*52)),t)*np.exp(-t*(125/f))
            y+=noise(t,950,5900)*np.exp(-105*t)*.24
            vol=f*.148
        else:
            start=u*duration
            y=noise(t,300 if f>.64 else 1050,9900)*np.exp(-t*440*f)
            y+=sine((690/f)*np.exp(-74*t),t)*np.exp(-155*t)*1.15
            vol=f**3*1.12
        place(x,start,vol*y)

def beds():
    t=time(6.45)
    swell=flutter(t,1.02)
    air=noise(t,65,270)*.30+noise(t,290,1700)*.13+noise(t,1900,7800)*.03
    emit('upwind',air*(.29+swell)+sine(365+32*swell,t)*swell**4*.07,True)
    fire=noise(t,56,168)*.11*flutter(t,9)+noise(t,640,4600)*.033*flutter(t,21)
    pebbles(fire,t[-1],177,'fire')
    emit('hearth',fire,True)
    rapids=noise(t,80,420)*.17+noise(t,450,1800)*.12+noise(t,1950,9500)*.067
    rapids*=.5+flutter(t,3.2)
    pebbles(rapids,t[-1],1208,'water')
    emit('rapids',rapids,True)
    rain=noise(t,168,480)*.04+noise(t,360,3300)*.03+noise(t,3100,9000)*.034
    for i in range(730):
        a=time(.041)
        place(rain,rng.uniform(0,t[-1]),noise(a,890,7250)*rng.uniform(.01,.39)**2.5*np.exp(-183*a))
    emit('rain',rain,True)

def breakage():
    t=time(2.18)
    shatter=noise(t,39,163)*np.exp(-3.6*t)*.42+noise(t,765,7256)*np.exp(-39*t)*.47
    shatter+=sine(41+101*np.exp(-23*t),t)*np.exp(-5.5*t)*.56
    pebbles(shatter,2.12,91,'stone')
    shatter+=noise(t,87,513)*bump(t,0,.14,1.58)*.14*flutter(t,16)
    for onset in [.023,.094,.125,.23,.51]:
        a=time(.29)
        place(shatter,onset,(noise(a,51,325)+.26*noise(a,580,4030))*np.exp(-a*21.)*.59)
    body=noise(time(.72),70,1250)*np.exp(-time(.72)*8.)*.012
    emit('fault',shatter+signal.fftconvolve(shatter,body)[:len(t)])
    for key, f, speed in [('ash',1.,.82),('plunge',1.37,1.52),('collapse',.72,.63)]:
        t=time(2.13/speed)
        u=t*speed
        y=noise(t,32,118)*.51+noise(t,120,460)*.30
        y+=noise(t,780,4200)*.34*np.exp(-u*5.)+noise(t,2700,9800)*np.exp(-u*20)*.45
        y*=np.exp(-u*(1.77 if key=="plunge" else 2.8))*(.51+flutter(t,12))
        if key=='plunge':
            pebbles(y,1.33,274,'water')
            y+=noise(t,970,6500)*.32*bump(u,.08,.26,1.85)*flutter(t,30.)
        else:
            y+=sine(46*f+116*np.exp(-27*u),t)*np.exp(-4.3*u)*.73
            pebbles(y,1.65/speed,85,'fire' if key=='ash' else 'stone')
        emit(key,y)
    t=time(1.42)
    frost=noise(t,130,1780)*np.exp(-4*t)*.4
    for i in range(67):
        a=time(.27)
        f=rng.uniform(1250,6200)
        ice=(np.sin(a*TAU*f)+.3*np.sin(a*TAU*1.78*f))*np.exp(-28*a)*rng.uniform(.06,.39)
        place(frost,rng.random()**2*1.26,ice)
    emit('rime',frost)

def currents():
    t=time(.64)
    u=bump(t,.0,.21,.63)
    y=(noise(t,78,420)*.3+noise(t,620,3300)*.1+sine(110+u*106,t)*.08)*u**2
    y+=noise(t,2700,10920)*bump(t,.12,.23,.41)*.055
    emit('sweep',y)
    t=time(1.18)
    chime=(noise(t,810,9400)*.57+noise(t,81,360)*.65)*np.exp(-t*32)
    for f,a in [(588,.20),(1175,.18),(2050,.12),(2370,.19),(3871,.11),(6905,.047)]:
        chime+=sine(f,t)*np.exp(-t*(5.+a*6))*a
    chime+=sine(65+234*np.exp(-37*t),t)*np.exp(-11*t)
    emit('edge',chime)
    t=time(1.36)
    breathe=bump(t,0,.72,1.30)
    y=breathe*(noise(t,51,310)*.35+noise(t,460,5600)*.17+sine(140+116*t*t,t)*.1)
    y+=bump(t,.31,.76,1.18)*noise(t,1450,9800)*.11
    emit('lift',y)
    t=time(.82)
    y=(sine(710+t*t*776,t)*.12+noise(t,130,2520)*.13)*bump(t,.01,.48,.59)
    y+=sine(392+268*t,t)*bump(t,.19,.5,.56)*.16
    emit('ink',y)
    t=time(1.7)
    glint=np.zeros_like(t)
    for i in range(8):
        a=time(.66)
        f=293.66*rng.choice([2.,3.,4.,5.,6.])
        place(glint,.168*i,(sine(f,a)+.28*sine(2.011*f,a))*bump(a,0,.006,.65)*np.exp(-7.*a))
    pebbles(glint,1.49,84,'water')
    emit('pearls',glint)
    # Sparse glass partials for an audible QTE edge and its octave answer.
    t=time(.66)
    y=(sine(880,t)+.34*sine(1320,t)+.18*sine(4401,t))*np.exp(-7.*t)
    emit('cue',y)

def sky():
    t=time(6.86)
    x=noise(t,28,123)*np.exp(-2.2*t)*.83+noise(t,180,4300)*np.exp(-7.*t)*.47
    x+=sine(41.+np.exp(-t*18.)*67.,t)*np.exp(-t*4.)*.93
    # Sustained resonances emerge *after* the sky goes quiet.
    for i,(start,end,notes) in enumerate([(0,2.98,[38,50,57,61,64,69]),(2.,5.01,[35,47,54,59,62,66,73]),(4.05,6.86,[31,43,50,55,59,62,69,74])]):
        tone=np.zeros_like(t)
        for n in notes:
            hz=440.*2**((n-69)/12)
            v=TAU*(hz*t)+.12*np.sin(t*TAU*rng.uniform(4.7,5.7))
            for m in range(1,10):
                tone+=np.sin(m*v+rng.uniform(0,TAU)+t*m*rng.uniform(-1.3,1.3))*(.065/m)
                tone+=np.sin(m*v*.998+rng.uniform(0,TAU))*(.049/m)
        x+=tone*bump(t,start,start+(.32 if i==0 else .84),end)
    y=signal.fftconvolve(x,noise(time(1.85),150,4800)*np.exp(-time(1.85)*3.)*.006)[:len(t)]
    emit('cloudbreak',x+.61*y)

for fn in [beds,breakage,currents,sky]:
    rng=np.random.default_rng(zlib.crc32(fn.__name__.encode()))
    fn()

def ocean():
    t=time(9.45)
    surge=(.32+.367*np.cos(TAU*t/4.5)+.16*np.sin(TAU*t/3.+.9))*.71+.43
    wavebed=(noise(t,52,313)*.31+noise(t,360,1099)*.118+noise(t,1230,7240)*surge*.091)
    emit('surf',wavebed*surge*surge*(.61+.36*flutter(t,1.8)),True)
    t=time(7.45)
    cloud=noise(t,34,178)*.14+noise(t,210,680)*.064+noise(t,970,1690)*.018
    for i in range(4):
        cloud+=sine(68.11+42.1*i+1.34*np.sin(t*2.06+i),t)*.032
    emit('wheels',cloud*(.78+.27*flutter(t,4.)),True)
    t=time(.331)
    rail=np.zeros_like(t)
    a=time(.181)
    for delay,gain in [(0,1),(.099,.73)]:
        x=noise(a,45,544)*np.exp(-a*54.)+.16*noise(a,870,7000)*np.exp(-a*90.)
        for f in [104,183,242,510,1451]:
            x+=sine(f,a)*np.exp(-a*39.)*(.15 if f<500 else .043)
        place(rail,delay,x*gain)
    emit('joint',rail)
    t=time(2.9)
    bell=sum(sine(f,t)*np.exp(-d*t)*w for f,d,w in [(1582,1.76,.5),(1590,2.1,.21),(2703,2.9,.22),(3620,3.6,.15),(5982,5.,.06)])
    emit('glass',bell)
    t=time(8.45)
    deep=(noise(t,31,146)*.24+noise(t,156,424)*.087)*(.64+flutter(t,.85))
    for i in range(38):
        a=time(.24)
        f=rng.uniform(251.,588.)
        place(deep,rng.uniform(.0,8.04),sine(f*(1.+.17*np.minimum(a*14.,1.)),a)*np.exp(-47*a)*rng.uniform(.04,.38))
    emit('undertow',deep,True)
rng=np.random.default_rng(3917)
ocean()

def link_start():
    # A pair of glass notes, the channel opening, then a quiet interval
    # before the outline picks up colour. Generated from scratch at 32 kHz.
    t=time(5.24)
    x=np.zeros_like(t)
    for start,pitch in [(0.,659.26),(.124,987.77),(.29,1318.51),
                        (3.23,493.88),(3.49,739.99),(3.86,987.77),(4.15,1318.51)]:
        a=time(1.15)
        bell=sine(pitch,a)+.26*sine(pitch*2.007,a)+.1*sine(pitch*4.29,a)
        place(x,start,.216*bell*np.exp(-4.6*a)*bump(a,0,.006,1.14))
    surge=bump(t,.35,1.79,2.42)
    run=np.clip((t-.35)/1.75,0,1)
    x+=surge*(.103*noise(t,210,2911)+.035*noise(t,4100,8900)+.146*sine(84+223*run*run,t))
    x+=bump(t,1.79,2.02,2.66)*.26*sine(133-80*run,t)
    x+=bump(t,2.89,3.58,4.96)*(.096*noise(t,73,780)+.023*noise(t,1780,7630))
    emit("link_start",x)

rng=np.random.default_rng(80124)
link_start()
