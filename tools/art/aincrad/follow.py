"""Render a populated Blender scene with the film camera. All poses are evaluated before rendering;
only scene state is interpolated at shutter times. Full-size pixels are written directly at the gate.
"""
from pathlib import Path
import os,sys,math,json,time,argparse,ctypes as C,subprocess
import cv2,numpy as np
from PIL import Image
from transport import ptr,addr,DIR,lib,R,finish,processor
from photography import environment,require

def library():
    src=DIR/'walk.m';path=lib/'walk.dylib'
    if not path.exists() or src.stat().st_mtime>path.stat().st_mtime:
        subprocess.run(['xcrun','clang','-O3','-fobjc-arc','-Wall','-Wextra','-dynamiclib',str(src),'-framework','Foundation','-framework','Metal','-o',str(path)],check=True)
    m=C.CDLL(str(path))
    m.walk_open.argtypes=[C.c_char_p,ptr,ptr]
    m.walk_pose.argtypes=[ptr,ptr,ptr]
    m.walk_expose.argtypes=[ptr,C.c_uint,C.c_uint,ptr,C.c_uint]
    m.walk_close.restype=None
    return m
def texture_atlas(layers,n):
    from hashlib import sha1
    token=sha1(json.dumps(layers,sort_keys=True,ensure_ascii=False).encode()).hexdigest()[:13]
    folder=lib/'maps'
    folder.mkdir(exist_ok=True,parents=True)
    name=folder/(token+'-'+str(n)+'.bin')
    shape=(2,len(layers),n,n,4)
    if name.exists() and name.stat().st_size==np.prod(shape):
        return np.memmap(name,np.uint8,mode='r',shape=shape)
    draft=name.with_suffix('.writing')
    out=np.memmap(draft,np.uint8,mode='w+',shape=shape)
    def sample(path,grayscale=False):
        with Image.open(R/path) as im:
            im=im.convert('L' if grayscale else 'RGB')
            if im.size!=(n,n):im=im.resize((n,n),Image.Resampling.LANCZOS)
            return np.asarray(im)
    for k,row in enumerate(layers):
        c=out[0,k];r=out[1,k]
        c[:]=255
        r[:]=128;r[:,:,2]=255
        if 'Diffuse' in row:c[:,:,:3]=sample(row['Diffuse'])
        if 'Alpha' in row:
            with Image.open(R/row['Alpha']) as im:
                x=np.asarray(im)
                if x.ndim==3:x=x[:,:,0]
                x=np.uint8(x.astype('f')*(255./65535. if x.max()>255 else 1.))
                c[:,:,3]=np.asarray(Image.fromarray(x).resize((n,n),Image.Resampling.LANCZOS))
        if 'nor_gl' in row:r[:,:,:2]=sample(row['nor_gl'])[:,:,:2]
        if 'Rough' in row:r[:,:,2]=sample(row['Rough'],True)
        if 'arm' in row:
            arm=sample(row['arm'])
            r[:,:,2]=arm[:,:,1]
            if not row.get('Alpha'):
                c[:,:,:3]=np.uint8(c[:,:,:3]*(.62+.38*arm[:,:,:1]/255.))
        if 'Displacement' in row:r[:,:,3]=sample(row['Displacement'],True)
    out.flush()
    del c,r,out
    draft.replace(name)
    return np.memmap(name,np.uint8,mode='r',shape=shape)
def hermite(values,t):
    i=math.floor(t)
    v=t-i
    i0=max(i-1,0);i3=min(i+2,len(values)-1)
    a=values[i];b=values[i+1]
    return (a*(1.-v*v*(3.-2.*v))+b*(v*v*(3.-2.*v))+.5*v*((1.-v)**2*(b-values[i0])+v*(v-1.)*(values[i3]-a)))
