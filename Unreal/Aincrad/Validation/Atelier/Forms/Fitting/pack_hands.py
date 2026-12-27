"""Read the two fitted GLBs without modifying them. Export only skin from the cuff to the fingertips."""
import json
import struct
import sys
from pathlib import Path
import numpy as np

def unit(v):
    n=np.linalg.norm(v)
    assert n>1.e-7
    return v/n

def export(source,dest,role):
    glb=source.read_bytes()
    assert struct.unpack_from('<4sII',glb)==(b'glTF',2,len(glb))
    length=struct.unpack_from('<I',glb,12)[0]
    doc=json.loads(glb[20:20+length])
    data=memoryview(glb)[28+length:]
    def read(i):
        attr=doc['accessors'][i]
        view=doc['bufferViews'][attr['bufferView']]
        dtype={5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[attr['componentType']]
        n={'VEC3':3,'VEC4':4,'MAT4':16,'SCALAR':1}[attr['type']]
        stride=np.dtype(dtype).itemsize
        return np.ndarray(shape=(attr['count'],n),dtype=dtype,buffer=data,
             offset=view.get('byteOffset',0)+attr.get('byteOffset',0),
             strides=(view.get('byteStride',stride*n),stride))
    skin=doc['skins'][0]
    names=[doc['nodes'][i]['name'] for i in skin['joints']]
    # The arm file has +X anatomical left. Convert to gameplay metres once
    # at the rig boundary. Track the same wrist and finger pivots as the body.
    bones=np.linalg.inv(read(skin['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1))[:,:3,3][:,[0,2,1]]
    mesh=next(m for m in doc['meshes'] if m['name']=='Body')
    assert len(mesh['primitives'])==1
    primitive=mesh['primitives'][0]
    xyz,norm,joint,weight=(read(primitive['attributes'][key]) for key in ('POSITION','NORMAL','JOINTS_0','WEIGHTS_0'))
    xyz=xyz[:,[0,2,1]]
    norm=norm[:,[0,2,1]]
    tris=read(primitive['indices']).reshape(-1,3)
    header=(dest/('Traveler%d.bin'%role)).read_bytes()[:244]
    assert struct.unpack_from('<I',header,4)[0]==role
    for side,word in enumerate(('Left','Right')):
        wrist=bones[names.index(word+' wrist')]
        elbow=bones[names.index(word+' elbow')]
        expected=struct.unpack_from('<3f',header,24+(24+18*side)*4)
        assert np.linalg.norm(wrist*[-1,1,1]-expected)<.00005, 'wrong fitted character'
        handles={};joints=[wrist]
        for f,digit in enumerate(('Thumb','IndexFinger','MiddleFinger','RingFinger','LittleFinger')):
            for k in range(3):
                bone=names.index(digit+str(k+int(f!=0))+'_'+word[0])
                joints.append(bones[bone]);handles[bone]=1+f*4+k
            candidates=xyz[np.any((joint==bone)&(weight>.12),axis=1)]
            axis=unit(joints[-1]-joints[-2])
            top=candidates[(candidates-joints[-1])@axis > np.max((candidates-joints[-1])@axis)-.0018]
            joints.append(np.mean(top,axis=0))
        # A ring inside the fitted cuff seals the transition. Keep original
        # indices, finger positions, normals and non-zero four-bone influences.
        keep=(xyz[:,0]*(1-2*side)>abs(wrist[0])-.052)&(xyz[:,2]>wrist[2]-.15)
        mask=tris[np.all(keep[tris],axis=1)]
        vertices,indices=np.unique(mask.flatten(),return_inverse=True)
        assert len(vertices)>400 and len(indices)>1800
        parts=[struct.pack('<4sIII66f',b'HND1',int(side==0),len(vertices),len(indices),*np.array(joints+[elbow]).flatten())]
        for i in vertices:
            influences={}
            for b,w in zip(joint[i],weight[i]):
                if not w:continue
                key=handles.get(int(b),0)
                influences[key]=influences.get(key,0.)+float(w)
            total=sum(influences.values())
            assert .999<total<1.001
            parts.append(struct.pack('<8fI',*xyz[i],*norm[i],0.,0.,len(influences)))
            parts.extend(struct.pack('<If',key,w/total) for key,w in influences.items())
        parts.append(indices.astype('<u4').tobytes())
        out=dest/('Traveler%d%s.bin'%(role,word))
        out.write_bytes(b''.join(parts))
        print(out.name, 'vertices',len(vertices),'triangles',len(indices)//3,
              'middle finger reach (mm)',round(float(np.linalg.norm(joints[12]-wrist)*1000),2))

if __name__=='__main__':
    source,dest=map(Path,sys.argv[1:])
    for role,name in enumerate(('Kirito','Asuna')):export(source/(name+'.glb'),dest,role)
