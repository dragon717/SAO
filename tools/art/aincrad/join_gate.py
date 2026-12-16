"""Join overlapping off-axis native windows in linear radiance, then apply Blender's display view."""
from pathlib import Path
import json,time,os,sys,argparse
import numpy as np
import cv2
from tiling import partitions
from transport import OI,processor
def taper(begin,end,total,pad):
    w=np.ones(end-begin,np.float32)
    if not pad:return w
    q=np.linspace(0.,1.,2*pad,dtype=np.float32)
    q=q*q*(3.-2*q)
    if begin>0:w[:2*pad]=q
    if end<total:w[-2*pad:]=1.-q
    return w
def frame(folder,dest,meta,f,proc,verify):
    w,h=meta['width'],meta['height'];pad=meta['pad']
    data=np.zeros((h,w,3),dtype=np.float32)
    norm=np.zeros((h,w),np.float32)
    sizes=partitions(w,h,meta['nx'],meta['ny'],pad)
    for index,x,y,x1,y1 in sizes:
        path=folder/str(index)/f'{f:04d}.exr'
        img=OI.ImageInput.open(str(path))
        if not img:raise OSError(str(path))
        a=img.read_image(0,0,0,3,OI.FLOAT)
        img.close()
        assert a.shape==(y1-y,x1-x,3) and np.all(np.isfinite(a)),str(path)
        mask=taper(x,x1,w,pad)[None,:]*taper(y,y1,h,pad)[:,None]
        if verify:
            overlap=(mask>.16)&(mask<.84)&(norm[y:y1,x:x1]>.12)
            if overlap.any():
                d0=data[y:y1,x:x1][overlap]/norm[y:y1,x:x1][overlap,None]
                d1=a[overlap]
                dif=np.abs(d1-d0)/(.074+np.maximum(d0,d1))
                print('Overlap',index,'luminance-relative errors p50 p95 p99',np.round(np.percentile(dif,[50,95,99]),5),flush=True)
        data[y:y1,x:x1]+=mask[:,:,None]*a
        norm[y:y1,x:x1]+=mask
    assert np.max(abs(norm-1.))<.0001
    data*=2.**meta['exposure'][str(f)]
    proc.applyRGB(data)
    final=np.uint8(np.clip(data*255.+.5,0.,255.))
    if verify and (verify/f'{f:04d}.jpg').exists():
        sample=cv2.imread(str(verify/f'{f:04d}.jpg'))[:,:,::-1]
        delta=np.abs(final.astype(np.float32)-sample)
        print('4K correspondence MAE and p50 p95 p99',round(float(delta.mean()),3),np.percentile(delta,[50,95,99]),'PSNR',round(cv2.PSNR(final,sample),3))
        cv2.imwrite(str(dest/f'difference-{f:04d}.png'),np.uint8(np.clip(delta*3.,0,255))[:,:,::-1])
    t=dest/f'{f:04d}.partial.jpg'
    ok=cv2.imwrite(str(t),final[:,:,::-1],[cv2.IMWRITE_JPEG_QUALITY,99,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
    assert ok
    t.replace(dest/f'{f:04d}.jpg')
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('folder',type=Path);ap.add_argument('dest',type=Path)
    ap.add_argument('--verify',type=Path)
    args=ap.parse_args()
    cv2.setNumThreads(3)
    meta=json.loads((args.folder/'meta.json').read_text())
    assert meta['transform']=='AgX'
    p=processor(meta['look'])
    args.dest.mkdir(exist_ok=True,parents=True)
    for f in range(meta['first'],meta['last']+1):
        start=time.monotonic()
        frame(args.folder,args.dest,meta,f,p,args.verify)
        print('WINDOWS JOINED',f,round(time.monotonic()-start,3),flush=True)
if __name__=='__main__':main()
