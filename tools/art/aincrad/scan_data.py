"""Extract metric CC0 geometry without resampling the source images. Independent of Blender."""
import json,os
from pathlib import Path
import numpy as np
from functools import lru_cache
root=Path(__file__).resolve().parents[3]
work=Path(os.environ.get('AINCRAD_WORK',str(root/'build/sky100')))
@lru_cache(None)
def info(key):
    return json.loads(next((work/'sources'/key).glob('*.gltf')).read_bytes())
def get(key,index):
    j=info(key)
    a=j['accessors'][index];v=j['bufferViews'][a['bufferView']]
    off=a.get('byteOffset',0)+v.get('byteOffset',0)
    dt={5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
    width={'VEC2':2,'VEC3':3,'VEC4':4,'SCALAR':1}[a['type']]
    path=work/'sources'/key/j['buffers'][v['buffer']]['uri']
    return np.ndarray((a['count'],width),dtype=dt,buffer=np.memmap(path,mode='r'),offset=off,strides=(v.get('byteStride',np.dtype(dt).itemsize*width),np.dtype(dt).itemsize))
def raw(key,which=0,assembly=False):
    j=info(key)
    for idx,node in enumerate(j['nodes']):
        if not assembly and idx!=which:continue
        if 'mesh' not in node:continue
        for prim in j['meshes'][node['mesh']]['primitives']:
            if 'indices' not in prim:continue
            def accessor(k):return get(key,prim['attributes'][k])
            points=accessor('POSITION').copy()
            normal=accessor('NORMAL').copy()
            if 'scale' in node:
                points*=node['scale'];normal/=node['scale']
            if 'rotation' in node:
                x,y,z,w=node['rotation']
                matrix=np.array([(1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)),(2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)),(2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y))],dtype=np.float32)
                points=points@matrix.T;normal=normal@matrix.T
            if assembly and 'translation' in node:points+=node['translation']
            points=points[:,[0,2,1]];points[:,1]*=-1
            normal=normal[:,[0,2,1]];normal[:,1]*=-1
            mi=prim['material']
            tex=j['materials'][mi]['pbrMetallicRoughness']['baseColorTexture']
            k=tex.get('texCoord',0)
            uv=accessor('TEXCOORD_'+str(k)).copy()
            if 'KHR_texture_transform' in tex.get('extensions',{}):
                tf=tex['extensions']['KHR_texture_transform']
                uv*=tf.get('scale',(1.,1.));uv+=tf.get('offset',(0.,0.))
            uv[:,1]=1.-uv[:,1]
            faces=get(key,prim['indices']).reshape(-1,3).astype(np.int32)
            yield points,faces,uv,normal,mi
def cluster(v,faces,uv,n,size):
    cells=np.floor(v/size).astype(np.int64)
    cells-=cells.min(axis=0)
    idx=(cells[:,0]<<40)|(cells[:,1]<<20)|cells[:,2]
    _,p,inv=np.unique(idx,return_index=True,return_inverse=True)
    inv=inv.astype(np.int32)
    q=inv[faces]
    q=q[(q[:,0]!=q[:,1])&(q[:,0]!=q[:,2])&(q[:,2]!=q[:,1])]
    remain,j=np.unique(q,return_index=True,axis=0)
    q=q[np.sort(j)]
    return v[p],q,uv[p],n[p]
def thin(parts,k,seed):
    """Keep whole sprays. Scaling each retained spray about its centroid keeps optical density."""
    from scipy.sparse import csr_matrix
    from scipy.sparse.csgraph import connected_components
    v,faces,uv,n=parts
    rng=np.random.default_rng(seed)
    m=csr_matrix((np.ones(len(faces)*3,dtype=np.bool_), (faces.ravel(),faces[:,[1,2,0]].ravel())),shape=(len(v),len(v)))
    count,labels=connected_components(m,directed=False,return_labels=True)
    del m
    orders=np.bincount(labels)
    mask=rng.random(count)<k
    ids=mask[labels];tris=mask[labels[faces[:,0]]]
    q=faces[tris]
    idx=np.cumsum(ids,dtype=np.int32)-1
    x=v[ids];y=n[ids];z=uv[ids]
    colors=labels[ids]
    centers=np.stack([np.bincount(labels,weights=w)/np.maximum(orders,1) for w in v.T],axis=1)
    mid=centers[colors]
    growth=min(4.4,max(1.,(.62/k)**.46))
    g=np.where(orders[colors]<1024,growth,min(growth,1.51))
    x=(x-mid)*g[:,None]+mid
    return x.astype('f'),idx[q],z,y
