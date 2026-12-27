import numpy as np,json,sys,struct
from scipy.interpolate import LinearNDInterpolator as interp,CubicSpline
from pathlib import Path
from PIL import Image,ImageDraw
F=Path(sys.argv[1])
def head(name):
 global P,T,B,center,R,N,ada
 ada=name=='Ada'
 # Fit the remaining reference surface without overriding the smith's styling.
 d=json.load(open(F/'AdaHead.json'))
 P=(np.array([v[:3] for v in d['vertices']])-[.0077,8.76875,162.3301])*[-1,1,1]
 T=np.array([t[1:] for t in d['triangles'] if t[0] in (0,3,4)])
 Q=P[np.unique(T)];Q=Q[Q[:,2]>-6]
 center=np.array([0,-7 if ada else -8,1.4])
 q=Q-center
 X,Y,Z=q.T
 m=~((abs(X)>(7 if ada else 8.35)) & (Z<1.7) & (Y>-5)&(Y<2))
 q=q[m];r=np.linalg.norm(q,axis=1)
 a=np.arctan2(q[:,0],q[:,1]);b=np.arccos(q[:,2]/r)
 R=interp(np.c_[np.r_[a-6.283,a,a+6.283],np.tile(b,3)],np.tile(r,3),fill_value=9)
 B=interp(Q[Q[:,1]>-3][:,[0,2]],Q[Q[:,1]>-3,1])
 N=np.array([v[3:6] for v in d['vertices']])*[-1,1,1]
def norm(x):return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),1e-9)
sin,cos,pi=np.sin,np.cos,np.pi
def line(a):
 a=(a+pi)%(2*pi)-pi
 return np.interp(abs(a)*180/pi,[0,12,26,38,46,54,62,68,73,78,86,96,108,120,145,180],[.99,.95,.99,1.06,1.2,1.26,1.36,1.63,1.8,1.75,1.57,1.5,1.62,1.99,2.19,2.27])+ .029*sin(7*a)+.013*sin(19*a)+.008*sin(38*a)-(.103*np.exp(-((abs(a)-.66)/.33)**2) if smith else 0)
def point(a,b,h):
 n=np.stack([sin(a)*sin(b),cos(a)*sin(b),cos(b)],-1)
 return center+n*(R(a,b)+h)[...,None],n
def volume(a,b):
 return (.51+1.13*np.maximum(cos(b),0)+.49*np.maximum(cos(a),0)*sin(b))*(.4 if smith else (1 if ada else .96))
def grid(q,n,col,kind=0):
 global V,I
 l,w=q.shape[:2];o=len(V)
 uv=np.stack([np.cumsum(np.linalg.norm(np.diff(q,axis=k,prepend=np.take(q,[0],axis=k)),axis=-1),axis=k) for k in [1,0]],-1)
 if not kind:uv[:,:,0]*=min(1.,7.5/max(.001,uv[:,:,0].max()))
 if kind:
  uv[:,:,0]=kind+np.linspace(0,12.5,w)
  if kind==37.5:uv[:,:,1]=np.linspace(75,0,l)[:,None]
  else:uv[:,:,1]=uv[:,:,1].mean(axis=1,keepdims=True)+(.0013*o)%12
 V.extend(np.concatenate([q,n,uv,np.broadcast_to(col,q.shape)],-1).reshape(-1,11))
 j=np.arange(l*w).reshape(l,w)[:-1,:-1].ravel()+o
 I.extend(np.vstack([np.stack([j,j+1,j+w],1),np.stack([j+w,j+1,j+w+1],1)]))
def lock(q,n,width,col,w=3,lift=.25,kind=0):
 u=norm(np.cross(np.gradient(q,axis=0),n));t=np.linspace(-1,1,w)[None,:,None]
 grid(q[:,None]+(u[:,None]*t+n[:,None]*(1-t*t)*lift)*np.asarray(width).reshape(-1,1,1),norm(n[:,None]+u[:,None]*t*.106),col*(1-.072*t*t+.019*t),kind or (12.5 if w==3 else 0))
def flow(a,b,h,t):
 edge=np.clip((1-b/line(a))*8,0,1)
 base=volume(a,b)*edge-.115
 w=np.clip((t-.16)*4,0,1)
 return (1-w)*(base+(.2+.1*sin(a*25+t*4))*np.minimum(1,edge*3)-.16*(1-t)**23)+w*h
