"""Print a 2.388:1 frame in a 3840 x 2160 UHD container. No resampling in time.
Use after the AgX OIDN workprint, before the editorial conform.
"""
from pathlib import Path
import cv2 as cv, numpy as np,sys,os,time,subprocess
cv.setNumThreads(3)
class Lens:
 def __init__(self,w,h):
  self.w=w;self.h=h
  x=np.linspace(-1,1,w,dtype='f')[None,:]
  y=np.linspace(-1,1,h,dtype='f')[:,None]
  r=x*x+.53*y*y
  self.vignette=(1.-.086*r-.047*r*r)[:,:,None]
  xx=np.arange(w,dtype='f')[None,:];yy=np.arange(h,dtype='f')[:,None]
  self.map=[]
  for a in (-.000275,0.,.00026):
   f=1.-.00283+.00124*r+.00018*r*r+a*r
   self.map.append(cv.convertMaps((xx-.5*w)*f+.5*w,(yy-.5*h)*f+.5*h,cv.CV_16SC2))
  self.squeeze=(.062,.062,.062)
  q=np.arange(256,dtype='f')/255.
  self.light=np.clip((q-.644)*2.82,0.,1.)**1.8
  self.grain=(1.-np.abs(q-.385)**1.3)*1.29
  self.lut=np.clip((q-.031)*1.052+.036-.023*q**4,0,1)*255.
 def show(self,frame,number,strength=1.):
  # Three focal planes at subpixel spacing, then a very mild barrel.
  b,g,r=cv.split(frame)
  col=cv.merge([cv.remap(a,mp[0],mp[1],cv.INTER_LINEAR,borderMode=cv.BORDER_REFLECT_101)for a,mp in zip((b,g,r),self.map)])
  luma=cv.cvtColor(col,cv.COLOR_BGR2GRAY)
  hot=cv.LUT(luma,self.light)
  low=cv.resize(hot,(self.w//4,self.h//4),interpolation=cv.INTER_AREA)
  n=cv.GaussianBlur(low,(0,0),self.w*.00131)
  b=cv.GaussianBlur(cv.resize(low,None,fx=.25,fy=.25,interpolation=cv.INTER_AREA),(0,0),self.w*.00087)
  glow=cv.resize(n,(self.w,self.h))[:,:,None]*np.float32([3.91,7.14,13.53])+cv.resize(b,(self.w,self.h))[:,:,None]*np.float32([3.4,4.9,8.8])
  shadow=(1.-luma.astype(np.float32)/255.)**2
  negative=cv.LUT(col,self.lut).astype(np.float32)
  # Lift the blue toe a little; highlights stay within the print shoulder.
  negative+=shadow[:,:,None]*np.float32([2.92,1.72,.67])
  negative*=self.vignette
  negative+=glow
  rand=np.random.default_rng(number+56690)
  grain=rand.standard_normal((self.h,self.w),dtype='f')
  grain=grain*.82+cv.GaussianBlur(grain,(3,3),.78)*.52
  grain*=cv.LUT(luma,self.grain)*strength
  negative+=grain[:,:,None]
  return np.uint8(np.clip(negative+.5,0.,255.))
def printclip(path,start,end,dest,width=3840,offset=0):
 first=cv.imread(str(path/('%04d.jpg'%start)))
 h,w=first.shape[:2];height=2*round(h*width/w/2)
 assert width<=w
 lens=Lens(width,height)
 command=['ffmpeg','-loglevel','error','-y','-nostdin','-f','rawvideo','-framerate','24','-pix_fmt','bgr24','-video_size',f'{width}x{height}','-i','-','-an','-vf','scale=out_color_matrix=bt709:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_int,format=yuv420p,setsar=1','-color_primaries','bt709','-colorspace','bt709','-color_trc','bt709','-c:v','libx264','-threads','4','-preset','veryfast','-crf','13','-movflags','+faststart',str(dest)]
 child=subprocess.Popen(command,stdin=subprocess.PIPE)
 for n in range(start,end+1):
  p=path/('%04d.jpg'%n);x=cv.imread(str(p));assert x is not None and x.shape==first.shape
  if w!=width:x=cv.resize(x,(width,height),interpolation=cv.INTER_AREA)
  printframe=lens.show(x,n+offset)
  child.stdin.write(printframe.tobytes())
  if n%24==0:print(n,flush=True)
 child.stdin.close()
 if child.wait():raise RuntimeError('encoding failed')
if __name__=='__main__':
 printclip(Path(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),Path(sys.argv[4]),int(sys.argv[5]))

