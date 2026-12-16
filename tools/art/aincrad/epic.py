"""Original score, second orchestration: suspended fifths, the square, the long ascent.
Changes of subdivision, dynamics and instrumentation follow the 24 fps picture cut.
No third-party composition, melody, loop or reference soundtrack is used.
"""
from functools import lru_cache
from fractions import Fraction
from pathlib import Path
import math,os,re,json,time,collections
import numpy as np
from scipy import signal as sig
from scipy.io import wavfile as wav
from music import SR,FRAMES,LIB,STUDIO,amp,pitch,empty,shape,mix,filter_sound,room,envelope,wave,resample
from chamber import sha

rng=np.random.default_rng(3147119)
DEST=STUDIO/'ascent'
DEST.mkdir(exist_ok=True,parents=True)
ENSEMBLE={
    'bass':('low',.14,.57),'cello':('low',.26,.83),'bigcello':('low',.36,.76),
    'short':('motion',.14,.79),'cellos_sp':('motion',.21,.86),'vla_sp':('motion',-.11,.79),'vln_sp':('motion',-.37,.89),
    'viola':('bows',.036,.76),'violet':('bows',.16,.86),'strings':('bows',-.321,.93),'forte':('bows',-.146,.96),
    'solo':('solo',-.117,.621),'tremolo':('bows',.12,.862),
    'horn':('brass',-.237,.674),'bright_horn':('brass',-.16,.741),'trumpet':('brass',.128,.79),
    'lowbrass':('brass',.223,.781),'tuba':('brass',.151,.658),
    'horn_sp':('brass',-.191,.758),'trumpet_sp':('brass',.273,.823),'brass_sp':('brass',.254,.813),
    'flute':('solo',-.214,.617),'oboe':('solo',.079,.692),'harp':('solo',-.41,.814),'glock':('solo',.31,.87)}