def make(detail):
 global V,I
 V=[];I=[];rng=np.random.default_rng(492);U=rng.uniform
 hair=np.array([40,33,30] if ada else ([48,40,35] if smith else [59,45,37]))
 a,t=np.meshgrid(np.linspace(-pi,pi,91 if detail else 55),np.linspace(0,1,20 if detail else 12))
 b=.003+(line(a)-.003)*t
 q,n=point(a,b,volume(a,b)*np.minimum(1,(1-t)*8)-(.115 if detail or not smith else -.074))
 grid(q+n*(.095*np.exp(-((abs(a)-1.39)/.24)**2)*t**7)[...,None],n,hair*.85,37.5)
 for j in range(2 if detail else 1):
  count=((69 if smith else 105) if detail else (31 if smith else 52)) if j==0 else (61 if smith else 125)
  for k in range(count):
   x=(k+U(-.3,.3))*2*pi/count-pi
   t=np.linspace(0,1, (15 if not j else 10) if detail else 9)
   side=1 if x>(.08 if ada else -.47) else -1
   front=abs(x)<1.18
   if front:
    a=x+side*((.39 if ada else .85)*sin(t*pi*.78)+t**2*(1.95-abs(x)))+.054*sin(7*t+x*13)
    b=line(x)*(1-t)+t*(.75+.44*abs(x))-(.65 if ada else .51)*sin(pi*t)*(1-.48*abs(x))
   else:
    a=x+side*(pi-abs(x))*t*(.66 if ada else .39)
    b=line(x)*(1-t)+t*(1.24 if ada else .46)+.06*sin(6*t+x*11)
   b-=.004
   b+=.025*sin(9*t+x*19)+U(-.04,.04)
   if ada:b+=.056*sin(10*t+4*x)*sin(t*pi)
   h=volume(a,b)*np.minimum(1,t*9)+(.26 if j else .035)+U(.03,.17 if smith else .46)*sin(t*pi)-.63*t**7
   h=flow(a,b,h,t)
   if not front:h-=.26*(1-t)**15
   if smith:h=np.minimum(h,volume(a,b)+(.11 if detail else .148))
   q,n=point(a,b,h)
   width=(U(.032,.094) if j else U(.19,.48))*np.maximum(.001,sin(pi*t))**.54
   lock(q,n,width,hair*U(.85,1.23),2 if j else 3)
 for k in range((33 if smith else 67) if detail else (9 if smith else 17)):
  x=(k+U(.1,.9))/((33 if smith else 67) if detail else (9 if smith else 17))*2-1
  t=np.linspace(0,1,17 if detail else 11)
  u=1.07*x
  angle=(pi/2-line(u)+.009)+t*(3.41 if ada else 2.58)
  lat=np.arcsin(sin(u)*sin(line(u)))+sin(pi*t)*(.077*sin(x*8+t*6)+(.055*np.sign(x) if ada else .31))
  if ada:lat=lat*(1-.5*t**3)
  a=np.arctan2(sin(lat),cos(lat)*cos(angle))
  b=np.arccos(cos(lat)*sin(angle))
  h=volume(a,b)*np.minimum(1,t*9+.03)+U(.04,.13 if smith else .39)+.13*sin(7*t+x*3)-.43*(1-t)**16-.55*t**10
  h=flow(a,b,h,t)
  if smith:h=np.minimum(h,volume(a,b)+(.11 if detail else .148))
  q,n=point(a,b,h)
  lock(q,n,U(.19,.54)*np.maximum(.03,sin(pi*t))**.38,hair*U(.82,1.24))
 if not ada and not smith:
  for k in range(41 if detail else 10):
   t=np.linspace(0,1,15 if detail else 8)
   start=U(-.59,.27)
   end=U(.14,.92)
   a=start+(end-start)*(.5-.5*cos(t*pi))
   b=.57+.036*sin(6*t+start*15)+t*(line(end)-.57+U(-.12,.18))
   h=volume(a,b)+.3+.34*sin(t*pi)+U(-.14,.15)-1.39*t**5
   q,n=point(a,b,h)
   lock(q,n,U(.012,.112)*np.maximum(.02,sin(pi*t))**.7,hair*U(.78,1.28))
 # Fine follicles extend past the underlayer; varied insertion angles break the contour.
 for k in range((493 if smith else 727) if detail else 38):
  x=U(-1.48,1.48) if k%6 else U(-pi,pi)
  t=np.linspace(0,1,6 if detail else 3)
  side=np.sign(x-(.05 if ada else -.47))
  a=x+side*U(.036,.146)*t+.014*sin(pi*t)*sin(k)
  b=line(x)+U(-.026,.086)+.022*sin(25*x)-U(.15,.37)*t
  h=volume(a,b)*np.clip((1-b/line(a))*8,0,1)+.038+.125*sin(pi*t)-.105*t**5
  q,n=point(a,b,h)
  lock(q,n,U(.012,.038)*(.02+sin(pi*t)**.64),hair*U(.89,1.62),2,.08,81.25)
 for side in [-1,1]:
  for k in range((157 if smith else 189) if detail else 14):
   t=np.linspace(0,1,5 if detail else 4)
   start=U(-.02,.91) if detail else (k%7)*.128
   u=start+t*min(1.04-start,U(.067,.232) if detail else .25)
   x=side*((1.08+u*4.88)*(.91 if ada else 1))
   depth=U(-1,1) if detail else (.28 if k<7 else -.28)
   z=(1.58 if ada else 1.63)+.49*sin(u*3.04)+.033*sin(u*13+side)-.34*u**4
   z+=((.35 if ada else .43)*depth+.47*(t-.42)*(1-1.6*u))*np.maximum(.08,1-u)**.43
   y=B(x,z)+U(.045,.089)+.038*sin(pi*t)
   q=np.stack([x,y,z],1)
   lock(q,np.tile([0,1,0],(len(t),1)),((.011+.021*(1-abs(depth))) if detail else .165)*(.12+sin(pi*t)**.6),hair*U(.69,1.25),2,.05,62.5)
  if smith:
   for k in range(31 if detail else 9):
    t=np.linspace(0,1,5)
    a=side*(U(1.15,1.29)-.050*t)
    b=1.56+t*U(.36,.64)
    q,n=point(a,b,.25+.09*sin(t*pi))
    lock(q,n,U(.09,.178)*(.02+sin(pi*t)**.52),hair*U(.72,1.16),2)
  for k in range(36 if detail else 6):
   t=np.linspace(0,1,5 if detail else 3)
   a=side*(U(1.14,1.33)+.045*t+.023*sin(4*t+k))
   b=1.47+t*U(.29,.56 if not ada else .4)
   q,n=point(a,b,.09+.25*(1-t))
   lock(q,n,U(.02,.09)*(.02+sin(pi*t)**.4),hair*U(.68,1.24),2)
 if smith:beard(hair,U,detail)
 if ada:bun(hair,U,detail)
 v=np.array(V);f=np.array(I);assert np.isfinite(v).all()
 a,b,c=v[f,:3].transpose(1,0,2)
 m=(np.cross(b-a,c-a)*v[f[:,0],3:6]).sum(1)<0
 f[m]=f[m,::-1]
 print(len(v),len(f))
 return v,f
