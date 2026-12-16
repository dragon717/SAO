"""Grade the native linear castle passes. No painted backdrop or optical frame interpolation.
Metal is used solely for 3D light transport through the Blender volume collection.
"""
import sys,os,ctypes as C,time,argparse,json,subprocess
from pathlib import Path
import cv2
import numpy as np
DIR=Path(__file__).parent.resolve()
DATA=Path(os.environ.get('BLENDER_DATA','/Applications/Blender.app/Contents/Resources/5.2'))
sys.path.append(str(DATA/'python/lib/python3.13/site-packages'))
import PyOpenColorIO as OC
import OpenImageIO as OI
R=Path(os.environ.get('AINCRAD_WORK','build/sky100')).resolve()
lib=R/'library'
def processor(style='AgX - Medium High Contrast'):
    cfg=OC.Config.CreateFromFile(str(DATA/'datafiles/colormanagement/config.ocio'))
    src=cfg.getColorSpace('scene_linear').getName()
    look=OC.LookTransform(src=src,dst=src,looks=style)
    display=OC.DisplayViewTransform(src=src,display='sRGB',view='AgX')
    return cfg.getProcessor(OC.GroupTransform([look,display])).getDefaultCPUProcessor()
def plates(path):
    i=OI.ImageInput.open(str(path))
    if not i:raise OSError(str(path))
    assert i.spec().channelnames[-1].endswith('Combined.A')
    rgb=i.read_image(0,0,0,4,OI.FLOAT)
    assert i.seek_subimage(1,0) and i.spec().channelnames[0].endswith('Depth.Z')
    z=i.read_image(1,0,0,1,OI.FLOAT)
    i.close()
    return np.ascontiguousarray(rgb),np.ascontiguousarray(z)
ptr=C.c_void_p
def addr(a):return a.ctypes.data_as(ptr)
def library():
    target=lib/'aerial.dylib'
    if not target.exists() or target.stat().st_mtime<(DIR/'aerial.m').stat().st_mtime:
        subprocess.run(['xcrun','clang','-O3','-Wall','-Wextra','-fobjc-arc','-dynamiclib',str(DIR/'aerial.m'),'-framework','Foundation','-framework','Metal','-o',str(target)],check=True)
    m=C.CDLL(str(target))
    m.aerial_open.argtypes=[C.c_char_p,ptr,ptr,ptr,C.c_int]
    m.aerial_draw.argtypes=[C.c_uint,C.c_uint,ptr,ptr,ptr,ptr]
    m.aerial_close.restype=None
    return m
def halation(plate,amount):
    h,w=plate.shape[:2]
    # Linear lens scatter: compact highlight glare + a weaker, wider veil.
    small=cv2.resize(plate,(w//3,h//3),interpolation=cv2.INTER_AREA)
    small=np.clip(small-.824,0.,14.)
    a=cv2.GaussianBlur(small,(0,0),w*.00187)
    b=cv2.GaussianBlur(cv2.resize(small,(w//12,h//12)),(0,0),w*.00177)
    scatter=.73*a+.27*cv2.resize(b,(w//3,h//3),interpolation=cv2.INTER_LINEAR)
    plate+=cv2.resize(scatter,(w,h),interpolation=cv2.INTER_LINEAR)*amount
def finish(rgb,processor,exposure=.0,glare=.112):
    h,w=rgb.shape[:2]
    im=np.ascontiguousarray(rgb[:,:,:3])
    im*=2**exposure
    if glare:halation(im,glare)
    processor.applyRGB(im)
    return np.uint8(np.clip(im*255+.5,0.,255.))
def render(folder,out,frames,control,grade,exposure,style,linear=False):
    cv2.setNumThreads(4)
    meta=json.loads((folder/'lights.json').read_text())
    cpu=processor(style)
    m=library()
    water=np.memmap(lib/'water.u8',dtype=np.uint8,mode='r')
    detail=np.memmap(lib/'billow.u8',dtype=np.uint8,mode='r')
    assert water.size==768*768*200 and detail.size==128**3*4
    sun=np.array(meta['sun']+[1.],np.float32)
    result=m.aerial_open(str(DIR/'aerial.metal').encode(),addr(water),addr(detail),addr(sun),21)
    if result:raise RuntimeError('Metal initialization returned %d'%result)
    out.mkdir(exist_ok=True,parents=True)
    for f in frames:
        t=time.monotonic()
        plate,z=plates(folder/f'{f:04d}.exr')
        h,w=plate.shape[:2]
        camera=meta['cameras'][str(f)]
        constants=np.array([*camera,sun,[w,h,f,0],control,grade],np.float32,order='C')
        response=np.zeros_like(plate)
        result=m.aerial_draw(w,h,addr(constants),addr(plate),addr(z),addr(response))
        if result:raise RuntimeError('Metal draw returned %d'%result)
        if not np.all(np.isfinite(response)):raise ValueError(('Nonfinite radiance',f))
        shade_seconds=time.monotonic()-t
        if linear:
            o=OI.ImageOutput.create(str(out/f'{f:04d}.exr'))
            o.open(str(out/f'{f:04d}.exr'),OI.ImageSpec(w,h,4,OI.HALF));o.write_image(response);o.close()
        final=finish(response,cpu,exposure)
        dest=out/f'{f:04d}.jpg'
        temp=out/f'{f:04d}.working.jpg'
        ok=cv2.imwrite(str(temp),final[:,:,::-1],[cv2.IMWRITE_JPEG_QUALITY,99,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
        if not ok:raise OSError(str(dest))
        temp.replace(dest)
        print('ATMOSPHERE',f,w,h,round(shade_seconds,3),round(time.monotonic()-t,3),flush=True)
    m.aerial_close()
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--input',type=Path,default=R/'plates/draft')
    ap.add_argument('--out',type=Path,default=R/'air')
    ap.add_argument('--frames')
    ap.add_argument('--control',type=float,nargs=4,default=[.375,.000691,1.032,0.])
    ap.add_argument('--grade',type=float,nargs=4,default=[2.41,1.,1.,0.])
    ap.add_argument('--exposure',type=float,default=.083)
    ap.add_argument('--style',default='AgX - Medium High Contrast')
    ap.add_argument('--linear',action='store_true')
    par=ap.parse_args()
    if par.frames:
        frames=[]
        for s in par.frames.split(','):
            k=list(map(int,s.split(':')))
            frames+=list(range(k[0],k[-1]+1))
    else:frames=sorted(int(p.stem) for p in par.input.glob('*.exr') if p.stem.isnumeric())
    render(par.input,par.out,frames,par.control,par.grade,par.exposure,par.style,par.linear)

