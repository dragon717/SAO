"""Serialize UE editor snapshots for the standalone C++ fitting stage."""
from pathlib import Path
import numpy as np, json, struct,sys
def write_part(source, dest):
    data=json.loads(source.read_text())
    version=1
    k=len(data['bones']);p=len(data['vertices']);t=len(data['triangles'])
    remap={v[0]:i for i,v in enumerate(data['vertices'])}
    with dest.open("wb") as f:
        f.write(struct.pack("<5I",0x4d485331,version,k,p,t))
        for name,parent,b in data['bones']:
            key=name.encode('utf8')
            f.write(struct.pack("<ih",parent,len(key)));f.write(key)
            f.write(struct.pack("<10f",*b))
        for _,x,y,z,weights in data['vertices']:
            f.write(struct.pack("<3fH",-x*.01,y*.01,z*.01,len(weights)))
            for i,w in weights:f.write(struct.pack('<Hf',i,w))
        out=np.array([(m,remap[a],remap[b],remap[c]) for m,a,b,c in data['triangles']],dtype='<u4')
        out.tofile(f)
if __name__=='__main__':
    raw=Path(sys.argv[1]);tmp=Path(sys.argv[2]);tmp.mkdir(exist_ok=True,parents=True)
    for file in sorted(raw.glob('*.json')):
        if not file.stem.endswith(('Head','Body')):continue
        dest=tmp/(file.stem+'.mhs')
        if dest.exists() and dest.stat().st_mtime>file.stat().st_mtime:continue
        write_part(file,dest)
        print(file.name,dest.stat().st_size)
