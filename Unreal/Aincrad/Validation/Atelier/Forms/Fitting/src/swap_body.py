"""Package the C++ body stream. All non-body buffer data and the joint table are preserved."""
from pathlib import Path
import sys,struct,json,hashlib,numpy as np
def replace(src,dst,packet):
    data=Path(src).read_bytes()
    size=struct.unpack_from('<I',data,12)[0]
    doc=json.loads(data[20:20+size]);offset=28+size
    binary=bytearray(data[offset:offset+doc['buffers'][0]['byteLength']])
    m=next(m for m in doc['meshes'] if m['name']=='Body')
    assert len(m['primitives'])==1 and len(doc['buffers'])==1
    prim=m['primitives'][0]
    with open(packet,'rb') as f:
        nv,nt=struct.unpack('II',f.read(8))
        point=np.fromfile(f, dtype=np.dtype([('POSITION','f',3),('NORMAL','f',3),('JOINTS_0','H',4),('WEIGHTS_0','f',4)]),count=nv)
        tri=np.fromfile(f,dtype='H').reshape(-1,3)
    assert nt==len(tri) and tri.max()<nv and (abs(point['WEIGHTS_0'].sum(1)-1.)<1.e-5).all()
    assert np.isfinite(point['POSITION']).all() and np.isfinite(point['NORMAL']).all()
    sides=np.stack((tri,np.roll(tri,1,axis=1)),axis=-1).reshape(-1,2)
    edges,c=np.unique(np.sort(sides,1),axis=0,return_counts=True)
    assert sum(c==1)==26 and c.max()==2 and nv-len(edges)+nt==1
    old=set()
    def swap(k,a):
        rec=doc['accessors'][k];view=doc['bufferViews'][rec['bufferView']]
        old.add(rec['bufferView'])
        raw=a.tobytes()
        binary.extend(bytes(-len(binary)%4))
        rec['count']=len(a);view.update(byteOffset=len(binary),byteLength=len(raw));binary.extend(raw)
        if 'min' in rec or 'max' in rec:rec.update(min=np.atleast_1d(a.min(0)).tolist(),max=np.atleast_1d(a.max(0)).tolist())
    for key,acc in prim['attributes'].items():swap(acc,point[key])
    swap(prim['indices'],tri.ravel())
    old_bin=data[offset:];out=bytearray()
    frozen=hashlib.sha256()
    for i,view in enumerate(doc['bufferViews']):
        start,sz=view.get('byteOffset',0),view['byteLength']
        block=binary[start:start+sz]
        assert len(block)==sz
        if i not in old:
            assert block==old_bin[start:start+sz]
            frozen.update(block)
        out.extend(bytes(-len(out)%4))
        view['byteOffset']=len(out);out.extend(block)
    doc['buffers'][0]['byteLength']=len(out)
    out.extend(bytes(-len(out)%4))
    a=json.dumps(doc,separators=(',',':'),ensure_ascii=False,allow_nan=False).encode();a+=b' '*(-len(a)%4)
    blob=struct.pack('<4sII',b'glTF',2,len(a)+len(out)+28)+struct.pack('<I4s',len(a),b'JSON')+a+struct.pack('<I4s',len(out),b'BIN\0')+out
    Path(dst).write_bytes(blob)
    print(src,nv,nt,'non-body streams unchanged',frozen.hexdigest())
if __name__=='__main__':
    for s in sys.argv[1:]:replace('frozen/'+s+'.glb','glb/'+s+'.glb','build/'+s+'.body')
