"""Pack game-resolution PBR channels and alpha masks in an isolated bake folder."""
from pathlib import Path
from PIL import Image
import os,json,numpy as np
from concurrent.futures import ThreadPoolExecutor
root=Path(os.environ.get('AINCRAD_WORK','build/sky100'))
out=root/'game'
size=512
layers=json.loads((out/'layers.json').read_text())
def array(name,rgb=True):
    im=Image.open(root/name).convert('RGB' if rgb else 'L')
    return np.asarray(im.resize((size,size),Image.Resampling.LANCZOS))
def pack(item):
    i,data=item
    d=np.full((size,size,4),255,'u1')
    n=np.full_like(d,128)
    n[:,:,2:]=255
    if data.get('map'):d[:,:,:3]=array(data['map'])
    if data.get('normal'):n[:,:,:2]=array(data['normal'])[:,:,:2]
    if data.get('rough'):n[:,:,2]=array(data['rough'],False)
    if data.get('arm'):
        arm=array(data['arm'])
        n[:,:,2]=arm[:,:,1]
        if not data.get('alpha'):d[:,:,:3]=np.uint8(d[:,:,:3]*(.79+.21*arm[:,:,:1]/255.))
    if data.get('alpha'):
        im=Image.open(root/data['alpha'])
        a=np.float32(im);a=a if a.ndim==2 else a[:,:,0]
        scale=65535. if a.max()>255 else 255.
        d[:,:,3]=np.asarray(Image.fromarray(np.uint8(a*255./scale)).resize((size,size),Image.Resampling.LANCZOS))
    return d.tobytes(),n.tobytes()
with (out/'maps.rgba').open('wb') as f,ThreadPoolExecutor(max_workers=3) as pool:
    for d,n in pool.map(pack,enumerate(layers)):
        f.write(d);f.write(n)
print('Packed',len(layers),'layers at',size,'px.')

