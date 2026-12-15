"""Allocate chart texels to broad static faces and use vertex transport on
small props. Local coordinates stay stable when the whole house moves."""
from pathlib import Path
import numpy as np, json, os, struct, sys
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.ndimage import gaussian_filter
folder=Path(os.environ['HOME_STAGE'])
size=3072
meta=json.loads((folder/'home.json').read_text())
raw=(folder/'home.bin').open('rb')
triangles=[];records=[];islands=[]
for name,origin,n,index_count in meta['parts']:
    def get(width,dtype='f4'):
        return np.fromfile(raw,dtype,n*width).reshape(-1,width)
    v,normal,uv,color,uv2=[get(w) for w in (3,3,2,4,2)]
    idx=np.fromfile(raw,'i4',index_count).reshape(-1,3)
    pos=v+np.array(origin,'f4')
    mapped=np.full((n,2),-1.,'f4')
    probe=np.column_stack((pos,normal))
    records.append((mapped,probe,name))
    if name.startswith(('Move','Car')):continue
    triangles.append(pos[idx])
    # Do not turn tiny details into thousands of empty UV islands.
    tri=pos[idx]
    area=np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1)*.5
    sel=idx[area>.0033]
    if not len(sel):continue
    count,ids=connected_components(coo_matrix((np.ones(sel.size),(sel.ravel(),np.roll(sel,1,axis=1).ravel())),shape=(n,n)),directed=False)
    unique=np.unique(sel); order=unique[np.argsort(ids[unique])]
    for subset in np.split(order,np.where(np.diff(ids[order]))[0]+1):
        if len(subset)!=4:continue
        if normal[subset].std(axis=0).max()>.0005:continue
        points=pos[subset].astype('d')
        p=points[0];diff=points-p;lengths=np.linalg.norm(diff,axis=1)
        i,j,k=np.argsort(lengths)[1:]
        if lengths[i]<.024 or lengths[i]*lengths[j]<.009: continue
        if np.linalg.norm(diff[k]-diff[i]-diff[j])>.0002:continue
        if abs(diff[i].dot(diff[j]))>.001*lengths[i]*lengths[j]:continue
        islands.append((p,diff[j],diff[i],normal[subset[0]],mapped,subset[[0,j,i,k]],lengths[j],lengths[i]))

def layout(density):
    sizes=sorted(((max(2,round(q[7]*density))+3,max(2,round(q[6]*density))+3,i) for i,q in enumerate(islands)),reverse=True)
    x=y=dy=0;charts=[]
    for h,w,i in sizes:
        if x+w>size:y+=dy;dy=0;x=0
        if y+h>size:return None
        dy=max(dy,h);charts.append((i,x,y,w,h));x+=w
    return charts
for resolution in range(int(os.getenv('TEXELS','82')),18,-1):
    charts=layout(resolution)
    if charts:break
assert charts
rows=bytearray()
for i,x,y,w,h in charts:
    p,u,v,n,mapped,subset,_,_=islands[i]
    mapped[subset]=np.array([[x+1.5,y+1.5],[x+w-1.5,y+1.5],[x+1.5,y+h-1.5],[x+w-1.5,y+h-1.5]])/size
    rows.extend(struct.pack('<12f4i',*p,*u,*v,*n,x,y,w,h))
verts=np.concatenate([a[uv[:,0]<0] for uv,a,name in records if not name.startswith(('Move','Car'))])
print('texels per metre',resolution,'charts',len(charts),'vertex probes',len(verts),flush=True)
if len(sys.argv)<2:
    with (folder/'rays').open('wb') as f:
        tr=np.concatenate(triangles)
        f.write(struct.pack('<3I',len(tr),len(charts),len(verts)))
        tr.tofile(f); f.write(rows);verts.tofile(f)
else:
    with (folder/'rays.out').open('rb') as f:
        atlas=np.fromfile(f,'u1',size*size*4).reshape(size,size,4)
        probes=np.fromfile(f,'u1').reshape(-1,4)
    assert len(verts)==len(probes)
    print('Lighting',atlas.max(axis=(0,1)),probes.mean(axis=0))
    # Denoise within each individual chart. Replicate the gutters after filtering.
    for i,x,y,w,h in charts:
        part=atlas[y:y+h,x:x+w]
        main=part[1:-1,1:-1]
        main[:]=gaussian_filter(main,sigma=(1.14,1.14,0),mode='nearest')
        part[:,0]=part[:,1];part[:,-1]=part[:,-2];part[0]=part[1];part[-1]=part[-2]
    atlas.tofile(folder/'incoming.rgba')
    with (folder/'home.uv').open('wb') as out:
        a=0
        for uv,p,name in records:
            rgba=np.zeros((len(p),4),'u1')
            if name.startswith(('Move','Car')):
                rgba[:]=[242,88,38,9]
            else:
                b=a+np.sum(uv[:,0]<0)
                rgba[uv[:,0]<0]=probes[a:b]
                a=b
            uv.tofile(out)
            rgba.tofile(out)