# Loss of lime, wet feet, kiln batches, soot, iron scale. These are applied to
# exposed buildings; still-life and landscape units have their own close-ups.
MASONRY={
    1:['Rampart','Blocks','Wall','Marl','Ashlar','Sill · tufa','Plaster'],
    2:['Slates','Shingle','Tavern roof'],
    3:['Black iron','Iron bead','Patina'],
    4:['Sawn','Board · front edge'],
}
def building_layers(materials,shot):
    if shot not in (3,4,6,7):return {}
    roles={name:idx for idx,names in MASONRY.items() for name in names}
    return {i:roles[v['name']] for i,v in enumerate(materials) if v['name'] in roles and v['params'][3][0]==1}
def meadow_shelter(models,meta,dynamic):
    """Bend and crop mid-distance tussocks on the tangent plane of their own
    roots. Clumps that share soil and wind exposure respond together. No
    screen coordinates, discontinuous motion or changes to the camera."""
    selected=np.array([name.startswith('Wind on the rise') for name in meta['objects']])
    selected[dynamic]=False
    idx=np.flatnonzero(selected)
    if not len(idx):return
    inst=models[idx,:3,:]
    x,y=inst[:,0,3].astype('d'),inst[:,1,3].astype('d')
    def smooth(t):
        q=np.clip(t,0.,1.);return q*q*(3.-2.*q)
    def basin(x,y,scale,seed):
        u=x/scale;v=y/scale
        lo=np.floor(u);hi=np.floor(v)
        m=smooth(u-lo);n=smooth(v-hi)
        def at(dx,dy):
            return np.mod(np.sin((lo+dx)*127.134+(hi+dy)*327.17+2.77*seed)*34791.767,.999999)
        return (at(0,0)*(1-m)+at(1,0)*m)*(1-n)+(at(0,1)*(1-m)+at(1,1)*m)*n
    damp=basin(x,y,29.67,19)
    tufts=basin(x+7.6*damp,y-6.23*damp,8.31,17)
    herb=basin(x-3.4*tufts,y+damp,2.83,7)
    fine=basin(x,y,.74,3)
    grazing=.315*damp+.361*tufts+.224*herb+.1*fine
    fringe=smooth((grazing-.337)/.236)
    growth=.205+.773*fringe+.387*(herb-.27)+.171*(fine-.27)
    stretch=.721+.241*fringe+.222*tufts
    shear=.556*(tufts-.5)+.29*(herb-.4)
    theta=1.86*(tufts-.5)+1.341*(herb-.5)+.9*(fine-.5)
    c=np.cos(theta)[:,None];s=np.sin(theta)[:,None]
    u,v,h=(inst[:,:,j] for j in range(3))
    # A rotation around the root normal preserves contact on sloping ground.
    models[idx,:3,0]=(c*u+s*v)*stretch[:,None]
    models[idx,:3,1]=(-s*u+c*v)*(.768+.261*fringe+.249*fine)[:,None]
    height=h*np.maximum(.171,growth)[:,None]
    height[:,:2]+=np.stack((shear,.83*(damp-.46)),axis=1)*height[:,2,None]
    models[idx,:3,2]=height
    print('MEADOW',len(idx),'clumps,',int(np.sum(growth<.31)),'grazed',flush=True)

