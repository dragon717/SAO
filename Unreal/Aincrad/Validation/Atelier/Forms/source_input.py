from topology import boundary
from pathlib import Path
import numpy as np
source=np.load('geom/skin-0.npz')
v,f,ma=source['xyz'],source['vid'],source['mat']
import struct
n=Path("neutral")
assert len(boundary(f[ma==11]))==1
loop=max(boundary(f[ma==0]),key=len)
neck=boundary(f[ma==11])[0]
headneck=min(boundary(f[ma==0]),key=len)
assert np.max(np.min(np.linalg.norm(v[neck,None,:]-v[headneck[None,:],:],axis=2),axis=1))<.0001
frames=np.load('geom/joints.npy')
morph=np.load('geom/morph.npy')
with (n/'raw.bin').open('wb') as out:
 out.write(struct.pack('6I',len(v),len(f),len(loop),len(neck),len(frames),len(morph)))
 for a,typ in [(v,'f'),(f,'I'),(ma,'I'),(loop,'I'),(neck,'I'),(frames[:,:3,3],'f'),(morph,'f')]:
  out.write(np.ascontiguousarray(a,dtype=typ).tobytes())
print("input",len(v),len(f),len(loop),len(neck),len(frames),len(morph))
