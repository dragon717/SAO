"""Offline finishing of the camera negative, using Blender's bundled OIDN.
The footage is already AgX display referred. No double tonemapping.
"""
import os,sys,ctypes as c,time
from pathlib import Path
import numpy as np,cv2 as cv
cv.setNumThreads(3)
class Negative:
 def __init__(self,h,w,threads=5):
  self.h=h;self.w=w
  self.src=np.zeros((h,w,3),np.float32);self.dst=np.empty_like(self.src)
  lib=c.CDLL(os.environ.get('OIDN_LIB','/Applications/Blender.app/Contents/Resources/lib/libOpenImageDenoise.dylib'))
  self.lib=lib
  P,I,T,C,Z,B=c.c_void_p,c.c_int,c.c_char_p,c.c_char_p,c.c_size_t,c.c_bool
  for name,out,args in [('NewDevice',P,[I]),('SetDeviceInt',None,[P,T,I]),('CommitDevice',None,[P]),('NewFilter',P,[P,T]),('SetFilterBool',None,[P,T,B]),('SetFilterInt',None,[P,T,I]),('SetSharedFilterImage',None,[P,T,P,I,Z,Z,Z,Z,Z]),('CommitFilter',None,[P]),('ExecuteFilter',None,[P]),('GetDeviceError',I,[P,c.POINTER(C)]),('ReleaseFilter',None,[P]),('ReleaseDevice',None,[P])]:
   fn=getattr(lib,'oidn'+name);fn.restype=out;fn.argtypes=args;setattr(self,name,fn)
  self.device=self.NewDevice(1)
  if not self.device:raise RuntimeError("Open Image Denoise unavailable")
  self.SetDeviceInt(self.device,b'numThreads',threads)
  self.CommitDevice(self.device);self.check()
  self.stage=self.NewFilter(self.device,b'RT')
  for key,p in [(b'color',self.src),(b'output',self.dst)]:
   self.SetSharedFilterImage(self.stage,key,p.ctypes.data,3,w,h,0,0,0)
  self.SetFilterBool(self.stage,b'srgb',True)
  self.SetFilterBool(self.stage,b'hdr',False)
  self.SetFilterInt(self.stage,b'maxMemoryMB',440)
  self.CommitFilter(self.stage);self.check()
 def check(self):
  x=c.c_char_p();n=self.GetDeviceError(self.device,c.byref(x))
  if n:raise RuntimeError(str(x.value))
 def develop(self,img):
  np.multiply(img[:,:,::-1],1./255.,out=self.src,casting='unsafe')
  self.ExecuteFilter(self.stage);self.check()
  return np.clip(self.dst[:,:,::-1]*255.,0,255).astype('uint8')
 def close(self):
  self.ReleaseFilter(self.stage);self.ReleaseDevice(self.device)
if __name__=='__main__':
 a=None
 for p in sys.argv[1:]:
  im=cv.imread(p);t=time.time()
  if not a:a=Negative(*im.shape[:2])
  out=a.develop(im)
  print('Processed',p,time.time()-t,im.shape,flush=True)
  cv.imwrite(str(Path(p).with_suffix('.d.jpg')),out,[1,99])
  cv.imwrite(str(Path(p).with_suffix('.s.jpg')),cv.resize(out,(1280,536),interpolation=cv.INTER_AREA),[1,94])
 if a:a.close()
