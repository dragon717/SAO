"""Bake the licensed animation-only GLBs into local joint tracks. Metres, 30 Hz."""
from pathlib import Path
from scipy.spatial.transform import Rotation
import json,struct,sys
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
CLIPS=('Idle_relaxed','Idle_talking','Idle_with_a_sword','Walk_forwards','Walk_carrying','Run_jog_forwards','Run_sprint','Sword_slash','Block_with_the_sword','Dodge_roll','Hit_knockback','Action_pick_up_from_a_table')
BONES=['pelvis','spine_01','spine_02','spine_03','neck_01','Head','head_leaf']
BONES+=[base+'_'+side for side in ('l','r') for base in ('thigh','calf','foot','ball','clavicle','upperarm','lowerarm','hand','index_01','middle_01','pinky_01','thumb_02')]
def motion(name):
    f=(ROOT/'Design/Animation/Quaternius'/(name+'.glb')).read_bytes()
    assert f[:4]==b'glTF' and struct.unpack_from('<I',f,8)[0]==len(f)
    off=struct.unpack_from('<I',f,12)[0]+20
    g=json.loads(f[20:off]);raw=f[off+8:]
    nodes=g['nodes'];anim=g['animations'][0]
    def values(i):
        a=g['accessors'][i];v=g['bufferViews'][a['bufferView']]
        assert a['componentType']==5126 and 'byteStride' not in v
        c={'VEC3':3,'VEC4':4,'SCALAR':1}[a['type']]
        return np.frombuffer(raw,dtype='<f4',offset=v.get('byteOffset',0)+a.get('byteOffset',0),count=c*a['count']).reshape(-1,c)
    channels={}
    for ch in anim['channels']:
        target=ch['target'];sampler=anim['samplers'][ch['sampler']]
        times=values(sampler['input'])[:,0]
        track=values(sampler['output']);assert len(track)==len(times)
        channels[target['node'],target['path']]=track
    assert np.max(np.abs(times-np.arange(len(times))/30.))<.0001
    result={}
    def walk(i,p):
        n=nodes[i]
        x=np.zeros((len(times),4,4));x[:,3,3]=1.
        def read(key,default):
            return channels.get((i,key),np.broadcast_to(np.array(n.get(key,default)),(len(times),len(default))))
        x[:,:3,:3]=Rotation.from_quat(read('rotation',[0,0,0,1])).as_matrix()*read('scale',[1,1,1])[:,None,:]
        x[:,:3,3]=read('translation',[0,0,0])
        frame=p@x
        if 'name' in n:result[n['name']]=frame
        for j in n.get('children',[]):walk(j,frame)
    for i in g['scenes'][0]['nodes']:walk(i,np.eye(4))
    return times,result

def bake(dest):
    dest.parent.mkdir(parents=True,exist_ok=True)
    with dest.open('wb') as output:
        output.write(struct.pack('<4sII',b'AP01',len(CLIPS),len(BONES)+2))
        for name in CLIPS:
            t,track=motion(name)
            joints=np.stack([track[b][:,:3,3] for b in BONES],axis=1)
            # Local forward in these GLBs is +Z. armature +X is the left side.
            def game(v):return v[...,[0,2,1]]*np.array([-1.,1.,1.])
            joints=game(joints)
            start=joints[0,0].copy();end=joints[-1,0].copy()
            path=start+(end-start)*np.linspace(0.,1.,len(t))[:,None]
            if name=='Dodge_roll':
                f=np.clip((t/t[-1]-.18)/.57,0.,1.)
                path=start+(end-start)*(f*f*(3-2*f))[:,None]
            joints[:,:,:2]-=path[:,None,:2]
            rot=track['Head'][:,:3,:3]
            right=game(-rot[:,:,0])
            up=game(rot[:,:,1]*np.cos(.268)-rot[:,:,2]*np.sin(.268))
            data=np.concatenate([joints,right[:,None],up[:,None]],axis=1)
            assert data.shape==(len(t),33,3) and np.all(np.isfinite(data))
            output.write(struct.pack('<Ifff',len(t),t[-1],end[0]-start[0],end[1]-start[1]))
            output.write(data.astype('<f4').tobytes())
            print(name,len(t),'root travel',round(np.linalg.norm((end-start)[:2]),3))
if __name__=='__main__':
    bake(Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'Art/People/Motion.bin')
