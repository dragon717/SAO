from pathlib import Path
import sys, subprocess, json
import numpy as np
from scipy.spatial.transform import Rotation
import glb_writer as sg
from glb_writer import Doc, rot, vertex_normal
from topology import boundary
P=Path('geom')
OUT=Path('neutral')/'glb';OUT.mkdir(exist_ok=True)
bones=json.loads((P/'joints.json').read_text());head=[b[0] for b in bones].index('Head')
keys=json.loads((P/'morph.json').read_text())
def readSource(j):
    f=np.load(P/f'skin-{j}.npz');return {k:f[k] for k in f.files}
def readObj(path):
    pos=[];tri=[]
    for line in Path(path).read_text().splitlines():
        if line.startswith('v '):pos.append([float(s) for s in line.split()[1:4]])
        if line.startswith('f '):tri.append([int(s.split('/')[0])-1 for s in line.split()[1:4]])
    v=np.array(pos,dtype='f');q=np.array(tri,dtype='I')
    assert q.max()<len(v) and len(v)<65535
    v[:,2]+=.044
    return dict(xyz=v,vid=q,loops=q,uv=np.zeros((len(v),2),'f'),mat=np.zeros(len(q),'I'),
                joints=np.tile(np.array([head,0,0,0],'H'),(len(v),1)),weights=np.tile(np.array([1,0,0,0],'f'),(len(v),1)))
def prep(standard):
    p=Path('neutral')/standard
    d=readSource(0); cap=np.fromfile(p/'cap.xyz','f').reshape(-1,3);ct=np.fromfile(p/'cap.tri','I').reshape(-1,3)
    aliases=np.fromfile(p/'remap.bin','I')
    indices=aliases[d['vid']]
    live=np.all(indices!=np.roll(indices,1,axis=1),axis=1)
    d['vid']=indices[live]
    d['loops']=d['loops'][live];d['mat']=d['mat'][live]
    d['xyz']=np.vstack([np.fromfile(p/'body.xyz','f').reshape(-1,3),cap])
    d['joints']=np.vstack([d['joints'],np.tile(np.array([head,0,0,0],'H'),(len(cap),1))])
    d['weights']=np.vstack([d['weights'],np.tile(np.array([1,0,0,0],'f'),(len(cap),1))])
    d['vid']=np.vstack([d['vid'],ct]);d['loops']=np.vstack([d['loops'],np.zeros_like(ct)])
    d['mat']=np.concatenate([d['mat'],np.zeros(len(ct),'I')])
    d['delta']=np.pad(np.fromfile(p/'delta.xyz','f').reshape(len(keys),-1,3),((0,0),(0,len(cap)),(0,0)))
    w=np.load(P/'joints.npy').astype('d')
    w[:,:3,3]=np.fromfile(p/'rest.xyz','f').reshape(-1,3)
    # The two source neck rings occupy the same 26 positions; retain their identical skin.
    face_neck=boundary(d['vid'][d['mat']==0])[0];body_neck=boundary(d['vid'][d['mat']==11])[0]
    for ix in face_neck:
        jx=body_neck[np.argmin(np.linalg.norm(d['xyz'][body_neck]-d['xyz'][ix],axis=1))]
        assert np.linalg.norm(d['xyz'][ix]-d['xyz'][jx])<1.e-6
        d['joints'][jx]=d['joints'][ix];d['weights'][jx]=d['weights'][ix]
    d["shared_normals"]=vertex_normal(d["xyz"],d["vid"][(d["mat"]==0)|(d["mat"]==11)])
    for ix in face_neck:
        jx=body_neck[np.argmin(np.linalg.norm(d['xyz'][body_neck]-d['xyz'][ix],axis=1))]
        avg=d["shared_normals"][[ix,jx]].sum(axis=0);avg/=np.linalg.norm(avg)
        d["shared_normals"][[ix,jx]]=avg
    return d,w
def rig(doc,w,parts):
    required=set();weighted=set()
    for label,d,keep,part in parts:
        refs=np.unique(d['vid'][keep])
        joints=set(map(int,d['joints'][refs][d['weights'][refs]>0]))
        weighted.update(joints)
        for b in joints:
            while b>=0 and b not in required:required.add(b);b=bones[b][1]
    ids=sorted(required);remap=np.zeros(len(bones),'H');remap[ids]=np.arange(len(ids))
    conv=np.eye(4);conv[:3,:3]=sg.R;world=conv@w;inv=np.linalg.inv(world);root=None
    for j in ids:
        name,par,_=bones[j];local=world[j] if par<0 else inv[par]@world[j]
        quat=Rotation.from_matrix(local[:3,:3]).as_quat()
        info=dict(name=name,translation=local[:3,3].tolist(),rotation=quat.tolist())
        children=[int(remap[i]) for i in ids if bones[i][1]==j]
        if children:info['children']=children
        node=doc.add('nodes',info)
        if par<0:
            assert root==None
            root=node;doc.d['scenes'][0]['nodes'].append(node)
    ibm=doc.acc(inv[ids].transpose(0,2,1).astype('f'),'MAT4',None)
    si=doc.add('skins',dict(name='Base',inverseBindMatrices=ibm,joints=list(range(len(ids))),skeleton=root))
    return remap,si,len(ids),len(weighted)
