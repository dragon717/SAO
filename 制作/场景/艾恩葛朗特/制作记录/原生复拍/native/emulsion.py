"""Filter only Monte Carlo noise in scene-linear light. Use the matching library bundled with Blender."""
from pathlib import Path
import ctypes as c,os
import numpy as np
import cv2
from transport import DATA,addr
P=c.c_void_p;N=c.c_size_t;K=c.c_char_p;I=c.c_int;B=c.c_bool
class Grain:
    def __init__(self,width,height,device=5,memory=394):
        self.lib=c.CDLL(str(DATA.parent/'lib'/'libOpenImageDenoise.dylib'))
        def bind(name,result,*args):
            fn=getattr(self.lib,'oidn'+name)
            fn.argtypes=args;fn.restype=result
            setattr(self,name,fn)
        bind('NewDevice',P,I)
        bind('NewFilter',P,P,K)
        bind('GetDeviceError',I,P,c.POINTER(K))
        bind('SetDeviceInt',None,P,K,I)
        bind('CommitDevice',None,P)
        bind('NewBuffer',P,P,N)
        bind('WriteBuffer',None,P,N,N,P)
        bind('ReadBuffer',None,P,N,N,P)
        bind('SetFilterBool',None,P,K,B)
        bind('SetFilterInt',None,P,K,I)
        bind('SetFilterImage',None,P,K,P,I,N,N,N,N,N)
        bind('CommitFilter',None,P)
        bind('ExecuteFilter',None,P)
        bind('ReleaseFilter',None,P)
        bind('ReleaseBuffer',None,P)
        bind('ReleaseDevice',None,P)
        self.dev=self.NewDevice(device)
        self.check()
        if not self.dev:raise RuntimeError('No image filter device')
        if device==1:self.SetDeviceInt(self.dev,b'numThreads',4)
        self.CommitDevice(self.dev)
        self.check()
        self.effect=self.NewFilter(self.dev,b'RT')
        self.check()
        self.length=width*height*12
        self.base=self.NewBuffer(self.dev,self.length)
        self.out=self.NewBuffer(self.dev,self.length)
        self.check()
        for name,handle in [(b'color',self.base),(b'output',self.out)]:
            self.SetFilterImage(self.effect,name,handle,3,width,height,0,0,0)
        self.SetFilterBool(self.effect,b'hdr',True)
        self.SetFilterInt(self.effect,b'maxMemoryMB',memory)
        self.CommitFilter(self.effect)
        self.check()
    def check(self):
        msg=K()
        code=self.GetDeviceError(self.dev,c.byref(msg))
        if code:raise RuntimeError((code,msg.value.decode('utf-8','replace') if msg.value else 'Filter failure'))
    def apply(self,data,mix):
        rgb=np.ascontiguousarray(data[:,:,:3],np.float32)
        assert rgb.nbytes==self.length
        self.WriteBuffer(self.base,0,self.length,addr(rgb));self.check()
        self.ExecuteFilter(self.effect);self.check()
        clean=np.empty_like(rgb)
        self.ReadBuffer(self.out,0,self.length,addr(clean));self.check()
        if not np.all(np.isfinite(clean)):raise ValueError('Non-finite denoising result')
        # Reject bright stochastic outliers. Use a little of the original high-frequency
        # exposure to keep woven cloth and etched metal from becoming glassy.
        collar=.011+clean*.372
        detail=np.clip(rgb-clean,-collar,collar)
        data[:,:,:3]=np.maximum(clean+(1.-mix)*detail,0.)
    def close(self):
        self.ReleaseFilter(self.effect);self.ReleaseBuffer(self.base);self.ReleaseBuffer(self.out)
        self.ReleaseDevice(self.dev)
if __name__=='__main__':
    import time
    a=np.random.default_rng(722).random((504,896,4),dtype=np.float32)*.01+.116
    t=time.monotonic();g=Grain(896,504)
    print('RGB init',time.monotonic()-t)
    for i in range(3):
        t=time.monotonic()
        g.apply(a,.71)
        print('RT',time.monotonic()-t,a[:,:,0].mean(),a[:,:,0].std(),flush=True)
    g.close()
