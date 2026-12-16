"""Conservative swept-volume checks with the actual exported camera and moving blade geometry."""
from pathlib import Path
import json,sys,argparse
import numpy as np
def sample(paths,steps=64):
    k=np.arange(0,len(paths)-3+1/steps,1/steps)+1
    i=np.minimum(k.astype(int),len(paths)-3)
    t=(k-i).reshape((-1,)+(1,)*(paths.ndim-1))
    a,b,c,d=[paths[i+j] for j in (-1,0,1,2)]
    return .5*(2*b+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t**3)
def audit(folder):
    meta=json.loads((folder/'scene.json').read_text())
    data=np.load(folder/'animation.npz')
    eyes=sample(data['lens'][:,0,:3].astype('f8'))
    verts=np.memmap(folder/'xyz.bin',np.float32,mode='r').reshape(-1,3)
    log=[]
    for idx,name in enumerate(meta['objects']):
        if 'rotor' not in name.lower():continue
        first,_,count=meta['groups'][data['mesh'][idx]][:3]
        p=verts[first:first+count]
        frame=data['matrices'][idx]
        scale=np.linalg.norm(frame[:,:3],axis=0)
        # This is larger than the blade at every azimuth and time. It includes
        # ropes, manila lashings and the corners of the billowing canvas.
        radius=np.hypot(p[:,0],p[:,2]).max()*max(scale[0],scale[2])
        thickness=np.abs(p[:,1]).max()*scale[1]
        relative=eyes-frame[:,3]
        x,y,z=relative.T
        gap=np.hypot(np.maximum(0.,np.hypot(x,z)-radius),np.maximum(0.,abs(y)-thickness))
        k=int(np.argmin(gap))
        log.append(dict(rotor=name,frame=meta['start']+k/64,clearance_m=round(float(gap[k]),4),
                        envelope_m=round(float(radius),4),half_depth_m=round(float(thickness),4)))
    if not log:raise RuntimeError('No blades found in export')
    print(json.dumps(log,indent=2,ensure_ascii=False))
    return log
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('scene',type=Path);p.add_argument('--out',type=Path)
    s=p.parse_args()
    record=audit(s.scene)
    if s.out:s.out.write_text(json.dumps(record,indent=2,ensure_ascii=False))
    if min(q['clearance_m'] for q in record)<.8:sys.exit('Below safety distance')