DECAY=('harp','short','glock')
@lru_cache(maxsize=35)
def sample(key):
    rate,x=wav.read(LIB/key)
    x=x.astype('f')/(float(np.iinfo(x.dtype).max) if x.dtype.kind in 'iu' else 1.)
    if x.ndim==1:x=np.column_stack((x,x))
    # Only discard the unplayed leader, retaining bow, lip, pedal and beater transients.
    length=rate//140
    chunks=x[:len(x)//length*length].reshape(-1,length*2)
    amplitude=np.sqrt(np.mean(chunks*chunks,axis=1))
    onset=max(.0,(np.argmax(amplitude>amplitude.max()*.087)-1)*length/rate-.009)
    w=rate//17
    meter=np.sqrt(np.mean(x[:len(x)//w*w].reshape(-1,w*2)**2,axis=1))
    gain=.69*meter.max()+.31*np.percentile(meter,95)
    return x[int(rate*onset):],rate,max(gain,.000001)
def pcm(src,ratio):
    # Long sample tails stay outside the instrument gate. A polyphase filter controls aliasing.
    a=Fraction(float(1./ratio)).limit_denominator(593)
    return sig.resample_poly(src,a.numerator,a.denominator,axis=0).astype('f')
class Session:
    def __init__(self):
        self.events=[]
        self.bank=collections.defaultdict(list)
        self.track={k:empty() for k in ['low','motion','bows','brass','solo','skins','metal','foundation']}
        self.used=collections.Counter()
        self.voice_count=collections.Counter()
        self.info=json.load(open(LIB/'takes_epic.json'))
        for rec in self.info:
            path=LIB/rec['local']
            if not path.is_file():raise RuntimeError('Missing performance '+str(path))
            assert sha(path.read_bytes())==rec['hash']
            # The legacy solo violin is labelled C4=261.6 Hz; section files are C3=261.6.
            rec['note']=pitch(rec['pitch'])+(0 if rec['family']=='solo' else 12) if rec['pitch'] else 0
            self.bank[rec['family']].append(rec)
        self.register={}
        for voice,values in self.bank.items():
            self.register[voice]=[min(v['note'] for v in values),max(v['note'] for v in values)]
    def select(self,family,midi,layer):
        choices=self.bank[family]
        cost=lambda e:abs(e['note']-midi)+.997*abs(e['layer']-layer)
        minimum=min(map(cost,choices))
        nearest=[e for e in choices if abs(cost(e)-minimum)<.00001]
        return min(nearest,key=lambda e:self.used[e['local']]+rng.random()*.25)
    def sound(self,family,t,p,d,db,pan=None,tier=2,attack=None,release=None,tuning=.0,expression=.0,speed=1.,extra=.0):
        note=pitch(p)
        event=self.select(family,note,tier)
        raw,rate,rms=sample(event['local'])
        group,x,width=ENSEMBLE.get(family,('skins',.0,.89))
        if family.startswith(('gong','susp','crash','bronze','chime')):group='metal'
        if pan is not None:x=pan
        x=np.clip(x+rng.normal(0.,.014),-.94,.94)
        percussive=group in ('skins','metal')
        impulse=percussive or family.endswith('_sp') or family in DECAY
        if family in ('short','harp','glock') and tier<2:db-=.87
        if family=='harp' and event['pitch']=='G1':tuning+=.21
        if not percussive:tuning+=rng.normal(0.,.023)
        factor=speed*2**((note-event['note']+tuning)/12.)
        attack=(.0037 if impulse else .086) if attack is None else attack
        release=(.091 if impulse else .237) if release is None else release
        span=d+release*(.23 if impulse else .57)
        material=raw[round(extra*rate):round((extra+span*factor+.018)*rate)]
        if len(material)<24:return
        voice=pcm(material,factor*rate/SR)[:int(SR*span)]
        if len(voice)<32:return
        gate=len(voice)/SR
        release=min(release,.73*gate)
        shape(voice,min(attack,.741*gate),release)
        if expression!=.0:
            u=np.linspace(0.,1.,len(voice),dtype=np.float32)
            slope=(1-np.cos(u*np.pi))*.5 if expression>0 else np.cos(u*np.pi*.5)**2
            voice*=(1.-abs(expression)+abs(expression)*slope)[:,None]
        if family.endswith('_sp') and tier<=2:
            voice=filter_sound(voice,5580.)
        # Slight anticipation of a brass attack and small spread inside each desk.
        lag=rng.uniform(-.012,.012) if not percussive else rng.uniform(-.005,.005)
        lag-=.028 if family.endswith('_sp') else .047 if family in ('horn','lowbrass','trumpet','bright_horn') else .0
        gain=amp(db+float(rng.normal(0.,.453)))/rms
        mix(self.track[group],voice,t+lag,gain,x,width)
        self.used[event['local']]+=1;self.voice_count[family]+=1
        self.events.append([round(t+lag,4),family,p,round(d,3),round(float(db),2),round(float(x),3),event['local']])
    def melody(self,voice,level,events,pan,tier=2,shift=0,tune=.0,lag=.0):
        for t,p,d,delta in events:
            self.sound(voice,t+lag,pitch(p)+shift,d,level+delta,pan,tier,attack=min(.127,.18*d),
                       release=min(.311,.36*d),tuning=tune,expression=.189 if d>1.13 else -.17)
    def call(self,t,p,d,db,force=1.):
        """Horn section in individual entries. Wider, brighter doubling at the crest only."""
        self.sound('horn',t,p,d,db,-.309,3 if force>.65 else 2,attack=.048,release=.24,tuning=-.036)
        self.sound('bright_horn',t+.031,p,d*.986,db-3.41,.027,3,attack=.087,release=.31,tuning=.051)
        if force>.737:
            self.sound('lowbrass',t+.028,pitch(p)-12,d*.916,db-3.7,.281,3,attack=.079,release=.223,tuning=-.036)
        if force>.93:
            self.sound('trumpet',t+.039,pitch(p)+12,d*.931,db-5.716,.126,3,attack=.081,release=.233,tuning=.018)
    def shot(self,t,level,weight=1.,side=0.):
        """Close beater, larger room drum, long sub resonance. Separate transients can be muted."""
        self.sound('bdrum_fff_1' if weight>.79 else 'bdrum_f_1',t,0,2.63,level,side,attack=.003,release=1.023,speed=.789+.22*weight)
        self.sound('EthnicLargeMallet_hit_ff_%d'%(1+int(10*t)%2),t+.041,0,1.198,level-2.731,-.31+side,.0,speed=.641+.1*weight,release=.36)
        self.sound('tenor_f_%d'%(1+round(t)%2),t+.011,0,1.179,level-5.49,.367+side,.0,speed=.751+.11*weight,release=.521)
        if weight>.784:self.sound('timp1',t+.036,0,1.691,level-5.36,.083,speed=.836,release=.779)
        tsub=np.arange(round(1.96*SR),dtype=np.float32)/SR
        vib=37.91*tsub+(19.61/13.61)*(1.-np.exp(-13.61*tsub))
        y=(np.sin(math.tau*vib)+.174*np.sin(vib*(math.tau*2.013)))*np.exp(-3.71*tsub)
        x=y*(1.-np.exp(-103.*tsub))
        mix(self.track['foundation'],x,t+.009,amp(level-4.)*(.674+.426*weight))
    def cymbal(self,t,db,wide=True):
        if wide:
            self.sound('crash_hit_ff_loose',t,0,6.64,db-.37,.39,speed=.937,release=2.17)
            self.sound('gong_hit_mp',t+.041,0,4.716,db-2.14,-.327,speed=.741,release=1.98)
        else:
            self.sound('susp_hit_softmall_mp',t+.027,0,4.647,db,.177,speed=.893,release=1.817)
    def swell(self,end,duration,db):
        # Time the cymbal mallet roll so its recorded crest coincides with the cut.
        self.sound('susp_hit_softmall_roll2_cresc',end-duration,0,duration+.47,db,.321,attack=.511,release=.64,speed=3.72/duration)
        self.sound('bdrum_roll_short_2',end-1.33,0,1.51,db+1.43,-.194,attack=.324,release=.29,speed=.717)
    def release(self):
        info=sorted(self.events,key=lambda x:x[0])
        print('Orchestra',len(info),'entries',len(self.used),'distinct samples',flush=True)
        (DEST/'performance.json').write_text(json.dumps(dict(cues=info,instruments=dict(self.voice_count),takes=dict(self.used)),indent=1,ensure_ascii=False))
        for bus,x in self.track.items():
            wave(DEST/(bus+'.wav'),x)
def band(t,d):return np.arange(round(d*SR),dtype='f')/SR+t

# The long notes share a bass pedal across adjacent cuts. Notes in each voicing are
# written low to high. Dynamic entries are placed independently from the harp and percussion.
BARS=[
 (7.5,'B1 F#2 D3 A3 C#4 F#4',-32.43),(10.5,'G1 D2 B2 A3 D4 B4',-33.5),(13.5,'D2 A2 F#3 A3 E4 F#4',-31.58),
 (16.5,'E1 B2 G3 B3 D4 F#4',-30.4),(19.5,'F#1 C#3 F#3 A3 C#4 E4',-31.8),
 (22.5,'G1 D2 B2 G3 A3 D4',-39.),(25.5,'A1 E2 A2 A3 C#4 E4',-39.3),
 (28.5,'B1 F#2 B2 F#3 D4 F#4',-35.01),(30.6667,'D2 A2 D3 A3 F#4 A4',-34.14),
 (32.8333,'A1 E2 A2 B3 E4 C#5',-32.47),
 (35.,'G1 D2 B2 A3 F#4 D5',-29.74),(38.25,'A1 E2 A2 D4 E4 A4',-30.61),
 (41.5,'F#1 D2 A2 F#3 A3 E4',-42.93),(44.75,'G1 D2 B2 G3 B3 D4',-38.34),
 (48.,'E1 B2 G3 B3 E4 G4',-35.4),(51.5,'B1 F#2 D3 A3 D4 F#4',-35.6),
 (55.,'G1 D2 B2 A3 D4 A4',-35.12),(58.25,'F#1 D2 A2 D3 F#4 A4',-33.02),
 (61.5,'E1 B2 G3 B3 F#4 G4',-31.74),(63.5,'G1 D2 B2 G3 D4 B4',-30.77),
 (65.5,'A1 E2 C#3 A3 E4 A4',-30.12),
 (67.5,'B1 F#2 B2 D4 F#4 B4',-28.46),(69.5,'G1 D2 B2 A3 D4 G4',-28.36),
 (71.5,'A1 E2 A2 D4 E4 B4',-28.94),
 (73.5,'D2 A2 D3 F#3 A4 E5',-26.64),(75.625,'C#2 A2 E3 A3 E4 A4',-27.813),
 (77.75,'B1 F#2 D3 B3 D4 F#4',-27.12),(79.875,'G1 D2 B2 G3 B3 D4',-27.9),
 (82.,'E1 B2 E3 G3 B3 G4',-27.71),(84.,'A1 E2 B2 D4 E4 A4',-28.46),
 (86.25,'D2 A2 D3 F#3 A4 E5',-29.53),(90.,'',-90.)]
def foundation(s):
    n=s.sound
    for start,tone,sec,db,group in ((.12,'B1',6.37,-42.31,'bass'),(.837,'F#3',5.97,-45.,'viola'),
         (2.371,'C#4',4.64,-44.61,'tremolo'),(3.5,'A3',3.59,-38.37,'cello'),(4.841,'E4',2.21,-37.57,'strings'),(5.81,'A4',1.26,-35.21,'strings')):
        n(group,start,tone,sec,db,attack=.61,expression=.79,release=.317)
    n('harp',1.562,'F#4',2.71,-40.,-.367,release=.691)
    n('glock',3.427,'C#6',2.82,-47.,.26,release=1.17)
    for j,(t,p,db) in enumerate(BARS[:-1]):
        chord=p.split()
        dur=BARS[j+1][0]-t
        if j==23:dur=1.384
        for i,(tone,voice,volume,side) in enumerate(zip(chord,
           ['bass','cello','viola','viola','strings','strings'],[-.93,.0,-1.61,-4.086,-4.728,-7.08],[.076,.331,.097,-.162,-.393,-.063])):
            if j in (5,6,12,13,14,15) and i in (0,3,5):continue
            if j in (7,8,9) and i in (2,4):continue
            if j in (0,1,3,4) and i==4:continue
            if j in (21,22,23) and i==2:continue
            if i==2 and j>=18:voice='violet'
            if i==4 and j>=21:voice='forte'
            shift=rng.uniform(-.040,.043)-(.051 if j else -.014)
            attack=(.089 if j in (0,3,10,18,21,24,28) else .31)+.021*i
            if j==12:attack=.961
            n(voice,t+shift,tone,dur+.136,db+volume,side,3 if j>=21 else 1,
                   attack=attack,release=.311 if j<30 else 1.413,expression=.37 if j in (1,2,9,11,16,17,19,22,23,29) else -.147)
        if j in (3,10,18,20,21,22,24,25,26,27,28,29,30):
            n('tuba',t+.011,chord[0],dur*.81,db-1.6,.064,3 if j>=20 else 2,attack=.074,release=.36)
            n('lowbrass',t+.067,chord[1],dur*.83,db-2.18,.247,3 if j>=21 else 2,attack=.091,release=.356)
            if j>18:n('bigcello',t-.087,pitch(chord[1])+12,dur*.913,db-3.136,.394,3,attack=.127,release=.319)
        if j in (0,1,2,5,6,12,13,14,16,17,21,24,28,30):
            notes=[1,2,3,4,5,3,4] if j not in (5,6) else [1,3,4,5,3,4]
            roll=.0621 if j in (0,21,24) else .129 if j==30 else dur/11.
            for u,idx in enumerate(notes):
                tone=pitch(chord[idx])+12*(j in (5,6,12,16) and idx<=4)
                n('harp',t+.057+u*roll,tone,2.47,max(db-2.71,-36.12)-.316*u,-.417+.097*u,release=.713)
    for t,d,p,db in [(4.37,2.61,'B3',-39.46),(13.57,2.84,'F#4',-36.71),(18.484,2.94,'C#4',-36.1),
            (32.769,2.21,'E4',-36.2),(46.47,1.49,'D4',-41.87),(50.43,1.01,'B4',-36.44),
            (57.71,3.68,'A4',-37.),(61.61,5.7,'B4',-36.07),(68.291,4.72,'A4',-32.11),(83.713,2.51,'E5',-32.79)]:
        n('tremolo',t,p,d,db,.321,2,attack=min(.641,d*.41),release=.63,expression=.64)


def figures(s):
    """Six-pulse marketplace, uneven seven-beat footsteps and the final 3+3+2 string figure."""
    n=s.sound
    for j,(t,p,db) in enumerate(BARS[:-1]):
        v=list(map(pitch,p.split()))
        dur=BARS[j+1][0]-t
        if j in (5,6):
            for k,index in enumerate([1,2,4,2,3,5,1,2,4,2,5,4]):
                n('short' if k%3==0 else 'harp',t+k*dur/12,v[index]+(0 if k%3==0 else 12),.614,-34.37-(0 if k%3==0 else 3.14),pan=.217 if k%2 else -.164,release=.193)
        if j in (14,15):
            for k,idx in enumerate((1,3,2,1,3,1,4)):
                n('cellos_sp',t+k*.5,v[idx],.46,-33.871-(0 if k in (0,3,5) else 2.973),.277,2,release=.156)
        if j not in (1,2,3,4,7,8,9,10,11,16,17,18,19,20,21,22,23,24,25,26,27,28,29):continue
        span=dur/8.
        dbl=j>=17
        heavy=j>=18
        drive=j in (9,18,19,20,21,23,24,25,26,27,28,29)
        gain=db+(-1.36 if heavy else -3.27)
        for k in range(8):
            if j==23 and k>=6:break
            if j<3 and k in (1,4,6):continue
            a=t+k*span
            emphasis=(.0,4.72,3.61,.54,4.21,3.87,.71,4.63)[k]
            if j==22:emphasis+=1.716
            root=v[1] if k in (0,2,3,4,6,7) else v[2]
            if k%3==0:root=v[0]+12
            if k==7:root=v[1]+12
            n('cellos_sp',a,root,span*1.36,gain-emphasis,.263,2,release=.173,expression=-.17)
            if j>=7 and k in (0,2,4,7):
                n('short',a+.033,v[1],span*1.397,gain-emphasis-3.51,.397,2,release=.144)
            if j in (17,18,19,20,21,22,23,24,25,26,27,28,29) or k%3==0:
                n('vla_sp',a+span*(.39 if dbl else .0),v[(2,3,3,2,3,4,3,4)[k]],span*1.25,gain-emphasis-3.1,-.033,2,release=.118)
            if drive or (j>=7 and k%2==0):
                n('vln_sp',a+.014,v[(4,3,5,4,3,4,3,4)[k]],span*1.13,gain-2.21-emphasis,-.407,2,release=.103)
            if drive and k in (1,2,4,5,7):
                index=(3,5,4,3,4,3,4,5)[k]
                n('vln_sp',a+span*.499,v[index],span*.935,gain-5.437,-.289,2,release=.096)
        if j in (3,9,10,17,18,19,20,21,22,23,25,26,27,28,29):
            strokes=[0,3,6] if j not in (9,17,23) else [0,4,5]
            for k in strokes:
                n('horn_sp',t+span*k+.016,v[2],.467,db-2.891,-.231,3,release=.163)
                n('brass_sp',t+span*k+.009,v[1],.393,db-3.379,.226,3,release=.163)
                if j in (19,21,25,27,29) and k>0:n('trumpet_sp',t+k*span+.018,v[3]+12,.387,db-7.1,.036,3,release=.22)

def themes(s):
    # A questioning upward fourth and a falling answer. The same contour moves from
    # a single player, through the streets, into three brass desks at the reveal.
    s.melody('flute',-32.91,[(8.26,'F#4',.531,-1.9),(8.969,'B4',1.13,.3),(10.127,'C#5',.41,-1.),
       (10.536,'D5',1.28,.0),(11.873,'E5',.47,-2.1),(12.372,'B4',.857,-.93),(13.46,'A4',1.13,.27),
       (14.82,'F#4',.46,-1.63),(15.441,'A4',.83,-2.479)],-.19)
    s.melody('solo',-35.19,[(7.761,'D5',1.617,-.37),(9.38,'F#5',.891,1.1),(10.407,'G5',1.284,-.81),
        (11.87,'E5',.663,-.77),(12.597,'D5',1.,.23),(13.531,'F#5',1.496,1.046),(15.,'E5',1.19,-.941)],-.276,1)
    for t,p,d,v in [(15.739,'B2',.67,-32.3),(16.491,'E3',1.087,-28.44),(17.639,'G3',.393,-29.67),
                    (18.03,'B3',.88,-29.13),(18.944,'A3',.541,-30.41),(19.517,'F#3',1.889,-29.49)]:
        s.call(t,p,d,v,.61)
    s.melody('oboe',-32.51,[(22.618,'G4',.45,-1.),(23.17,'B4',.391,.0),(23.656,'A4',.59,-.71),
        (24.319,'D4',.79,.21),(25.263,'C#4',.32,-1.),(25.739,'E4',.687,-.071),
        (26.417,'A4',.383,.32),(26.893,'C#5',.773,-1.27),(27.751,'B4',.6,-1.54)],.117)
    s.melody('flute',-33.74,[(27.94,'F#4',.47,-1.2),(28.49,'B4',.89,.47),(29.524,'C#5',.383,-1.26),
        (30.024,'D5',1.11,.36),(31.163,'A4',.46,-1.),(31.671,'D5',.47,-1.4),
        (32.207,'F#5',.52,-1.43),(32.786,'E5',1.22,-1.),(34.083,'C#5',.641,-1.63)],-.116)
    high=[(34.537,'D4',.46,-2.),(35.026,'G4',1.191,.16),(36.244,'A4',.39,-1.),(36.728,'B4',.664,-.31),
          (37.416,'D5',.746,.27),(38.253,'E5',1.121,.37),(39.382,'D5',.57,-.21),(39.981,'A4',1.193,-.941)]
    s.melody('forte',-28.1,high,-.217,2)
    s.melody('horn',-30.37,high,.096,2,shift=-12,lag=.036)
    # At the meadow cut the large ensemble falls away. Keep bow changes audible.
    single=[(41.847,'A4',.667,-2.),(42.583,'D5',1.261,.0),(43.907,'C#5',.68,-.89),
          (44.71,'B4',1.54,.7),(46.356,'A4',.617,-2.),(47.112,'F#4',.679,-1.36),
          (48.023,'G4',1.392,.16),(49.463,'A4',.48,-1.71),(50.006,'B4',.926,-.37),
          (51.072,'G4',.383,-1.2),(51.53,'F#4',2.071,-.569)]
    s.melody('solo',-31.77,single,-.187,1)
    s.melody('cello',-30.047,[(48.144,'E3',1.38,.0),(49.759,'G3',.741,-.37),(50.631,'B3',.782,-1.417),
           (51.61,'F#3',1.84,.06),(53.676,'D3',1.16,-1.727)],.261)
    s.melody('flute',-34.08,[(54.923,'B4',.73,-1.7),(55.717,'D5',1.033,.21),(56.839,'E5',.44,-1.),
            (57.286,'F#5',1.13,-1.1),(58.547,'A5',1.21,-1.31),(59.9,'F#5',.737,-1.4)],-.093)
    s.melody('strings',-31.117,[(55.13,'D4',1.11,-.3),(56.234,'G4',.827,.0),
            (57.08,'B4',1.067,.17),(58.28,'A4',1.492,.0),(59.923,'E5',1.27,-1.61)],-.4)
    ascent=[(60.974,'B3',.477,-1.1),(61.493,'E4',.73,.39),(62.251,'G4',.242,-.29),
            (62.527,'B4',.817,.084),(63.51,'D5',.846,.713),(64.488,'B4',.456,-.32),
            (65.036,'G4',.441,-.716),(65.531,'A4',.423,.0),(66.031,'C#5',.419,.22),
            (66.512,'D5',.415,.49),(67.014,'E5',.453,.81)]
    s.melody('forte',-29.71,ascent,-.367)
    s.melody('horn',-30.671,ascent,.17,3,shift=-12,lag=.025)
    for t,p,d,v in [(67.493,'B2',.741,-25.77),(68.279,'F#3',.914,-26.07),(69.539,'G3',.713,-25.63),
                    (70.283,'D4',.941,-26.1),(71.539,'E4',.483,-25.094),(72.039,'C#4',.644,-24.74)]:
        s.call(t,p,d,v,.89)
    s.melody('strings',-28.23,[(67.512,'F#5',1.286,.0),(68.834,'E5',.621,-.23),(69.473,'D5',.673,-.62),
                             (70.258,'B4',.812,-.21),(71.493,'A4',.48,-.513),(72.021,'E5',.59,.623)],-.317,2)
    # Full statement in major. A small breath at the hinge makes room for the wall of sound.
    theme=[(73.492,'D4',.821,.0),(74.397,'E4',.32,-1.4),(74.737,'F#4',.839,.8),
           (75.63,'E4',.694,-.21),(76.374,'C#4',.253,-1.91),(76.671,'A3',.93,-.52),
           (77.752,'B3',.71,.7),(78.498,'D4',.332,-.61),(78.848,'F#4',.814,.33),
           (79.862,'G4',.763,.0),(80.691,'F#4',.251,-1.36),(80.98,'D4',.87,-.41),
           (82.048,'B3',.725,-.729),(82.805,'E4',.727,-.21),(83.575,'D4',.345,-1.32),
           (84.037,'C#4',.862,-.74),(84.987,'E4',.749,-1.43),(86.234,'D4',2.41,-1.369)]
    for t,p,d,adj in theme:s.call(t,p,d,-24.24+adj,1.012 if (t<82. or t>86.) else .879)
    s.melody('forte',-26.13,theme,-.407,2,shift=12,tune=-.014,lag=.042)
    s.melody('strings',-31.18,theme,.059,2,shift=12,tune=.079,lag=.061)
    s.melody('viola',-30.72,[(73.764,'F#3',1.38,.0),(75.271,'A3',1.483,-1.11),(76.746,'E3',.794,-1.),
             (77.78,'D3',1.62,.0),(79.963,'G3',1.38,-.5),(81.492,'B3',1.043,.63),(82.598,'D4',1.022,.0),
             (84.,'E4',1.471,.61),(85.9,'A3',2.156,-1.76)],.297,1)
    for t,p,db in [(7.71,'F#5',-37.14),(16.563,'B5',-38.7),(35.076,'D6',-38.7),(42.019,'A5',-44.6),
                   (55.719,'D6',-38.3),(67.64,'B5',-38.11),(73.597,'D6',-36.054),(86.566,'A5',-37.4)]:
        s.sound('glock',t,p,3.61,db,release=1.41)

def battery(s):
    # Hand-to-stick exchanges are deliberately sparse under the unaccompanied melody.
    for t,db,k in [(4.744,-36.,.71),(6.361,-34.7,.49),(7.515,-24.31,.91),(13.54,-29.,.743),
       (16.49,-21.417,.89),(19.519,-25.71,.73),(28.504,-28.,.64),(32.817,-26.24,.59),
       (35.016,-22.43,.93),(38.296,-25.116,.76),(48.14,-31.14,.66),(51.54,-28.69,.61),
       (55.055,-26.54,.63),(58.24,-27.13,.66),(61.524,-22.18,.931),(63.531,-24.07,.82),
       (65.5,-22.714,.919),(67.493,-19.79,1.02),(69.49,-22.04,.87),(71.5,-20.64,.91),
       (73.49,-17.4,1.16),(75.629,-20.88,.931),(77.734,-19.6,.99),(79.856,-19.68,.914),
       (82.024,-19.44,.947),(84.,-21.783,.861),(86.233,-19.438,1.06)]:
        s.shot(t,db,k)
    for t,level,full in [(7.566,-31.,False),(16.524,-31.59,True),(35.076,-29.87,True),(48.036,-37.51,False),
                         (55.069,-34.17,False),(61.583,-31.66,False),(67.562,-28.53,True),
                         (73.534,-25.26,True),(79.924,-29.67,False),(82.028,-29.38,True),(86.251,-30.377,True)]:
        s.cymbal(t,level,full)
    for t,d,db in [(7.168,2.14,-34.),(16.461,2.69,-32.116),(35.034,2.164,-30.16),
                   (61.482,3.014,-34.31),(67.463,2.828,-29.91),(72.712,3.17,-28.11),(86.196,2.181,-30.29)]:s.swell(t,d,db)
    for j,(t,p,db) in enumerate(BARS[:-1]):
        if j not in (2,3,4,7,8,9,10,11,14,15,17,18,19,20,21,22,23,24,25,26,27,28,29):continue
        step=(BARS[j+1][0]-t)/8
        heavy=j>=18
        amount=-34.17 if j<9 else -30.61 if j<12 else -36.39 if j<18 else -26.37 if j<24 else -24.483
        pattern=(0,3,6) if j%3!=1 else (0,3,4.5,6)
        if j in (11,14,15):pattern=(.0,4.5)
        if j in (20,23,27,29):pattern=(0,2,3,5,6,7)
        for i,pos in enumerate(pattern):
            if j==23 and pos>4.9:continue
            level=amount-(1.8 if pos==0 else 3.41 if i%2==0 else .521)
            drum='EthnicLargeSticks_hit_f_'+str(1+(j+i)%2)
            s.sound(drum,t+pos*step,0,.841,level,-.271+.182*i,speed=.79+rng.uniform(-.064,.084),release=.267)
            if heavy or not pos:
                s.sound('bdrum_muted_ff_1',t+pos*step+.013,0,1.07,level-2.943,.12,release=.347,speed=rng.uniform(.877,1.181))
        if heavy or j in (9,10):
            for h in ([2,6,7.48] if j%3!=1 else [2,3.5,6,6.74,7.46]):
                if j==23 and h>4.5:continue
                rim='snare3_f_1' if h==6 else 'snare3_f_2' if h==2 else 'snare3_mp_1'
                s.sound(rim,t+h*step,0,.67,amount-(6.38 if h in (2,6) else 9.81),.319,release=.23,speed=.861+rng.normal(.0,.041))
    for at,count,level in [(16.5,5,-34.),(34.985,6,-32.),(61.481,7,-33.),(67.473,7,-29.),(72.743,6,-29.),(79.82,4,-32.),(86.18,6,-31.)]:
        for j in range(count):
            t=at-(count-j)*.068
            s.sound('snare3_p_'+str(1+j%2),t,0,.317,level-2.-6.*(count-j)/count,.393,speed=.831+.038*j,release=.096)
    s.sound('gong_smack_light1',17.136,0,2.49,-41.3,-.37,speed=.741)
    s.sound('gong_hit_f',73.53,0,7.711,-31.89,-.1,speed=.83,release=3.4)
if __name__=='__main__':
    p=Session()
    foundation(p);figures(p);themes(p);battery(p)
    p.release()
