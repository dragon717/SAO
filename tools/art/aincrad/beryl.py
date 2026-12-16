"""Derive the internal half-spaces of the transfer crystal from the actual exported cut."""
from pathlib import Path
import json,os
import numpy as np
from scipy.spatial import ConvexHull
from static_cells import read_piece

root=Path(__file__).resolve().parents[3]
work=Path(os.environ.get('AINCRAD_WORK',root/'build/sky100'))/'game'

def facets():
    metadata=json.loads((work/'forum.json').read_text(encoding='utf-8'))
    p=next(p for p in metadata['pieces'] if p['tag']=='crystal')
    v=read_piece(np.memmap(work/'forum.meshbin',np.uint8,mode='r'),p)[0].astype('d')
    rows=[]
    for normal in ConvexHull(v).equations:
        if not any(np.linalg.norm(normal-n)<.00021 for n in rows):rows.append(normal)
    planes=np.array(rows)
    assert np.max(v@planes[:,:3].T+planes[:,3])<.0003
    assert np.max(planes[:,3])<0.
    out=root/'shaders/aincrad_prism.gdshaderinc'
    lines=['// Derived by tools/art/aincrad/beryl.py from the Y-up hull of the transfer crystal.',
           'const int FACETS=%d;'%len(planes),'const vec4 CUT[FACETS]=vec4[FACETS](']
    lines.append(',\n'.join('\tvec4(%.8f,%.8f,%.8f,%.8f)'%(x,y,z,-d) for x,y,z,d in planes))
    lines.append(');')
    out.write_text('\n'.join(lines)+'\n',encoding='utf-8')
    print(len(rows),'planes;',len(v),'surface vertices')
if __name__=='__main__':facets()

