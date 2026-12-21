import numpy as np,json,sys,struct
from pathlib import Path
from PIL import Image
F=Path(sys.argv[1])
def curves(s):
 j=json.loads((F.parent/'Samples'/('face_'+s+'.json')).read_text())
 return np.array(j['frames'])[:,[j['names'].index('ctrl_expressions_'+n) for n in ('eyeblinkl','eyeblinkr','mouthcornerpulll','mouthcornerpullr')]]
def write(a,t):
 ids,t=np.unique(t.flatten(),return_inverse=True)
 print(len(ids),len(t)//3)
 out.write(struct.pack('<II',len(ids),len(t)));out.write(a[ids].astype('<f4').tobytes());out.write(t.astype('<u4').tobytes())
def make(s,origin):
 global out
 j=json.loads((F/(s+'Head.json')).read_text());out=open(s+'Face.bin','wb');out.write(b'FC01')
 for name in ['idle','happy']:
  a=curves(name);out.write(struct.pack('<I',len(a)));out.write(a.astype('<f4').tobytes())
 v=np.array([r[:8] for r in j['vertices']]);v[:,:3]-=origin;v[:,[0,3]]*=-1
 t=np.array(j['triangles']);tris=lambda m:t[t[:,0]==m,1:]
 centers=[]
 for m in [3,4]:
  pts=v[tris(m).flatten(),:3];centers.append((pts.max(0)+pts.min(0))*.5)
 out.write(np.array(centers,dtype='<f4').tobytes())
 x,y,z=v[:,:3].T
 weights=np.array([[sum(w for k,w in r[-1] if name in j['bones'][k][0]) for name in ['EyelidUpperA','EyelidUpperB','EyelidLowerA','EyelidLowerB','LipCorner']] for r in j['vertices']])
 u,b,l,d,c=weights.T
 corner=np.average(np.abs(v[:,:3]),axis=0,weights=c**3)
 smile=np.exp(-(((abs(x)-corner[0])/1.65)**2+((z+corner[2])/1.65)**2+((y-corner[1])/2.6)**2))
 center=np.array(centers)[(x>0).astype(int)]
 dx,dy,dz=(v[:,:3]-center).T
 upper=np.minimum(1,1.5*u+.42*b);lower=np.minimum(1,1.5*l+.36*d)
 # Lower the overly arched resting aperture while preserving closed positions.
 if s=='Ada':
  offset=.067*lower-.049*upper
  v[:,2]+=offset
  dz+=offset
 # bring both margins to a shallow curve below the corneal apex
 target=-.27+.1*dx**2
 shift=upper*np.minimum(0,target-.095-dz)+lower*np.maximum(0,target+.09-dz)
 forward=(upper+lower)*np.maximum(0,np.sqrt(np.maximum(0,1.61**2-dx**2-(dz+shift)**2))-dy)*np.clip((dy-.8)*3,0,1)
 a=np.c_[v,shift,forward,smile,lower,upper,np.full(len(v),0xffffff)]
 skin=tris(0);skin=skin[z[skin].min(1)>-16.8]
 teeth=tris(1);teeth=teeth[(y[teeth].mean(1)>1.42)&(abs(x[teeth]).mean(1)<.83)]
 a[np.unique(teeth),-1]=0x948277
 iris=np.asarray(Image.open(F/(s+'_Iris.png')).convert('RGB').resize((256,256)))
 for low in [False,True]:
  if low:
   # cluster in spatial cells, retaining source UV islands
   fine=(y>-.4)&(((abs(abs(x)-3.2)<1.75)&(abs(z)<1.05))|((abs(x)<3.1)&(abs(z+corner[2])<1.3)))
   grid=np.round(v[:,:3]/np.where(fine,.31,1.14)[:,None])
   _,ids,rev=np.unique(np.c_[grid,fine,np.floor(v[:,6:8]*8)],axis=0,return_index=True,return_inverse=True)
   rev=rev.flatten()
   mid=np.array([np.bincount(rev,k)/np.bincount(rev) for k in v[:,:3].T]).T
   order=np.argsort(np.linalg.norm(v[:,:3]-mid[rev],axis=1))[::-1]
   ids[rev[order]]=order
   tr=ids[rev[skin]];tr=tr[(tr!=np.roll(tr,1,axis=1)).all(1)]
   write(a,tr)
  else:write(a,skin)
  aa=a.copy();tt=teeth if not low else teeth[:0]
  for ci,cen in enumerate(centers):
   n=16 if low else 28
   rings=[.001,.20,.24,.36,.55,.60,.64,.84,1.15,1.65,2.18] if low else [.001,.09,.19,.215,.23,.25,.29,.35,.42,.48,.54,.57,.60,.62,.65,.75,.9,1.05,1.25,1.5,1.8,2.2]
   rows=[];faces=[]
   for h,r in enumerate(rings):
    for i in range(n):
     angle=i*2*np.pi/n;X,Z=np.cos(angle),np.sin(angle)
     normal=np.array([np.sin(r/1.45)*X,np.cos(r/1.45),np.sin(r/1.45)*Z])
     rgb=[172,160,151] if r>.63 else ([40,28,22] if r>.57 else iris[int(128-207*r*Z),int(128+207*r*X)])
     if r<.22:rgb=[6,4,3]
     if h:
      q=len(aa)+len(rows);k=q+1 if i<n-1 else q+1-n
      faces.extend([[q-n,k,q],[q-n,k-n,k]])
     rows.append([*(cen+normal*1.435),*normal,.5+X*r*.7,.5-Z*r*.7,ci+1,0,0,0,0,int(rgb[0])*65536+int(rgb[1])*256+int(rgb[2])])
   aa=np.vstack((aa,rows));tt=np.vstack((tt,faces))
  write(aa,tt)
 out.close()
make('Ren',[-.0669,10.8823,182.7225]);make('Ada',[.0077,8.76875,162.3301])