def export(name,w,parts):
    doc=Doc(name)
    remap,si,nj,nw=rig(doc,w,parts)
    info={'name':name,'skeleton':nj,'used':nw,'meshes':[]}
    for label,d,mask,part in parts:
        xyz,vid,mat=d['xyz'],d['vid'],d['mat']
        normals=vertex_normal(xyz,vid[mask]);prims=[]
        nvert=0;nf=0;useMorph=label=='Head';validkeys=np.zeros(len(keys),dtype=bool)
        for ss in sorted(set(map(int,mat[mask]))):
            selected=(mat==ss)&mask
            idx=vid[selected].ravel()
            isSurface=(part==0 and ss in [0,11])
            uv=d['uv'][d['loops'][selected].ravel()] if not isSurface else np.zeros((len(idx),2),'f')
            _,rows,inv=np.unique(np.column_stack([idx,uv]),axis=0,return_index=True,return_inverse=True)
            ids=idx[rows];
            if isSurface:normals[ids]=d["shared_normals"][ids]
            tex=uv[rows].copy();tex[:,1]=1.-tex[:,1]
            nvert+=len(ids);nf+=int(selected.sum())
            if len(ids)>65534: raise ValueError('primitive index overflow')
            attr=dict(POSITION=doc.acc(rot(xyz[ids]),bounds=True),NORMAL=doc.acc(rot(normals[ids])),
                      JOINTS_0=doc.acc(remap[d['joints'][ids]],'VEC4'),WEIGHTS_0=doc.acc(d['weights'][ids],'VEC4'))
            ind=doc.acc(inv.astype('H').ravel(),'SCALAR',34963)
            tone=[.845,.28,.79,.845,.192,.192,.192,.965,1.,1.,.44,.81][ss] if part==0 else [.0,.672,.694,.456][part]
            patch=P/f'mask-{part}-{ss}.png' if (part==0 and ss in {1,4,5,6,8,9}) or part==1 else None
            if patch and patch.exists():attr['TEXCOORD_0']=doc.acc(tex,'VEC2')
            tags=dict(sourcePart=part,sourceSlot=ss)
            material=doc.mat(f'{label}.{ss:02}',tone,patch,tags)
            prim=dict(attributes=attr,indices=ind,material=material)
            if useMorph:
                dd=rot(d['delta'][:,ids,:])
                validkeys|=np.any(np.abs(dd)>1e-7,axis=(1,2))
                prim.update(targets=[dict(POSITION=doc.morph(a)) for a in dd])
            prims.append(prim)
        mesh=dict(name=label,primitives=prims)
        if useMorph:
            assert np.all(validkeys)
            mesh.update(weights=[0.]*len(keys),extras=dict(targetNames=keys))
        mi=doc.add('meshes',mesh);doc.node(label,mesh=mi,skin=si)
        info['meshes'].append(dict(name=label,v=nvert,t=nf,morphs=len(keys) if useMorph else 0))
    doc.save(name)
    print(info,flush=True)
    (OUT/(name+'.json')).write_text(json.dumps(info,indent=2))
def build(standard):
    d,w=prep(standard)
    mh=(d['mat']!=11)&(d['mat']!=2);mb=d['mat']==11
    man=standard=='Kirito'
    hair=readObj('neutral/hair.obj') if man else readSource(1)
    mk=[('Body',d,mb,0),('Head',d,mh,0),('Hair',hair,np.ones(len(hair['vid']),bool),3 if man else 1)]
    export(standard,w,mk)
    for a in mk:export(standard+'-'+a[0],w,[a])
    if not man:
        cloth=readSource(2);m=cloth['mat'];boots=m==4
        garment=np.zeros((len(cloth['xyz']),4),dtype='f')
        garment[:,:3]=cloth['xyz']
        garment.view('I')[np.unique(cloth['vid'][m==1]),3]=1
        garment.tofile('neutral/outfit.input')
        subprocess.run(['neutral/outfit','neutral/outfit.input','neutral/outfit.xyz'],check=True)
        cloth['xyz']=np.fromfile('neutral/outfit.xyz','f').reshape(-1,3)
        slots=np.flatnonzero(boots);_,first=np.unique(np.sort(cloth['vid'][slots],axis=1),axis=0,return_index=True)
        boots[:]=False;boots[slots[first]]=True
        export('Asuna-Outfit',w,[('Top',cloth,m==0,2),('Skirt',cloth,m==1,2),('Boots',cloth,boots,2),('Rings',cloth,(m==5)|(m==6),2)])
if __name__=='__main__':
    for who in sys.argv[1:] or ['Asuna','Kirito']:build(who)
