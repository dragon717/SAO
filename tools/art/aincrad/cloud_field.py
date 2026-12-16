"""Voxelise the actual transformed VDB collection for the higher-definition air pass.
Inputs are the cloud transforms captured from the edited .blend at frame 1621.
"""
from pathlib import Path
import json,os,sys,math
import numpy as np
from scipy.ndimage import affine_transform,zoom
sys.path.append(os.environ.get('BLENDER_SITE','/Applications/Blender.app/Contents/Resources/5.2/python/lib/python3.13/site-packages'))
import openvdb as vdb
R=Path(os.environ.get('AINCRAD_WORK','build/sky100'))
N=np.array([768,768,200])
start=np.array([-480.,-480.,-105.])
step=1.25
def grid(name):
    v=vdb.read(str(R/'library'/name),'density')
    lo,hi=map(np.int32,v.evalActiveVoxelBoundingBox())
    a=np.zeros(hi-lo+1,dtype='f')
    v.copyToArray(a,ijk=tuple(map(int,lo)))
    return a,np.float64(v.transform.voxelSize()[0]),lo
def compose(folder,dest):
    data=json.loads((folder/'lights.json').read_text())
    fields={name:grid(name) for name in {o['source'] for o in data['clouds']}}
    atlas=np.zeros(tuple(N),dtype='u1')
    for i,o in enumerate(data['clouds']):
        m=np.asarray(o['matrix'])
        basis=m[:3,:3];origin=m[:3,3]
        vol,spacing,lo=fields[o['source']]
        r=(np.abs(basis)@np.array([.515,.364,.249]))
        l=np.maximum(np.floor((origin-r-start)/step).astype(int),0)
        h=np.minimum(np.ceil((origin+r-start)/step).astype(int),N)
        if (h<=l).any():continue
        mat=np.linalg.inv(basis)/spacing
        delta=mat@(start+step*l-origin)-lo
        target=atlas[l[0]:h[0],l[1]:h[1],l[2]:h[2]]
        sample=affine_transform(vol,mat*step,delta,output_shape=tuple(h-l),order=1,prefilter=False)
        life=.347 if o['source'].startswith('cloud-02') else 1.
        if abs(origin[0])<45 and origin[2]>11.:life*=.62
        life*=o.get("liquid",1.)
        np.maximum(target,(np.clip(sample*life,0.,1.)*255).astype('u1'),out=target)
    # A remote deck under the scattered towers, leaving irregular shafts open to the cobalt horizon.
    rng=np.random.default_rng(69379)
    def tile(s,r,shape):
        freq=np.asarray(s)
        pad=rng.standard_normal(freq,dtype=np.float32)
        # Wrapping interpolation gives the fine erosion field continuous derivatives at a tile boundary.
        return zoom(pad,np.asarray(shape)/freq,order=1,mode='grid-wrap',grid_mode=True,prefilter=False)*r
    bed=tile((7,7),11.,N[:2])+tile((17,17),5.,N[:2])+tile((43,43),3.9,N[:2])+tile((93,93),1.82,N[:2])-64.
    coverage=np.clip(.42+tile((5,5),.45,N[:2])+tile((17,17),.21,N[:2])+tile((39,39),.153,N[:2]),0,1.)
    for i in range(77):
        h=start[2]+step*i
        t=np.clip((bed-h)/6.17,0,1)*np.clip((h+102)/18.,0,1)*coverage
        atlas[:,:,i]=np.maximum(atlas[:,:,i],np.uint8(t*255))
    atlas.transpose(2,1,0).copy(order='C').tofile(dest/'water.u8')
    # Periodic, multi-octave detail. Each octave enters the extinction solver in object space.
    sub=np.empty((128,128,128,4),'u1')
    for i in range(4):
        a=np.zeros((128,)*3,'f')
        for freq,amp in [(7,.71),(15,.45),(31,.277),(62,.213),(127,.192)]:
            a+=tile((freq,)*3,amp,a.shape)
        a=(a-a.mean())/a.std()
        sub[:,:,:,i]=np.uint8(np.clip(a*38+127.5,0,255))
    sub.tofile(dest/'billow.u8')
    print(len(data['clouds']),'VDB placements',np.count_nonzero(atlas),'active samples',flush=True)
if __name__=='__main__':
    compose(Path(sys.argv[1]),R/'library')