class Capture:
    def __init__(self,folder,args):
        start=time.monotonic()
        self.args=args
        self.dir=folder
        self.meta=meta=json.loads((folder/'scene.json').read_text())
        self.unit=meta['shot']
        with np.load(folder/'animation.npz') as npz:
            self.motion={k:npz[k] for k in npz.files}
        anim=self.motion
        # Camera-range culling is discontinuous outside an edit. Shutter sampling
        # always uses the nearest active pose on each side of the cut.
        for k,j in ((0,1),(-1,-2)):
            jump=np.linalg.norm(anim["poses"][k,:,:,3]-anim["poses"][j,:,:,3],axis=1)>50.
            anim["poses"][k,jump]=anim["poses"][j,jump]
        geo=np.array(meta['groups'],np.uint32)
        materials=np.array([e['params'] for e in meta['materials']],np.float32)
        assert materials.shape==(len(meta['materials']),5,4)
        for index,group in building_layers(meta['materials'],self.unit).items():materials[index,4,2]=group
        self.models=np.zeros((meta['instances'],5,4),np.float32)
        self.models[:,:3]=anim['matrices']
        self.models[:,3]=anim['attrs']
        mesh=anim['mesh']
        self.models[:,4,0]=mesh
        self.models[:,4,1:]=geo[mesh][:,[0,1,5]]
        if len(anim['dynamic']):self.models[anim['dynamic'],:3]=anim['poses'][0]
        if args.shelter:
            assert self.unit in (8,11)
            meadow_shelter(self.models,meta,anim['dynamic'])
        self.m=library()
        def data(name):
            p=folder/(name+'.bin')
            if not p.stat().st_size:return np.zeros(1,np.float32)
            return np.memmap(p,dtype=np.float32,mode='r')
        atlas=texture_atlas(meta['maps'],args.maps)
        sky=environment(meta)
        v=data('xyz');indices=data('indices');attributes=data('attributes');deltas=data('morph')
        arrays=[geo,v,indices,attributes,deltas,materials,atlas[0],atlas[1],sky]
        layout=np.array([meta['vertices'],meta['triangles'],len(geo),len(mesh),
            int((folder/'morph.bin').stat().st_size//12),meta['weights'],len(materials),len(atlas[0]),args.maps,sky.shape[1],sky.shape[0],len(meta['lights'])],dtype=np.uint32)
        pointers=np.array([a.ctypes.data for a in arrays],dtype=np.uintp)
        assert v.size==3*layout[0] and indices.size==3*layout[1] and attributes.size==18*layout[1]
        assert np.all(geo[:,0]+geo[:,2]<=meta['vertices'])
        require(self.m.walk_open(str(DIR/'walk.metal').encode(),addr(layout),addr(pointers)))
        self.start=meta['start']
        self.end=meta['end']
        self.opening=meta['shutter'] if args.shutter is None else args.shutter
        self.first=True
        print('SET',self.unit,meta['start'],meta['end'],'resident',round(time.monotonic()-start,3),flush=True)
    def close(self):self.m.walk_close()
    def pose(self,t):
        v=self.motion
        A=self.models
        A[v['dynamic'],:3]=hermite(v['poses'],t)
        keys=np.ascontiguousarray(hermite(v['weights'],t),np.float32)
        lamps=np.ascontiguousarray(hermite(v['lights'],t),np.float32)
        if not np.isfinite(A).all() or not np.isfinite(keys).all():raise ValueError('Nonfinite scene matrices')
        require(self.m.walk_pose(addr(A),addr(keys),addr(lamps)))
    def image(self,f):
        s=self.args
        v=self.motion
        meta=self.meta
        assert self.start<=f<=self.end
        k=f-self.start+1
        film=np.zeros((s.height,s.width,4),np.float32)
        result=film if s.steps==1 else np.empty_like(film)
        ptr=addr(result)
        haze=meta['shot']>=8
        daylight=[a*s.sun for a in meta['sunlight']]
        density=(.00116 if haze else .00119) if s.density is None else s.density
        sam=s.samples//s.steps
        assert sam*s.steps==s.samples
        for q in range(s.steps):
            a=k+self.opening*(q/s.steps-.5)
            b=k+self.opening*((q+1)/s.steps-.5)
            self.pose(.5*(a+b))
            # The camera moves continuously across each exposure. Rigid and deformed
            # geometry are evaluated in multiple time slices when a shot needs it.
            begin=hermite(v['lens'],a);end=hermite(v['lens'],b)
            if s.fstop:begin[2,3]*=s.fstop;end[2,3]*=s.fstop
            seed=(137+q*133599+int(s.dither)*f*3711)%16000000
            control=np.array([*begin,*end,meta['sun']+[meta['radius']],daylight+[2. if s.shelter else 1.],
                [s.width,s.height,sam,self.unit],[meta['skylight']*s.sky,density,f/24.,meta['rotation']],
                meta['soil'],[s.exposure,s.bounce,s.fill,s.clamp],[seed,len(meta['lights']),s.dither,s.debug],[s.practicals,s.steps,(meta.get('naturals') or [0])[0],len(meta.get('naturals',()))]],np.float32)
            assert control.nbytes==256
            require(self.m.walk_expose(addr(control),s.width,s.height,ptr,s.band))
            if s.steps>1:
                if q==0:film[:]=result
                else:film+=result
        if s.steps>1:film*=np.float32(1./s.steps)
        if not np.all(np.isfinite(film)):raise FloatingPointError(f)
        return film,float(v['lens'][k,3,3])+s.exposure
def main(args):
    cv2.setNumThreads(3)
    args.height=args.width*9//16
    args.out.mkdir(exist_ok=True,parents=True)
    display=processor()
    from concurrent.futures import ThreadPoolExecutor
    saves=ThreadPoolExecutor(max_workers=1)
    pending=None
    def write_frame(dest,data,exposure):
        picture=finish(data,display,exposure,args.glare)
        tmp=dest.with_suffix('.partial.jpg')
        ok=cv2.imwrite(str(tmp),picture[:,:,::-1],[cv2.IMWRITE_JPEG_QUALITY,99,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
        if not ok:raise OSError(str(dest))
        tmp.replace(dest)
    take=Capture(args.source,args)
    noise=None
    if args.clean:
        from emulsion import Grain
        noise=Grain(args.width,args.height,args.device)
    try:
        nums=[]
        for term in args.frames.split(','):
            if term=='all':
                nums+=list(range(take.start,take.end+1));continue
            seq=list(map(int,term.split(':')))
            if len(seq)==1:nums+=seq
            else:nums+=list(range(seq[0],seq[1]+1,seq[2] if len(seq)==3 else 1))
        for f in nums:
            t=time.monotonic()
            dest=args.out/f'{f:04d}.jpg'
            if args.resume and dest.exists():
                assert Image.open(dest).size==(args.width,args.height)
                with dest.open('rb') as fp:
                    fp.seek(-2,2);assert fp.read()==b'\xff\xd9'
                continue
            data,exposure=take.image(f)
            mid=time.monotonic()
            if args.linear:np.save(args.out/f'{f:04d}.npy',data.astype('f2'))
            if args.debug:
                print('range',np.percentile(data[::4,::4,0],[0,10,50,98,100]),'depth',np.percentile(data[::4,::4,3],[.0,50,99.]),flush=True)
            if noise:noise.apply(data,args.clean)
            if pending is not None:pending.result()
            pending=saves.submit(write_frame,dest,data,exposure)
            print('CAMERA',f,args.width,args.height,args.samples,'samples',round(mid-t,3),'total',round(time.monotonic()-t,3),flush=True)
            del data
        if pending is not None:pending.result()
    finally:
        saves.shutdown(wait=True)
        take.close()
        if noise:noise.close()
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--source',required=True,type=Path);ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--frames',default='all')
    ap.add_argument('--shutter',type=float)
    ap.add_argument('--density',type=float)
    for name,default in [('width',1024),('samples',16),('maps',768),('steps',1),('band',128),('debug',0)]:
        ap.add_argument('--'+name,type=int,default=default)
    for name,default in [('sky',.92),('sun',1.),('fill',.102),('exposure',.0),('bounce',1.064),('clamp',11.),('glare',.087),
                         ('practicals',.53),('fstop',1.),('dither',0.),('clean',.0)]:
        ap.add_argument('--'+name,type=float,default=default)
    ap.add_argument('--device',type=int,default=5)
    ap.add_argument('--resume',action='store_true')
    ap.add_argument('--linear',action='store_true')
    ap.add_argument('--shelter',action='store_true')
    main(ap.parse_args())
