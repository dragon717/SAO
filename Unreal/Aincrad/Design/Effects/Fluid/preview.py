from PIL import Image
import numpy as np
for name in ['flame','burst']:
 a=np.fromfile(name+'.raw',np.uint8).reshape(4096,4096,4)
 Image.fromarray(a).save(name+'.png',compress_level=3)
 assert np.array_equal(a,np.asarray(Image.open(name+'.png')))
 data=a.reshape(64,64,64,64,4).transpose(0,2,1,3,4)
 print(name,data[...,0].sum((1,2,3))//255)
 def render(d):
  r,g,b,s=np.moveaxis(d.astype('f')/255,-1,0)
  k=.115*g+.055*r
  T=np.exp(-np.cumsum(k,axis=1))
  color=np.stack([r*1.1,r*(.035+.5*b**2),r*(.004+.145*b**4)],-1)*.26
  color+=((.012+.085*s)*g*.115)[...,None]
  rgb=(color*T[...,None]).sum(1)+T[:,-1,:,None]*np.array([.21,.235,.26])
  return (255*np.sqrt(1-np.exp(-rgb)))[::-1].astype('uint8')
 tiles=[]
 for i in ([0,8,16,24,32,40,48,56] if name=='flame' else [0,4,8,12,18,26,38,52]):
  d=data[i];tiles.append(np.vstack([render(d),render(d.transpose(0,2,1,3)),render(d.transpose(1,0,2,3))]))
 Image.fromarray(np.hstack(tiles)).resize((1024,384),Image.BICUBIC).save(name+'-views.png')
 r=data[...,0].astype('f')
 delta=np.mean(abs(r-np.roll(r,1,0)),axis=(1,2,3))
 print(name,'seam,median,max',delta[0],np.median(delta),delta.max())
 for axis in (1,2,3):
  for edge in (0,63):
   assert not data.take(edge,axis=axis)[...,:3].any()
 for i in (0,12,22,32,63):
  pts=np.array(np.where(r[i]>12))
  if pts.size:print(i,'zyx',pts.min(1),pts.max(1))