def beard(hair,U,detail):
 from scipy.ndimage import maximum_filter,gaussian_filter
 from scipy.interpolate import RegularGridInterpolator
 q=P[np.unique(T)]-[0,-6,0]
 x,y,z=q.T
 a=np.arctan2(x,y);r=np.hypot(x,y)
 m=(z<-.56)&(z>-14.6)&(abs(a)<1.65)
 data=np.zeros((101,101))
 np.maximum.at(data,(((a[m]+1.65)*30).astype(int),((-z[m])*6.8).astype(int)),r[m])
 data=gaussian_filter(maximum_filter(data,3 if detail else 5),.84)
 fun=RegularGridInterpolator((np.arange(101),np.arange(101)),data,bounds_error=False,fill_value=4)
 def skin(a,z,h):
  rad=fun(np.stack([(a+1.65)*30-.5,-z*6.8-.5],-1))+h
  n=np.stack([sin(a),cos(a),z*0],-1)
  return n*rad[...,None]+np.stack([a*0,a*0-6,z],-1),n
 def bounds(a):
  a=abs(a)
  return np.interp(a,[0,.16,.31,.47,.8,1.05,1.27,1.45],[-9.65,-10.25,-9.4,-8.2,-6.9,-4.4,-1.35,-1.2]),-13.51+3.5*a**1.5
 a,t=np.meshgrid(np.linspace(-1.48,1.48,63 if detail else 32),np.linspace(0,1,11 if detail else 6))
 top,bot=bounds(a)
 q,n=skin(a,top+(bot-top)*t,(.19 if detail else .33)+.37*sin(pi*t))
 grid(q,n,hair*.89)
 for k in range(795 if detail else 133):
  t=np.linspace(0,1,5 if detail else 3)
  u=U(-1.48,1.48)
  a=u-np.sign(u)*U(0,.08)*t+.012*sin(t*pi)
  top,bot=bounds(u)
  z=U(bot+.3,top+1.1)-t*U(.56,1.31)
  h=.15+.42*np.clip(sin(pi*(z-top)/(bot-top)),0,1)+.15*sin(t*pi)
  q,n=skin(a,z,h)
  lock(q,n,U(.025,.117)*(.03+sin(pi*t)**.5),hair*U(.66,1.52),2)
 for k in range(154 if detail else 24):
  t=np.linspace(0,1,5 if detail else 3)
  u=U(-.36,.36)
  a=u+.025*sin(t*pi+k)-np.sign(u)*t*.032
  z=U(-10.25,-8.96-.87*sin(u*6)**2)-t*U(.56,1.24)
  q,n=skin(a,z,.09+.22*sin(pi*t))
  lock(q,n,U(.026,.084)*(.07+sin(pi*t)**.64),hair*U(.81,1.48),2)
 for side in [-1,1]:
  for k in range(123 if detail else 61):
   t=np.linspace(0,1,5 if detail else 3)
   u=U(.001,.388)
   a=side*(u+t*U(.015,.123))
   z=-6.03-1.15*u+U(-.28,.43)-t*(.95+2.65*u)
   q,n=skin(a,z,.07+.27*sin(t*pi))
   lock(q,n,(U(.046,.138) if detail else .153)*(.05+sin(pi*t)**.55),hair*U(.64,1.3),2)
