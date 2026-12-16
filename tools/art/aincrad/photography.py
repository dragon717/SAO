"""Offline Metal camera for Blender's exterior, using sub-frame lens matrices and the film VDB cache."""
import sys,os,json,time,ctypes as C,subprocess,argparse
from pathlib import Path
import numpy as np,cv2
from PIL import Image
from transport import addr,ptr,OI,OC,processor,library,finish,lib,R,DIR

def dll():
    dest=lib/'exposure.dylib'
    source=DIR/'exposure.m'
    if not dest.exists() or dest.stat().st_mtime<source.stat().st_mtime:
        subprocess.run(['xcrun','clang','-O3','-fobjc-arc','-Wextra','-Wall','-dynamiclib',str(source),'-framework','Foundation','-framework','Metal','-o',str(dest)],check=True)
    t=C.CDLL(str(dest))
    u=C.c_uint
    t.film_open.argtypes=[C.c_char_p,ptr,ptr,u,ptr,u,ptr,ptr,u,u,ptr,u,u]
    t.film_bounce.argtypes=[ptr]
    t.film_shelter.argtypes=[ptr,ptr]
    t.film_draw.argtypes=[ptr,u,u,ptr,ptr]
    t.film_close.restype=None
    return t

def require(code):
    if code:raise RuntimeError('GPU renderer returned '+str(code))

def photographs(info,size):
    palette=info['images']
    d=np.full((1+len(palette),size,size,4),255,dtype=np.uint8)
    n=np.full_like(d,128)
    n[:,:,:,2:]=255
    model=np.zeros((len(info['materials']),4,4),np.float32)
    def channel(root,what,mode='RGB'):
        x=Image.open(root/(what+'.jpg')).convert(mode)
        if x.size!=(size,size):x=x.resize((size,size),Image.Resampling.LANCZOS)
        return np.asarray(x)
    for i,part in enumerate(info['materials']):
        model[i,0]=part['paint']+[part['rough']]
        model[i,1]=part['paint']+[part['power']]
        model[i,2]=part['scale']+[part.get('map',0),part['metal']]
        model[i,3]=[part['style'],part['normal'],0.,0.]
    for i,name in enumerate(palette,1):
        base=R/'sources'/name
        d[i,:,:,:3]=channel(base,'Diffuse')
        n[i,:,:,:2]=channel(base,'nor_gl')[:,:,:2]
        if (base/'Rough.jpg').exists():n[i,:,:,2]=channel(base,'Rough','L')
        if (base/'Displacement.jpg').exists():n[i,:,:,3]=channel(base,'Displacement','L')
    return d,n,model
def environment(info):
    # The sky map supplies the incident lighting only. The camera looks into a participating medium.
    path=R/'sources'/info['sky']/'sky.hdr'
    img=OI.ImageInput.open(str(path));assert img
    pixels=img.read_image(0,0,0,3,OI.FLOAT)
    img.close()
    rgb=cv2.resize(pixels,(1536,768),interpolation=cv2.INTER_AREA)
    sky=np.ones((768,1536,4),np.float16)
    sky[:,:,:3]=np.minimum(rgb,6.5)
    return sky
class Camera:
    def __init__(self,folder,setting):
        self.settings=setting
        self.folder=folder
        self.info=json.loads((folder/'geometry.json').read_text())
        self.lenses=json.loads((folder/'lenses.json').read_text())
        self.meta=json.loads((folder/'lights.json').read_text())
        self.sun=np.array(self.meta['sun']+[self.info['angular_radius']],dtype=np.float32)
        t=time.monotonic()
        self.render=dll()
        a=np.memmap(folder/'vertices.bin',np.float32,mode='r')
        b=np.memmap(folder/'attributes.bin',np.uint8,mode='r')
        count=self.info['triangles']
        assert a.size==count*9 and b.size==count*72
        d,n,model=photographs(self.info,setting.maps)
        sky=environment(self.info)
        require(self.render.film_open(str(DIR/'exposure.metal').encode(),addr(a),addr(b),count,addr(model),len(model),
                       addr(d),addr(n),setting.maps,len(d),addr(sky),sky.shape[1],sky.shape[0]))
        del a,b,d,n,model,sky
        print('Acceleration structure',round(time.monotonic()-t,3),'s',flush=True)
        x=self.constants(1821,setting.bounces)
        t=time.monotonic()
        require(self.render.film_bounce(addr(x)))
        print('Irradiance',round(time.monotonic()-t,3),'s',flush=True)
    def constants(self,f,samples):
        info=self.info;e=info['sun_energy']
        energy=[v*e for v in info['sun_colour']]+[info['azimuth']]
        s=self.settings
        optics=[s.width,s.height,samples,117.]
        params=[s.sky,s.reflectance,s.fill,s.clamp]
        constants=np.array([*np.array(self.lenses[str(f)]).reshape(12,4),self.sun,energy,optics,params],dtype=np.float32,order='C')
        assert constants.nbytes==256
        return constants
    def expose(self,f):
        s=self.settings
        a=np.empty((s.height,s.width,4),'f')
        depth=np.empty((s.height,s.width,1),'f')
        x=self.constants(f,s.samples)
        require(self.render.film_draw(addr(x),s.width,s.height,addr(a),addr(depth)))
        if not np.isfinite(a).all() or not np.any(a[:,:,3]>.5):raise ValueError('Empty or non-finite plate '+str(f))
        return a,depth
    def close(self):self.render.film_close()
