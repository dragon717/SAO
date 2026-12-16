"""Build sparse half-density caches. Requires OpenVDB (bundled with Blender).
Run orifices.py inside Blender first. Recompile plumes.cpp for your platform.
"""
import os,sys,json,time,ctypes as C
from pathlib import Path
import openvdb as vdb
import numpy as np
D=Path(os.environ['D'])
F=Path(__file__).resolve().parents[1]/'摄影棚'/'流体'
lib=C.CDLL(str(D/'plumes.dylib'))
lib.create.argtypes=[C.c_int]*3+[C.c_float]*4+[C.c_int];lib.create.restype=C.c_void_p
lib.frame.argtypes=[C.c_void_p,C.c_float,C.c_float,C.c_void_p,C.c_void_p];lib.frame.restype=None
lib.release.argtypes=[C.c_void_p];lib.release.restype=None
vents=np.array(json.load(open(D/'vents.json')),dtype=np.float32)
def bake(key):
 mode,shape,edge,start,warm,count,mult={
  'soot':(0,(176,92,108),.145,(-24.,-6.7,14.7),216,720,1),
  'steam':(3,(126,48,60),.031,(-3.648,-.744,-.779),0,36,3),
  'ash':(2,(94,72,47),.068,(-2.6,-2.44,0.),0,48,1),
  'fire':(1,(120,63,122),.0105,(-.63,-.33,0.),34,324,3)}[key]
 dest=F/(key+os.environ.get("CACHE_SUFFIX",""));dest.mkdir(exist_ok=True,parents=True)
 print('Start',key,shape,edge,dest,flush=True)
 air=lib.create(*shape,edge,*start,mode)
 field=np.zeros(shape,np.float32)
 clock=time.time()
 for f in range(-warm,count):
  for i in range(mult):
   lib.frame(air,(f+float(i)/mult)/24.,1./(24*mult),vents[f+216].ctypes.data,field.ctypes.data)
  if f<0:
   if (-f)%24==0:print('warm',f,field.max(),round(time.time()-clock,1),flush=True)
   continue
  if f%24==0:
   assert np.isfinite(field).all()
   print(key,f,round(time.time()-clock,1),np.count_nonzero(field),field.max(),np.sum(field),flush=True)
   np.save(D/(key+'%04d.npy'%f),field)
  vol=vdb.FloatGrid()
  vol.name='density'
  vol.gridClass=vdb.GridClass.FOG_VOLUME
  vol.saveFloatAsHalf=True
  vol.transform=vdb.createLinearTransform(voxelSize=edge)
  vol.copyFromArray(field)
  # Each file contains only fog density. The transform origin lives on
  # the Blender volume so caches can be edited and substituted directly.
  vdb.write(str(dest/f'{key}_{f+1:04d}.vdb'),vol)
 lib.release(air)
 print('done',key,round(time.time()-clock,1),flush=True)
for key in sys.argv[1:]:bake(key)
