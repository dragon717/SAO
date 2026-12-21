"""Procedural cue renderer. CSV seconds,cue,x,y,z (metres),linear gain,id."""
import argparse,csv,zlib
from pathlib import Path
import numpy as np
from scipy.signal import butter,sosfilt
from scipy.io.wavfile import write
S=48000
keys='enter reveal touch dismiss grip release bite drop handoff start alert rush block hurt miss edge hit victory unlock loot denied defeat charge swipe ignition steam ice flower splash wind arc rumble stone timber split stop rewind restore cancel rain thunder resident foot'.split()
def voice(k,i=0,n=0,dur=None):
 r=np.random.default_rng(zlib.crc32(f'{k},{i},{n}'.encode()))
 u=r.uniform
 D=dur or dict(charge=1.65,rumble=2.05,thunder=2.65,rain=3,stone=.32,touch=.26,foot=.3,grip=.22,release=.22,drop=.42,bite=.56,swipe=.79).get(k,1.07)
 y=np.zeros(round(D*S))
 p=u(.96,1.04)
 def layer(a,f,b,dec,start=0,attack=.001,end=None):
  j=round(start*S)
  t=np.arange(min(len(y)-j,int((attack+dec*8)*S)))/S
  if not len(t):return
  if b:
   w=sosfilt(butter(2,[f,b],fs=S,btype='bandpass',output='sos'),r.normal(size=len(t)))
   w/=np.sqrt(np.mean(w*w))+1e-8
  else:
   w=np.sin(2*np.pi*p*((end or f)*t+(f-(end or f))*dec*.43*(1-np.exp(-t/(dec*.43)))))
  y[j:j+len(t)]+=a*w*np.minimum(t/attack,1)*np.exp(-np.maximum(t-attack,0)/dec)
 def ring(f,a,l,s=0):
  for ratio,g in [(1,1),(1.501,.37),(2.68,.18),(4.14,.09)]:layer(g*a,f*ratio,0,l/ratio,s)
 def chips(count,span,amp,low,hi):
  for j in range(count):
   q=u(0,1);s=q*span;f=u(low,hi)
   layer(amp*(1-.67*q),f,f*2.7,u(.004,.024),s,.00045)
   layer(amp*.67,f*1.2,0,.012,s)
 if k in 'enter reveal touch dismiss start victory loot denied defeat flower stop rewind restore cancel handoff'.split():
  notes=dict(enter=[392,587,784,1175],reveal=[784,1175,1568],touch=[1568,2349],dismiss=[1175,784],denied=[294,277],defeat=[392,330,247],cancel=[659,494],stop=[440],rewind=[1568,1175,784],loot=[1175,1568,1976],handoff=[659,784]).get(k,[523,784,988,1046])
  short=k=='touch'
  layer(.13,950,5600,.008)
  layer(.19,490,0,.023,end=255)
  for j,f in enumerate(notes):ring(f,.31/(1+.3*j),.043 if short else .19,j*(.015 if short else .075))
  if not short:layer(.047,480,3200,.15,0,.082)
 elif k=='charge':
  for f,g in [(73,.14),(294,.053),(442,.044),(879,.025)]:
   layer(g,f,0,D,0,D*.94,f*1.16)
  layer(.115,175,2400,D,0,D*.98)
  for j in range(11):ring(580*2**(j/8),.082,.093,D*(1-(1-j/11)**1.7))
 elif k in ('swipe','wind','miss','edge','steam'):
  heavy=k=='swipe' and i==4
  a=.42 if heavy else (.28 if k in ('steam','wind') else .063)
  layer(.24,52,465,.132,0,a)
  layer(.114,470,4400,.102,0,a*.85)
  layer(.24,680 if heavy else 334,0,.29,0,a,71)
  if heavy:layer(.24,34,136,.22,.15,.34)
  if k=='edge':ring(1234,.2,.22)
 elif k in ('rumble','thunder'):
  base=[52,43,61][i%3]
  layer(.74,144,0,.31,end=base)
  layer(.37,32,133,.38,0,.024)
  layer(.3,127,667,.146)
  layer(.17,420,1750,.078,.023)
  layer(.28,890,6700,.043)
  chips(39,.57,.148,256,2500)
  for j in range(6):layer(.125,40,245,.24,u(.064,.81),.034)
 elif k in ('stone','timber','split','foot','drop','grip','release','unlock'):
  rock=k=='stone'; f=u(325,885) if rock else u(125,282)
  layer(.11 if rock else .3,f*.34,0,.039,end=f*.21)
  layer(.22,f*.48,f*3,.025)
  layer(.14,1240,5600,.009)
  for q in [1,1.67,2.41,3.9]:layer(.137/q,f*q,0,.036/q)
  chips(9 if rock else 6,.11,.082,480,2680)
  if rock:
   layer(.19,1800,8100,.016)
   layer(.1,144,493,.041)
   layer(.08,1.73*f,0,.055)
  if k=='unlock':
   ring(923,.3,.115,.045);layer(.18,84,650,.11,.16);ring(1318,.21,.24,.34)
  if k=='split':chips(23,.27,.16,180,1860)
 elif k in ('alert','rush','hurt','resident'):
  for h in range(1,13):
   layer(.18/h**.68,(149 if k=='hurt' else 91)*h,0,.22,.013,.045,(66 if k!='resident' else 135)*h)
  layer(.15,210,970,.21,0,.055)
  layer(.08,1180,2660,.08,.084)
  if k=='rush':
   for j in range(6):layer(.25,54,302,.044,.14*j)
 elif k in ('hit','block','bite'):
  layer(.46,218,0,.079,end=64)
  layer(.25,310,1930,.047)
  if k=='block':
   for q in [624,974,1673,2988,4720]:layer(.22,q,0,u(.065,.29))
  else:chips(35 if k=='bite' else 14,.24 if k=='bite' else .09,.18,790,4900)
 elif k in ('splash','rain','ice','arc','ignition'):
  layer(.17,123,3800,D*.22,0,.036)
  chips(112,D*.88,.11,650,4600)
  if k=='rain':layer(.08,220,6300,9)
  if k=='ignition':layer(.25,47,328,.32)
  for j in range(15):
   f=u(455,2600);s=u(0,D*.66)
   if k=='ice':ring(f,.095,.13,s)
   if k=='splash':layer(.09,f,0,.03,s,.003,f*1.6)
 else:raise ValueError(k)
 fade=min(len(y),int(S*(.054 if k=='charge' else .014)))
 y[-fade:]*=np.linspace(1,0,fade)
 return y