class Air:
    def __init__(self,camera):
        self.camera=camera;self.settings=camera.settings
        m=self.m=library()
        water=np.memmap(lib/'water.u8',np.uint8,mode='r')
        detail=np.memmap(lib/'billow.u8',np.uint8,mode='r')
        shadow=np.empty((176,256,256,4),np.uint8)
        require(camera.render.film_shelter(addr(camera.sun),addr(shadow)))
        m.aerial_shadow.argtypes=[ptr];m.aerial_shadow.restype=None
        m.aerial_shadow(addr(shadow))
        print('Solar occlusion volume',int(np.count_nonzero(shadow[:,:,:,0])),'cells',flush=True)
        require(m.aerial_open(str(DIR/'aerial.metal').encode(),addr(water),addr(detail),addr(camera.sun),39))
    def combine(self,f,plate,depth):
        s=self.settings
        response=np.zeros_like(plate)
        constants=np.array([*self.camera.meta['cameras'][str(f)],self.camera.sun,[s.width,s.height,f,0],s.control,s.grade],np.float32,order='C')
        require(self.m.aerial_draw(s.width,s.height,addr(constants),addr(plate),addr(depth),addr(response)))
        return response
    def close(self):self.m.aerial_close()
def take(opts):
    cv2.setNumThreads(3)
    frames=[]
    for item in opts.frames.split(','):
        part=list(map(int,item.split(':')))
        if len(part)==1:frames.append(part[0])
        else:frames.extend(range(part[0],part[1]+1,part[2] if len(part)==3 else 1))
    opts.height=opts.width*9//16
    opts.out.mkdir(exist_ok=True,parents=True)
    display=processor()
    camera=Camera(opts.source,opts)
    air=None if opts.clear else Air(camera)
    def save(image,name):
        target=opts.out/(name+'.jpg')
        temp=opts.out/(name+'.partial.jpg')
        ok=cv2.imwrite(str(temp),image[:,:,::-1],[cv2.IMWRITE_JPEG_QUALITY,99,cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444])
        if not ok:raise OSError(str(target))
        temp.replace(target)
    try:
        for f in frames:
            target=opts.out/f'{f:04d}.jpg'
            if opts.resume and target.exists():
                with target.open('rb') as fp:
                    fp.seek(-2,2)
                    assert fp.read()==b'\xff\xd9'
                assert Image.open(target).size==(opts.width,opts.height)
                continue
            t=time.monotonic()
            a,z=camera.expose(f)
            r=time.monotonic()
            if opts.psf:
                # Distance-dependent loss of modulation at the film gate. Colour is
                # premultiplied by coverage; never introduce a black contour around it.
                sigma=max(.12,opts.psf*opts.width/3840.)
                inner=cv2.GaussianBlur(a,(0,0),sigma)
                outer=cv2.GaussianBlur(a,(0,0),sigma*2.41)
                blend=np.clip(.113+np.minimum(z,334.)*.00217,.18,.903)
                a+=blend*(inner-a)+.147*(outer-inner)
                del inner,outer,blend
            if opts.linear:
                np.savez(opts.out/f'{f:04d}.npz',rgba=a,depth=z)
            if opts.proof:
                gray=np.array([.18,.18,.18],np.float32)
                b=a.copy()
                b[:,:,:3]+=(1.-b[:,:,3:4])*gray
                save(finish(b,display,opts.exposure),f'raw-{f:04d}')
            output=air.combine(f,a,z) if air else a
            m=time.monotonic()
            if not np.all(np.isfinite(output)):raise FloatingPointError('Bad colour at '+str(f))
            image=finish(output,display,opts.exposure,opts.glare)
            save(image,f'{f:04d}')
            print('EXPOSE',f,opts.width,opts.height,'surface',round(r-t,3),'cloud',round(m-r,3),'total',round(time.monotonic()-t,3),flush=True)
            del image,a,z,output
    finally:
        if air:air.close()
        camera.close()
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--source',type=Path,required=True)
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--frames',default='1621,1719,1779,1856,1951,2024,2155')
    ap.add_argument('--width',type=int,default=1248)
    ap.add_argument('--samples',type=int,default=12)
    ap.add_argument('--bounces',type=int,default=18,help='Cosine weighted rays per mesh corner for indirect light')
    ap.add_argument('--maps',type=int,default=1024)
    ap.add_argument('--sky',type=float,default=.734)
    ap.add_argument('--reflectance',type=float,default=1.03)
    ap.add_argument('--fill',type=float,default=.124)
    ap.add_argument('--clamp',type=float,default=29.)
    ap.add_argument('--control',type=float,nargs=4,default=[.415,.000729,.735,.84])
    ap.add_argument('--grade',type=float,nargs=4,default=[2.54,.931,.798,0.])
    ap.add_argument('--exposure',type=float,default=-.16)
    ap.add_argument('--glare',type=float,default=.119)
    ap.add_argument('--psf',type=float,default=0.)
    for flag in ['linear','proof','clear','resume']:ap.add_argument('--'+flag,action="store_true")
    take(ap.parse_args())
