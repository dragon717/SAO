"""Seeded cumulus volumes for Blender. Uses SciPy and Blender's bundled OpenVDB binding."""
from pathlib import Path
import sys,os,math
import numpy as np
from scipy.ndimage import zoom,gaussian_filter
try:import openvdb as vdb
except ImportError:
    sys.path.append(os.environ.get('BLENDER_SITE','/Applications/Blender.app/Contents/Resources/5.2/python/lib/python3.13/site-packages'))
    import openvdb as vdb
out=Path(os.environ.get('AINCRAD_WORK','build/sky100'))/'library'
out.mkdir(parents=True,exist_ok=True)
def smooth(a,b,x):
    x=np.clip((x-a)/(b-a),0.,1.)
    return x*x*(3.-2.*x)
def generate(index,res):
    rng=np.random.default_rng(33001+index*93)
    dims=(res,int(res*.6875),int(res*.46875))
    x,y,z=[(i-n*.5)/res for i,n in zip(np.ogrid[tuple(slice(0,n) for n in dims)],dims)]
    x=x.astype('f');y=y.astype('f');z=z.astype('f')
    def noise(radius):
        a=np.int32(np.maximum(2,np.array(dims)/radius+.62))
        return zoom(rng.standard_normal(a,dtype=np.float32),np.divide(dims,a),order=1,mode='reflect',prefilter=False)
    scale=res/256.
    # Several overlapping turrets, each with a lower skirt. No repeated spherical meshes.
    billow=np.full(dims,-1.,dtype=np.float32)
    def puff(cx,cy,cz,r,aspect):
        seq=[]
        for d,n in zip((cx,cy,cz),dims):
            center=int(d*res+n*.5);w=int(r*res*1.73)+6
            seq.append(slice(max(0,center-w),min(n,center+w)))
        i,j,k=seq
        dx=(x[i]-cx)-(z[:,:,k]-cz)*.14
        dist=np.sqrt(dx*dx+((y[:,j,:]-cy)*1.037)**2+((z[:,:,k]-cz)/aspect)**2)
        part=billow[i,j,k]
        np.maximum(part,r-dist,out=part)
    for j in range(17):
        cx=rng.uniform(-.347,.347);cy=rng.uniform(-.188,.188)
        r=rng.uniform(.065,.139)
        cz=-.068+(1.-abs(cx)*2.)*rng.uniform(.028,.136)
        if index==2:cz*=.44
        puff(cx,cy,cz,r,.937)
        for k in range(9):
            t=rng.random()*math.tau
            dv=rng.uniform(.52,.96)
            puff(cx+math.cos(t)*r*dv,cy+math.sin(t)*r*dv,cz+r*rng.uniform(-.51,.93),r*rng.uniform(.156,.513),.951)
    base=-.109+noise(56*scale)*.0215
    billow=np.minimum(billow,(z-base)*1.36)
    # Shear progressively finer billows off the boundary, then soften the water content within them.
    for period,strength in [(47,.046),(23,.032),(12,.019),(6.3,.012),(3.14,.0074),(1.61,.0056)]:
        field=noise(period*scale)
        billow+=(field-.162*np.abs(field))*strength
    veil=noise(23*scale)
    m=smooth(-.019,.062,billow)*(np.clip(.67+.343*veil,.136,1.))
    m+=smooth(-.053,.017,billow)*.063*smooth(-.34,.77,noise(9*scale))
    window=(1.-smooth(.389,.494,np.abs(x)))*(1.-smooth(.26,.341,np.abs(y)))*(1.-smooth(.171,.229,np.abs(z)))
    m=gaussian_filter(m*window,.48)
    m=np.where(m<.004,.0,m).astype('f')
    if index==2:m*=.59
    vol=vdb.FloatGrid()
    vol.name='density';vol.gridClass=vdb.GridClass.FOG_VOLUME
    vol.saveFloatAsHalf=True
    vol.transform=vdb.createLinearTransform(voxelSize=1./res)
    vol.copyFromArray(np.ascontiguousarray(m),ijk=tuple(-(d//2) for d in dims))
    vol.pruneInactive()
    dest=out/('cloud-%02d.vdb'%index)
    vdb.write(str(dest),grids=[vol])
    print(dest.name,vol.activeVoxelCount(),dest.stat().st_size,flush=True)
if __name__=='__main__':
    for i,n in enumerate((304,272,256)):generate(i,n)

