from pathlib import Path
import json
import numpy as np
from scipy.spatial.transform import Rotation
import struct
P=Path("geom")
OUT=Path("neutral/glb")
R=np.array([[1,0,0],[0,0,1],[0,-1,0]],dtype=np.float32)
def rot(a): return np.ascontiguousarray(a@R.T,dtype='f')
def vertex_normal(xyz,tri):
    accum=np.zeros_like(xyz,dtype=np.float64)
    v=xyz[tri].astype('d')
    for j in range(3):
        e=v[:,(j+1)%3]-v[:,j];f=v[:,(j+2)%3]-v[:,j]
        norm=np.cross(e,f)
        ln=np.linalg.norm(norm,axis=1,keepdims=True)
        theta=np.arctan2(ln,(e*f).sum(1,keepdims=True))
        np.add.at(accum,tri[:,j],norm*theta/np.maximum(1.e-12,ln))
    ln=np.linalg.norm(accum,axis=1)
    accum[ln>1.e-12]/=ln[ln>1.e-12,None]
    accum[ln<=1.e-12]=[0,0,1]
    return accum.astype('f')
class Doc:
    def __init__(self,label):
        self.d={'asset':{'version':'2.0','generator':'SAO local source inspection'},'scene':0,'scenes':[{'name':label,'nodes':[]}],'nodes':[],'meshes':[],'materials':[],'accessors':[],'bufferViews':[]}
        self.b=bytearray();self.textures={};self.zero={}
    def add(self,key,item):
        a=self.d.setdefault(key,[]);a.append(item);return len(a)-1
    def view(self,raw,target=None):
        self.b+=b'\0'*(-len(self.b)%4);v=dict(buffer=0,byteOffset=len(self.b),byteLength=len(raw))
        self.b.extend(raw)
        if target:v['target']=target
        return self.add('bufferViews',v)
    def acc(self,x,typ='VEC3',target=34962,bounds=False):
        x=np.ascontiguousarray(x)
        info=dict(bufferView=self.view(x.tobytes(),target),componentType={np.dtype('f'):5126,np.dtype('H'):5123,np.dtype('I'):5125}[x.dtype],type=typ,count=len(x))
        if bounds:info.update(min=x.min(0).tolist(),max=x.max(0).tolist())
        return self.add('accessors',info)
    def morph(self,x):
        n=len(x);active=np.flatnonzero(np.any(x!=0.,axis=1))
        if len(active)==0 and n in self.zero:return self.zero[n]
        info=dict(componentType=5126,type='VEC3',min=x.min(0).tolist(),max=x.max(0).tolist(),count=n)
        if len(active):
            assert n<65535
            index_view=self.view(active.astype('<u2').tobytes())
            value_view=self.view(x[active].astype('<f4').tobytes())
            info['sparse']={'count':int(len(active)),'indices':dict(componentType=5123,bufferView=index_view),'values':dict(bufferView=value_view)}
        else:
            info['bufferView']=self.view(bytes(n*12),34962)
        k=self.add('accessors',info)
        if len(active)==0:self.zero[n]=k
        return k
    def mat(self,name,g,patch=None,extras=None):
        surface=dict(baseColorFactor=[g*g,g*g,g*g,1.0],roughnessFactor=.76,metallicFactor=0.)
        info=dict(name=name,pbrMetallicRoughness=surface,doubleSided=True)
        if extras: info['extras']=extras
        if patch and patch.exists():
            if patch not in self.textures:
                buf=self.view(patch.read_bytes());image=self.add('images',dict(bufferView=buf,mimeType='image/png',name=patch.stem))
                self.textures[patch]=self.add('textures',dict(source=image))
            surface['baseColorTexture']=dict(index=self.textures[patch])
            info.update(alphaMode='MASK',alphaCutoff=.36)
        return self.add('materials',info)
    def node(self,name,**kw):
        i=self.add('nodes',dict(name=name,**kw))
        self.d['scenes'][0]['nodes'].append(i)
        return i
    def save(self,stem):
        self.d['buffers']=[dict(byteLength=len(self.b))]
        a=json.dumps(self.d,ensure_ascii=False,separators=(',',':'),allow_nan=False).encode()
        a+=b' '*(-len(a)%4);self.b+=b'\0'*(-len(self.b)%4)
        content=struct.pack('<4sII',b'glTF',2,28+len(a)+len(self.b))+struct.pack('<I4s',len(a),b'JSON')+a+struct.pack('<I4s',len(self.b),b'BIN\0')+self.b
        (OUT/(stem+'.glb')).write_bytes(content)
        print('written',stem,len(content),'materials',len(self.d['materials']),'acc',len(self.d['accessors']))
