"""Merge only fixed, singly placed draw batches with identical shader roles.
The source .blend, the collision list and every MultiMesh transform remain intact.
"""
import numpy as np
from collections import defaultdict

def read_piece(data,part):
    n=part['vertices'];t=part['triangles']
    offset=part['offset']
    def get(ty,width,count):
        nonlocal offset
        result=np.ndarray((count,width),dtype=ty,buffer=data,offset=offset)
        offset+=result.nbytes
        return result
    return [get(ty,width,n) for ty,width in [('f',3),('f',3),('f',2),('f',2),('u1',4)]]+[get('<i4',3,t)]

def combine(path,items,stage):
    source=np.memmap(path,np.uint8,mode='r')
    destination=path.with_suffix('.repacked')
    bins=defaultdict(list)
    copies=[]
    before=sum(len(a['instances']) for a in items)
    before_tri=sum(a['triangles'] for a in items)
    for item in items:
        tag=item['tag']
        if (len(item['instances'])!=1 or tag not in ('market','produce','highstreet','abbey','plaza','district',
             'outskirts','perimeter','labyrinth','ruin','tolbana','windmill','outerwall','floorband','keel','buttress','sky_pier')
          or item['name'].startswith(('Woad','Dark standard','Gate ·','Hemp ·','Linen ·'))):
            copies.append(item)
            continue
        a=item['instances'][0]
        xyz=read_piece(source,item)[0]
        transform=np.asarray(a[:9],np.float32).reshape(3,3)
        pos=np.asarray(a[9:12],'f')
        centre=(xyz.max(0)+xyz.min(0))*.5@transform+pos
        pitch={'market':15.,'produce':4.,'plaza':24.,'highstreet':28.,'labyrinth':61.,'ruin':26.}.get(tag,51.)
        cell=(0,0,0) if stage=='tower' else tuple(np.int32(np.floor(centre/pitch)))
        bins[(tag,cell)].append(item)
    groups=[]
    for entry,block in bins.items():
        if len(block)==1:copies.append(block[0]);continue
        pack=[];n=0
        for item in block:
            if n+item['vertices']>151000 and pack:
                groups.append(pack)
                pack=[];n=0
            n+=item['vertices']
            pack.append(item)
        if pack:groups.append(pack)
    result=[]
    with destination.open('wb') as f:
        for part in copies:
            neo=dict(part)
            neo['offset']=f.tell()
            for segment in read_piece(source,part):f.write(segment.tobytes())
            result.append(neo)
        for group in groups:
            arrays=[[] for _ in range(6)]
            n=0;t=0
            for part in group:
                a=part['instances'][0]
                rows=np.asarray(a[:9],dtype=np.float32).reshape(3,3)
                pts,nr,uv,q,c,idx=read_piece(source,part)
                pt=pts@rows+np.asarray(a[9:12],dtype=np.float32)
                ng=nr@np.linalg.inv(rows).T
                ng*=1./np.maximum(np.linalg.norm(ng,axis=1)[:,None],1.e-9)
                color=c.copy()
                color[:,:3]=np.uint8(np.minimum(255.,color[:,:3]*np.sqrt(np.maximum(.0,a[12:15]))))
                for layer,v in zip(arrays,[pt,ng,uv,q,color,idx+n]):layer.append(v)
                n+=part['vertices'];t+=part['triangles']
            packed=[np.concatenate(g,axis=0) for g in arrays]
            centre=(packed[0].min(0)+packed[0].max(0))*.5
            packed[0]-=centre
            block=[1.,0.,0.,0.,1.,0.,0.,0.,1.,*centre.tolist(),1.,1.,1.]
            role=group[0]['tag']
            neo={'name':'Masonry · '+role+' %d'%len(result),'tag':role,'offset':f.tell(),
                  'triangles':t,'vertices':n,'instances':[block],'members':len(group)}
            assert packed[5].max()<n and np.isfinite(packed[1]).all()
            for segment in packed:f.write(segment.tobytes())
            assert f.tell()-neo['offset']==n*44+t*12
            result.append(neo)
    assert sum(len(a['instances'])*a.get('members',1) for a in result)==before
    assert sum(a['triangles'] for a in result)==before_tri
    assert destination.stat().st_size==path.stat().st_size
    destination.replace(path)
    print('World cells',stage,len(items),'to',len(result),'draw groups,',before,'placements',flush=True)
    return result
