"""The non-cinematic parts of floor one. A metres-based relief and woodland census.

The same surveyed points drive Blender's off-axis woodland and streamed Godot
trees. Camera clearings and the two shorelines are excluded at source.
"""
import os,math
from pathlib import Path
import numpy as np

def smooth(a,b,x):
    t=np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)

def hash2(x,y,seed):
    a=(np.asarray(x,dtype=np.int64)*239411+np.asarray(y,dtype=np.int64)*278937+seed*1193).astype('u4')
    a^=a>>16;a*=np.uint32(0x7feb352d);a^=a>>15;a*=np.uint32(0x846ca68b);a^=a>>16
    return (a.astype('f8')*(2./4294967296.)-1.)

def noise(x,z,span,seed):
    a=seed*.671311
    u=(x*math.cos(a)-z*math.sin(a))/span+seed*.291
    v=(x*math.sin(a)+z*math.cos(a))/span-seed*.073
    i=np.floor(u).astype('i4');j=np.floor(v).astype('i4')
    u-=i;v-=j
    u=u*u*u*(10.+u*(6.*u-15.));v=v*v*v*(10.+v*(6.*v-15.))
    s=hash2(i,j,seed)*(1.-u)+hash2(i+1,j,seed)*u
    t=hash2(i,j+1,seed)*(1.-u)+hash2(i+1,j+1,seed)*u
    return s+(t-s)*v

def road(x,y):
    n=y-334.
    return x+(54.*np.sin(n*.0033)+84.*np.sin(n*.00161))*(1.-smooth(8180.,9110.,n))

def distance(x,y):
    return np.hypot(x,y-4800.)

def shape(x,y,old,water):
    # Keep the measured city, foreground plates, inlet offsets and all route anchors.
    mask=smooth(1010.,1680.,np.hypot(x+73.,y-532.))
    mask*=smooth(644.,1113.,np.hypot(x+736.,y-1390.))
    mask*=smooth(1.31,1.76,water)
    mask*=smooth(712.,1284.,np.hypot(x+31.,y-9461.))
    mask*=smooth(701.,986.,np.hypot(x,y+200.))
    # Warp the ridge axes before adding talus. A low north/south saddle makes the
    # walking route continuous even where the two long escarpments meet.
    a=x+139.*noise(x,y,387.,715)+51.*noise(x,y,147.,9187)
    b=y+187.*noise(x,y,561.,87153)+36.*noise(x,y,131.,218)
    plain=15.7+9.7*noise(a,b,691.,16)+6.91*noise(a,b,261.,37)+3.41*noise(a,b,134.,11)
    upland=1.-abs(noise(a,b,561.,236))
    ridge=upland**2*(.71+.33*noise(a,b,178.,816))
    mounting=smooth(2611.,4470.,y)*(1.-smooth(6790.,8890.,y))
    peak=plain+mounting*(8.4+36.*ridge+8.*noise(a,b,239.,29))
    peak+=noise(x,y,69.,1164)*3.31+1.67*noise(x,y,36.,123)+.73*noise(x,y,17.,151)
    peak=np.clip(peak,2.63,71.7)
    path_height=16.+7.1*noise(x*.11,y,286.,101)+7.3*mounting+1.71*noise(x*.12,y,79.,47)
    along=1.-smooth(5.,131.,abs(road(x,y)))
    peak=peak*(1.-along)+path_height*along
    return np.where(mask<1.e-8,old,old+(peak-old)*mask)

def woodlots():
    import fields as f
    rng=np.random.default_rng(91567)
    # A displaced lattice gives a minimum distance between the trunks. The shapes
    # of clearings depend on drainage, slope and elevation, never on a camera.
    x,y=np.meshgrid(np.arange(-4917.,4921.,7.67),np.arange(432.,9391.,7.67))
    x=x.ravel();y=y.ravel()
    x+=rng.uniform(-2.91,2.91,len(x));y+=rng.uniform(-2.91,2.91,len(y))
    reserve=(distance(x,y)<4893.)&(np.hypot(x+73.,y-532.)>762.)
    reserve&=np.hypot(x+736.,y-1390.)>518.
    reserve&=np.hypot(x+184.,y-9291.)>641.
    reserve&=(x<147.)|(x>3159.)|(y>3633.)|(y<1577.)
    reserve&=(abs(road(x,y))>8.7)
    west=x-(-736.-.473*(y-1390.)+7.31*np.sin((y-1390.)*.043))
    reserve&=(np.abs(west)>6.)|(y>1922.)
    x=x[reserve];y=y[reserve]
    z=f.sample(x,y)
    dx=f.sample(x+1.,y)-f.sample(x-1.,y)
    dy=f.sample(x,y+1.)-f.sample(x,y-1.)
    ok=(dx*dx+dy*dy<.946)&(z>2.98)
    x=x[ok];y=y[ok];z=z[ok]
    regional=noise(x,y,498.,87)
    wet=noise(x,y,223.,761)+.32*noise(x,y,114.,743)
    patch=.61*noise(x,y,89.,2391)+.37*noise(x,y,41.,528)+.19*noise(x,y,19.,5138)
    conifer=(z*.013+.31*noise(x,y,313.,56))
    shade=regional*.42+wet*.48+patch*.67+.21*(x< -317)+.14*(z>31.)
    shade-=.31*((y<2000.)&(x>113.))
    chance=smooth(.17,.791,shade)*.743
    ok=(rng.random(len(x))<chance)
    x=x[ok];y=y[ok];z=z[ok];conifer=conifer[ok];wet=wet[ok]
    genus=np.where(rng.random(len(x))<np.clip(conifer,.11,.976),2.,rng.integers(0,2,len(x)))
    height=(8.17+1.487*wet+2.31*(genus==2))*rng.uniform(.53,1.38,len(x))
    turn=rng.uniform(-math.pi,math.pi,len(x))
    # XYZ in Godot metres, height, bearing, species, canopy width ratio, ambient tint.
    out=np.stack((x,z-.073,334.-y,height,turn,genus,rng.uniform(.681,1.21,len(x)),rng.uniform(.717,1.12,len(x))),axis=1)
    order=np.lexsort((np.floor(out[:,2]/128),np.floor(out[:,0]/128)))
    return out[order].astype('<f4')

def save(path):
    v=woodlots()
    assert len(v)>4000 and np.isfinite(v).all()
    assert v[:,1].min()>=0. and (v[:,1]+v[:,3]).max()<95.
    path.parent.mkdir(exist_ok=True,parents=True)
    v.tofile(path)
    print('Woodland',len(v),'trees, maximum crown',float((v[:,1]+v[:,3]).max()))
    return v

if __name__=='__main__':
    here=Path(os.environ.get('AINCRAD_WORK',Path(__file__).resolve().parents[3]/'build/sky100'))
    save(here/'game/woodlots.f32')

