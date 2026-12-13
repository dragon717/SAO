"""Independently sample the pattern, compute normals and write indexed GLB.

Only motion, inverse binds and the node hierarchy are shared with the Blender
version. The output carries none of that version's vertex buffers, normals,
weights, face targets, indices or modifiers. Both read the neutral eye chart.
"""
import copy
import json
import struct
import sys
from pathlib import Path
import figure
from figure.surface import DYES,ORIGIN,sub,cross,add,unit

def godot(v):return v[0],v[2],-v[1]

def read(path):
    f=path.read_bytes()
    tag,version,length,size,kind=struct.unpack_from('<4sIII4s',f)
    assert tag==b'glTF' and version==2 and kind==b'JSON' and length==len(f)
    data=json.loads(f[20:20+size])
    count,kind=struct.unpack_from('<I4s',f,20+size)
    assert kind==b'BIN\0'
    return data,memoryview(f)[28+size:28+size+count]

class Direct:
    def __init__(self,ref):
        seed,source=read(ref)
        d={k:copy.deepcopy(seed[k]) for k in ('scene','scenes','skins','nodes','animations')}
        d.update(asset=dict(version='2.0',generator='Windward sectional surfaces'),
                 bufferViews=[],accessors=[],meshes=[],materials=[])
        self.data=d
        self.stream=bytearray()
        views,accessors={},{}
        def copy_motion(idx):
            if idx in accessors:return accessors[idx]
            old=copy.deepcopy(seed['accessors'][idx])
            view=old['bufferView']
            assert not old.get('sparse')
            if view not in views:
                header=seed['bufferViews'][view]
                a=header.get('byteOffset',0)
                views[view]=self.view(source[a:a+header['byteLength']])
                if 'byteStride' in header:
                    d['bufferViews'][-1]['byteStride']=header['byteStride']
            old['bufferView']=views[view]
            accessors[idx]=len(d['accessors'])
            d['accessors'].append(old)
            return accessors[idx]
        for clip in d['animations']:
            for sample in clip['samplers']:
                for channel in ('input','output'):sample[channel]=copy_motion(sample[channel])
        for skin in d['skins']:
            skin['inverseBindMatrices']=copy_motion(skin['inverseBindMatrices'])
        self.bones={d['nodes'][j]['name']:i for i,j in enumerate(d['skins'][0]['joints'])}
        self.nodes={n['name']:n for n in d['nodes'] if 'mesh' in n}
        self.dyes={}
        for name,(rgb,m,r) in DYES.items():
            self.dyes[name]=len(d['materials'])
            d['materials'].append(dict(name=name,doubleSided=True,
                pbrMetallicRoughness=dict(baseColorFactor=[*rgb,1.],metallicFactor=m,roughnessFactor=r)))

        preview=(Path(__file__).parent/"figure/iris.png").read_bytes()
        d["images"]=[dict(name="Iris",mimeType="image/png",bufferView=self.view(preview))]
        d["textures"]=[dict(source=0)]
        eye=d["materials"][self.dyes["Sclera"]]["pbrMetallicRoughness"]
        eye.update(baseColorTexture=dict(index=0),baseColorFactor=[1.,1.,1.,1.])

    def view(self,raw):
        start=len(self.stream)
        self.stream.extend(raw)
        self.stream.extend(b'\0'*(-len(self.stream)%4))
        views=self.data['bufferViews']
        views.append(dict(buffer=0,byteOffset=start,byteLength=len(raw)))
        return len(views)-1

    def accessor(self,values,ctype='f',bounds=False):
        accessors=self.data['accessors']
        arity=len(values[0])
        fmt=struct.Struct('<'+ctype*arity)
        raw=bytearray(fmt.size*len(values))
        for i,v in enumerate(values):fmt.pack_into(raw,fmt.size*i,*v)
        key=dict(bufferView=self.view(raw),componentType={'f':5126,'H':5123,'I':5125}[ctype],
                 count=len(values),type='SCALAR' if arity==1 else 'VEC'+str(arity))
        if bounds:
            cols=list(zip(*values))
            key.update(min=list(map(min,cols)),max=list(map(max,cols)))
        accessors.append(key)
        return len(accessors)-1

    def surface(self,s):
        item=dict(name=s.name,primitives=[])
        self.nodes[s.name]['mesh']=len(self.data['meshes'])
        self.data['meshes'].append(item)
        if s.shapes:
            item.update(weights=[0.]*len(s.shapes),extras={'targetNames':list(s.shapes)})
        groups={}
        normals=[ORIGIN]*len(s.p)
        # Diagonal chosen by squared length to limit twisting in the direct cut.
        for mat,poly in zip(s.mats,s.polys):
            ids=groups.setdefault(mat,[])
            if len(poly)==4:
                a,b,c,d=poly
                ac=sum(x*x for x in sub(s.p[a],s.p[c]))
                bd=sum(x*x for x in sub(s.p[b],s.p[d]))
                if bd<ac:poly=(b,c,d,a)
            for t in range(2,len(poly)):
                a,b,c=poly[0],poly[t-1],poly[t]
                normal=cross(sub(s.p[b],s.p[a]),sub(s.p[c],s.p[a]))
                for j in (a,b,c):normals[j]=add(normals[j],normal)
                ids.extend((a,b,c))
        for mat,ids in groups.items():
            links={j:i for i,j in enumerate(dict.fromkeys(ids))}
            basis=[]
            for j in links:
                n=unit(normals[j])
                basis.append(godot(n if n!=ORIGIN else (0.,0.,1.)))
            weights=[]
            joints=[]
            for j in links:
                bind=s.bones[j]
                joints.append([self.bones[name] for name in bind]+[0]*(4-len(bind)))
                weights.append(list(bind.values())+[0.]*(4-len(bind)))
            primitive=dict(material=self.dyes[mat],mode=4,
                indices=self.accessor([(links[i],) for i in ids],'H' if len(links)<65535 else 'I'),
                attributes=dict(
                    POSITION=self.accessor([godot(s.p[i]) for i in links],bounds=True),
                    NORMAL=self.accessor(basis),
                    TEXCOORD_0=self.accessor([s.uv[i] for i in links]),
                    JOINTS_0=self.accessor(joints,'H'),
                    WEIGHTS_0=self.accessor(weights)))
            if s.shapes:
                primitive['targets']=[dict(POSITION=self.accessor(
                    [godot(deltas.get(i,ORIGIN)) for i in links],bounds=True))
                    for deltas in s.shapes.values()]
            item['primitives'].append(primitive)
        print(s.name,len(s.p),'points',sum(len(a)//3 for a in groups.values()),'triangles')

    def save(self,path):
        self.data['buffers']=[{'byteLength':len(self.stream)}]
        raw=json.dumps(self.data,ensure_ascii=False,separators=(',',':'),allow_nan=False).encode()
        raw+=b' '*(-len(raw)%4)
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('wb') as out:
            out.write(struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(self.stream),len(raw),b'JSON'))
            out.write(raw)
            out.write(struct.pack('<I4s',len(self.stream),b'BIN\0'))
            out.write(self.stream)

if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]
    contract=Path(sys.argv[1]) if len(sys.argv)>1 else root/'art/characters/field_swordsman.glb'
    dest=Path(sys.argv[2]) if len(sys.argv)>2 else root/'制作/角色/原野剑士·曲面.glb'
    if contract.resolve()==dest.resolve():raise SystemExit("Choose a separate comparison file")
    writer=Direct(contract)
    cast=figure.make(direct=True)
    assert set(writer.nodes)==set(cast.parts)
    for s in cast.parts.values():writer.surface(s)
    writer.save(dest)
    d,data=read(dest)
    ref,_=read(contract)
    assert {n['name'] for n in d['nodes']}=={n['name'] for n in ref['nodes']}
    assert len(d['skins'][0]['joints'])==53
    assert len(data)==d['buffers'][0]['byteLength']
    assert all(view['byteOffset']+view['byteLength']<=len(data) for view in d['bufferViews'])
    print(len(d['animations']),'clips',len(data),'bytes',dest)
