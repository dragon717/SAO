"""Preintegrate sun and diffuse illumination for Godot on the same OpenVDB volume as the film."""
from pathlib import Path
import os,sys,json
import numpy as np
from scipy.ndimage import shift
root=Path(os.environ.get("AINCRAD_WORK","build/sky100"))
def create(manifest):
    a=np.memmap(root/'library/water.u8',np.uint8,mode='r',shape=(200,768,768))
    d=a.reshape(100,2,256,3,256,3).mean(axis=(1,3,5),dtype=np.float32)/255.
    del a
    detail=np.memmap(root/'library/billow.u8',np.uint8,mode='r',shape=(128,128,128,4))
    octaves=detail.reshape(64,2,64,2,64,2,4).mean((1,3,5))
    np.uint8(np.clip(octaves+.5,0.,255.)).tofile(root/'game/curl.rgba')
    # The dry wake at the foot of the steel city is shared by the film and the game.
    def ease(lo,hi,x):
        t=np.clip((x-lo)/(hi-lo),0.,1.);return t*t*(3.-2.*t)
    z,y,x=np.ogrid[-103.75:145.:2.5,-478.125:480.:3.75,-478.125:480.:3.75]
    q=x-.229*(z+35.)+.071*(y+37.)
    axis=q+2.71*np.sin(y*.046)+1.76*np.cos(.111*z)-4.53
    fade=(1.-ease(5.1,36.,abs(axis)))*(1.-ease(-21.,4.1,z+.21*q))
    d*=1.-.921*fade*ease(-132.,-78.,y)*(1.-ease(-21.,15.,y))
    sun=np.array(json.loads(manifest.read_text())['sun'])
    sun/=np.linalg.norm(sun)
    voxel=np.array([3.75,3.75,2.5])
    tau=np.zeros_like(d)
    zenith=np.zeros_like(d)
    height=1.21;ds=2.5
    for i in range(15):
        ray=shift(d,-(sun*height/voxel)[::-1],order=1,prefilter=False)
        tau+=min(ds,8.9)*np.maximum(ray-.031,0.)
        zenith+=min(ds,10.)*shift(d,(-height/voxel[2],0,0),order=0,prefilter=False)
        height+=ds;ds*=1.181
    z,y,x=np.ogrid[-103.75:145.:2.5,-478.125:480.:3.75,-478.125:480.:3.75]
    t=np.maximum(0.,-(x*sun[0]+y*sun[1])/np.dot(sun[:2],sun[:2]))
    r=np.hypot(x+t*sun[0],y+t*sun[1])
    h=z+t*sun[2]
    radius=np.minimum(50.+h*.98,50.-.37*h)
    shadow=1.-.82*np.clip((radius+1.-r)/(5.3+t*.023),0.,1.)*np.clip((h+43.)/17.,0,1)*np.clip((114.-h)/9.,0.,1.)
    packed=np.zeros((*d.shape,4),np.uint8)
    for j,col in enumerate((d,shadow*2.**(-tau*.361),(.55+.45*shadow)*2.**(-tau*.072),2.**(-zenith*.137))):
        # Preserve optical thickness at a 3.75 m voxel spacing in this scale model.
        packed[...,j]=np.uint8(np.clip(255.*col+.5,0.,255.))
    packed[d<.0015]=[0,255,255,255]
    packed.tofile(root/'game/sky.rgba')
    print('Cloud field',packed.shape,'density',int(np.count_nonzero(packed[...,0])))
if __name__=='__main__':create(Path(sys.argv[1])/'lights.json')
