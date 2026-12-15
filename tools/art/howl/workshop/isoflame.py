"""A mesh representation of calcifer.js's measured density field for Blender.
The running game uses the original scalar field and volume shader directly.
"""
import os,numpy as np
from skimage import measure
from pathlib import Path
out=Path(os.environ['HOME_STAGE'])
f=np.fromfile(out/'densityMap.bin',np.uint8).reshape((36,72,64)).astype('f4')/255.*.85-.4
lo=np.asarray([-1.25,-.26,-.83]);hi=np.asarray([1.25,2.23,.83])
verts,faces,_,_=measure.marching_cubes(f,level=.003,allow_degenerate=False)
pos=lo+verts[:,::-1]/(np.array([64,72,36])-1)*(hi-lo)
pos[:,1]=np.maximum(pos[:,1],-.04)
np.savez(out/'preview.npz',points=pos,faces=faces)
print('Preview volume surface',len(verts),len(faces))