def sprays(key,lod,v):
    """Small groups of leaves spread along the existing crown using the scan's twig atlas."""
    fir=key in ('fir_sapling_medium','pine_sapling_small')
    rng=np.random.default_rng(1928+lod)
    count=([2780,1580,1010] if fir else [2650,1960,1150])[lod]
    p=v[rng.integers(0,len(v),count)]
    d=p.astype('f').copy()
    d[:,:2]-=np.median(v[:,:2],axis=0)
    d[:,2]=rng.uniform(.02,.91,count)+(p[:,2]/v[:,2].max()-.68)*1.75
    d+=rng.normal(0,.34,size=d.shape)
    def unit(a):return a/np.maximum(np.linalg.norm(a,axis=1)[:,None],.00001)
    d=unit(d);side=unit(np.cross(d,rng.normal(0,1,(count,3))))
    n=unit(np.cross(side,d))
    n[n[:,2]<0.]*=-1.
    n=unit(n+d*.24+np.array([0.,0.,.27]))
    size=rng.uniform(.76,1.28,count)[:,None]*([.54,.67,.84][lod] if fir else [.332,.403,.531][lod])
    wide=size*(.89 if fir else .428)
    base=p-size*.56*d
    side*=wide*.5
    tip=p+size*.44*d
    pts=np.stack((base-side,base+side,tip+side,tip-side),1).reshape(-1,3).astype('f')
    normal=np.repeat(n.astype('f'),4,axis=0)
    regions=np.array([(.635,.17,.947,.559),(.292,.208,.648,.606),(.638,.624,.955,.965)] if fir else [(.546,.329,.861,.975)],dtype='f')
    u,v,r,z=regions[rng.integers(0,len(regions),count)].T
    uv=np.stack((u,v,r,v,r,z,u,z),1).reshape(-1,2)
    off=(np.arange(len(p),dtype=np.int32)*4)[:,None]
    fs=(off+np.array([0,1,2,0,2,3],dtype=np.int32)).reshape(-1,3)
    return pts,fs,uv,normal
def photo_tree(key,index=0):
    j=info(key)
    trees=list(raw(key,index))
    for lod in (0,1,2):
        data={}
        for v,faces,uv,n,mi in trees:
            name=j['materials'][mi]['name']
            if 'leaves' in name or 'twig' in name:
                ratio=min(1.,[481000,196000,7800][lod]/len(faces))
                v1,q,t,no=thin((v,faces,uv,n),ratio,819+lod)
                if lod==2:
                    spr=sprays(key,lod,v)
                    data['v9'],data['f9'],data['u9'],data['n9']=spr
            else:
                size=(.008,.018,.089)[lod]
                if len(faces)<120000 and lod==0:v1,q,t,no=v,faces,uv,n
                else:v1,q,t,no=cluster(v,faces,uv,n,size)
            data['v'+str(mi)]=v1
            data['f'+str(mi)]=q
            data['u'+str(mi)]=t
            data['n'+str(mi)]=no
            print(key,mi,'LOD',lod,len(q),'from',len(faces),flush=True)
        np.savez(work/'library'/f'{key}-{index}-{lod}.npz',**data)

if __name__=='__main__':
    import sys
    (work/'library').mkdir(exist_ok=True)
    for key in sys.argv[1:] or ['island_tree_01','fir_sapling_medium','tree_small_02']:photo_tree(key)