def save(path,y):
 write(str(path),S,np.rint(32767*.83*np.tanh(y/.83)).astype('int16'))
def render(a):
 with open(a.events,encoding='utf-8-sig') as stream:
  events=sorted([(float(t),k,float(x),float(y),float(z),float(g),int(i)) for t,k,x,y,z,g,i in csv.reader(stream)],key=lambda e:e[0])
 tracks={k:np.zeros((round(S*a.duration),2)) for k in ('ui','action','debris')}
 for n,(t,k,x,y,z,g,i) in enumerate(events):
  dur=None
  if k=='charge':
   stop=next((s for s,c,*_,v in events[n+1:] if c in ('swipe','cancel','rumble','ignition','ice','splash','wind','arc') and s>t),t+1.65)
   dur=np.clip(stop-t,.06,4)
  w=voice(k,i,n,dur)
  d=np.hypot(np.hypot(x,y),z-1.65)
  pan=np.clip(x/max(.65,d)*1.42,-.88,.88)
  if d>2:w=sosfilt(butter(1,16500/(1+.08*d),fs=S,output='sos'),w)
  group='debris' if k in ('stone','timber','split') else 'ui' if k in ('enter','reveal','dismiss','touch','cancel') else 'action'
  gain=g**.78/(1+.038*d)*(.54 if group=='debris' else 1.28 if group=='ui' else 1)
  for c,side in enumerate((-1,1)):
   j=round(S*(t+max(0,-pan*side)*.00055))
   if j>=len(tracks[group]):continue
   dst=tracks[group][j:j+len(w),c]
   dst+=w[:len(dst)]*gain*np.sqrt(.5+.5*side*pan)
 mix=sum(tracks.values())
 peak=np.max(abs(mix),axis=1)
 scale=.83*np.tanh(peak/.83)/np.maximum(peak,1e-12)
 scale[-min(len(scale),480):]*=np.linspace(1,0,min(len(scale),480))
 for name,buf in [('mix',mix),*tracks.items()]:
  if name!='mix' and not a.stems:continue
  path=a.out if name=='mix' else a.out.with_name(a.out.stem+'_'+name+'.wav')
  write(str(path),S,np.rint(32767*buf*scale[:,None]).clip(-32767,32767).astype('int16'))
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--events');p.add_argument('--duration',type=float);p.add_argument('--out',type=Path);p.add_argument('--stems',action='store_true');p.add_argument('--bank',type=Path)
 a=p.parse_args()
 if a.bank:
  a.bank.mkdir(exist_ok=True,parents=True)
  for variant in (1,2):save(a.bank/f'rumble_{variant}.wav',voice('rumble',variant))
  save(a.bank/'swipe_light.wav',voice('swipe',0))
  for k in keys:save(a.bank/(k+'.wav'),voice(k,4 if k=='swipe' else 0))
 if a.events and a.duration and a.out:render(a)
 elif not a.bank:p.error('provide --events --duration --out or --bank')