def bun(hair,U,detail):
 c=np.array([0,-17.4,-1.2])
 for k in range(15 if detail else 8):
  a,t=np.meshgrid(np.linspace(-1,1,6 if detail else 4),np.linspace(0,1,17 if detail else 10))
  u=2*pi*(k+.57*a)/(15 if detail else 8)+t*3.32
  b=t*pi
  n=np.stack([sin(u)*sin(b),cos(b),cos(u)*sin(b)],-1)
  q=c+n*([4.12,3.25,3.65]+(.26*(1-a*a)+.13*sin(u*4))[...,None])
  tangent=norm(np.gradient(q,axis=1))
  grid(q,norm(n+.32*tangent*a[...,None]),hair*U(.8,1.15)*(1-.23*a*a)[...,None])
 a,t=np.meshgrid(np.linspace(0,2*pi,39),np.linspace(-1,1,5))
 n=np.stack([sin(a),a*0,cos(a)],-1)
 grid(c+n*[4.56,0,4.09]+np.stack([a*0,t*.58+.23*sin(a),a*0],-1),n,np.array([70,88,77])*(1+.17*cos(t*6))[...,None])
def preview(v,f,name):
 import ctypes as ct
 draw=ct.CDLL('./render.so').draw
 w=1280;result=Image.new('RGB',(w*2,w*2))
 for i,a in enumerate([0,.87,1.68,2.94]):
  p=np.vstack([P,v[:,:3]])-center
  n=np.vstack([N,v[:,3:6]])
  color=np.vstack([np.tile([195,148,120],(len(P),1)),v[:,8:]])
  frame=np.array([[cos(a),-sin(a),0],[0,0,-1],[sin(a),cos(a),0]])
  q=p@frame.T;q[:,:2]=q[:,:2]*w/30+w/2
  bright=.54+.64*np.maximum(0,(n@frame.T)@[-.38,-.68,.6])
  q=np.ascontiguousarray(np.c_[q,color*bright[:,None],np.vstack([np.zeros((len(P),2)),v[:,6:8]*.01])],dtype='d')
  faces=np.ascontiguousarray(np.vstack([T,f+len(P)]),dtype='i')
  img=np.full((w,w,3),201,'uint8');z=np.full((w,w),-100,'f')
  ptr=lambda x:ct.c_void_p(x.ctypes.data)
  draw(ptr(q),ptr(faces),len(faces),ptr(img),w,ptr(z))
  result.paste(Image.fromarray(img),(i%2*w,i//2*w))
 result=result.resize((1280,1280),Image.LANCZOS)
 result.save(name+'.png');result.resize((720,720)).save(name+'s.png')
for name in ['Ada','Smith']:
 smith=name=="Smith"
 head(name)
 with open(name+'Hair.bin','wb') as out:
  out.write(b'HR01')
  for detail in [True,False]:
   v,f=make(detail)
   if "--preview" in sys.argv:preview(v,f,name+('' if detail else 'Low'))
   v[:,:3]*=.01;v[:,6:8]*=.01
   rgb=np.clip(v[:,8:],0,255).astype('u4')@[65536,256,1]
   out.write(struct.pack('<II',len(v),f.size))
   out.write(np.c_[v[:,:8].astype('f'),rgb.astype('u4').view('f')].tobytes())
   out.write(f.astype('<u4').tobytes())
