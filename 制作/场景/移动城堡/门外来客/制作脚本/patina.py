"""Generate a scalar enamel and oil abrasion map in disc coordinates."""
import cv2,numpy as np,math,os
from pathlib import Path
from math import pi,sin,cos,tau
r=np.random.default_rng(247)
N=2304;scale=N/.6
cv2.setNumThreads(2)
def cloud(n):
 return cv2.resize(r.normal(size=(n,n)).astype('f'),(N,N),interpolation=cv2.INTER_CUBIC)
a=np.arange(N,dtype='f')/scale-.30
x,y=a[None,:],-a[:,None]
rad=np.hypot(x,y);angle=np.arctan2(y,x)
grit=cloud(10)*.13+cloud(40)*.10+cloud(121)*.08+cloud(345)*.105+cloud(N)*.093
fine=cloud(607)*.34+cloud(N)*.50
edge=np.minimum.reduce([abs(rad-.162),abs(rad-.045),abs(rad-.191),abs(rad-.224),abs(rad-.244)])
corn=np.where((rad<.166)&(rad>.037),np.minimum(abs(x-y),abs(x+y))*.707,1.)
edge=np.minimum(edge,corn)
age=np.clip(.19+grit*.71+.41*np.exp(-edge*115)+.085*np.sin(rad*2900)*(rad>.162),0.,1.)
crack=np.zeros_like(age,dtype=np.uint8)
for j in range(1730):
 f=r.uniform(0,tau);l=r.uniform(.037,.266);sw=r.choice([.042,.062,.143,.286,.572])
 px,py=l*cos(f),l*sin(f)
 d=r.uniform(0,tau)
 if j<48:
  l=r.uniform(.154,.165);px,py=l*cos(f),l*sin(f);d=f+pi
 length=r.exponential(.0073)+.001 if j>=48 else r.uniform(.008,.044)
 strength=int(r.uniform(70,229))
 path=[]
 for i in range(11):
  path.append((round(N*(.5+px/.6)),round(N*(.5-py/.6))))
  d+=r.normal()*(.45 if j<48 else .06)
  px+=cos(d)*length/10;py+=sin(d)*length/10
 if j%3:cv2.polylines(crack,[np.int32(path)],False,strength,1 if j%21 else 2,cv2.LINE_AA)
 else:cv2.ellipse(crack,(N//2,N//2),(int(l*scale),)*2,0,math.degrees(f),math.degrees(f+sw),strength,1,cv2.LINE_AA)
for j in range(7100):
 px,py=r.integers(0,N,2);radius=round(r.exponential(1.08)+.36)
 cv2.circle(crack,(px,py),radius,int(r.uniform(70,240)),-1,cv2.LINE_AA)
damage=np.clip((age+.083*fine-.502)*5.,0,1)
wear=crack.astype('f')/255
surface=np.clip(.07+.455*age+.041*fine+.54*wear+.355*damage,0.,1.)
path=Path(os.environ['F'])/'制作脚本'/'rotor.png'
cv2.imwrite(str(path),np.uint8(surface*255))
