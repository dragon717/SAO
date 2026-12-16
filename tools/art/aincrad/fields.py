"""The single floor atlas. East X and north Y are measured from the transfer stone.
Raster row zero corresponds to Godot Z=-9600. Resolution 16 m; close shots use additional microrelief.
"""
from pathlib import Path
import numpy as np
import os
root=Path(__file__).resolve().parents[3]
cache=Path(os.environ.get("AINCRAD_WORK",str(root/'build/sky100')))
OFF=334.
CENTRE=(0.,4800.)
RADIUS=5000.
LAB=(0.,9636.)
LAKE=(1040.,2312.)
LAKE_LEVEL=3.
PASS=(-736.,1390.)
GRASS=(-73.,532.)
MILL=(-186.,9287.)
N=641
STEP=16.
def step(a,b,x):
    q=np.clip((x-a)/(b-a),0,1);return q*q*(3-2*q)
def lerp(a,b,t):return a+(b-a)*t
def fieldnoise(x,y,s,phase=0):
    x=x/s+phase;y=y/s-phase*.74
    return (.47*np.sin(1.27*x+.74*y+phase)+.33*np.cos(1.072*y-1.43*x+1.8)
            +.24*np.sin(x*.42+y*1.63+.73*np.cos(.31*x-.78*y)))
def terrain(x,y):
    x,y=np.asarray(x),np.asarray(y)
    r=np.hypot(x,y+200.)
    hv=fieldnoise(x,y,470.,2.1)
    u=x+31*fieldnoise(x,y,65,4.71)
    v=y+43*fieldnoise(x,y,94,.34)
    lake=np.hypot((u-LAKE[0])/813.,(v-LAKE[1])/528.)
    lake2=np.hypot((u-1886)/551.,(v-2950.)/385.)
    lake3=np.hypot((u-2306)/642.,(v-2078.)/399.)
    water=np.minimum(np.minimum(lake,lake2),lake3)
    hills=fieldnoise(x,y,194.,.9)+fieldnoise(x,y,76.,-.137)*.552+fieldnoise(x,y,39.,7.77)*.258+fieldnoise(x,y,22.,3.16)*.143
    wild=step(2918.,4176.,y)*(1.-step(8114,9466,y))
    ridge=fieldnoise(x,y,168.,3.8)
    terrace=(.32+np.abs(fieldnoise(u,v,408.,3.21))*.91)
    upland=np.abs(fieldnoise(x,y,174.,2.17))
    peaks=28*terrace*(1.-.61*upland)+26*ridge**2
    base=13.5+7.7*hv+10.7*hills+3.*fieldnoise(x,y,33.,1.95)
    base+=step(624.,1754.,y)*(5.+6.1*fieldnoise(x,y,128.,7.5))
    base=lerp(base,base*.85+peaks,wild)
    base=lerp(base,9.63+hills*5.2,step(8764.,9251.,y))
    base=lerp(base,np.maximum(1.65,LAKE_LEVEL+(water-1.)*34.),1.-step(.996,1.53,water))
    # Eroded islets intercept the camera's low approach to the lake and break up the far bank.
    for ix,iy,w,d,height in [(966.,1896.,46.,78.,8.1),(1089.,1932.,56.,45.,5.42),(1070.,2070.,139.,91.,15.7),
                                (1430.,2161.,84.,152.,25.),(702.,2035.,60.,95.,8.2),(1255.,1908.,61.,42.,6.12)]:
        radius=np.hypot((x-ix+5.*hv)/w,(y-iy+8.*hills)/d)
        base+=height*(1.-step(.0,1.23,radius))*(1.+.14*fieldnoise(x,y,28.,1.7))
    # A soft floor in the southern pasture instead of the flat plateau produced by
    # clamping negative elevations. Leave the town, stream connection and lake unchanged.
    prairie=(1.-step(.75,1.16,np.hypot((x-5.)/695.,(y-750.)/447.)))*step(533.,579.,y)
    pasture=4.7+5.39*fieldnoise(u,v,71.,2.13)+2.81*fieldnoise(x,y,35.,1.53)
    pasture+=3.31*np.sin((x+y)*.021+.44*np.cos(x*.036))
    low=2.78+np.logaddexp(pasture,base*.718)
    base=lerp(base,low,prairie)
    base=lerp(base,4.21+fieldnoise(x,y,45.,1.)*.78,1.-step(31.,122.,np.hypot(x-MILL[0],y-MILL[1])))
    base=lerp(base,0.,1.-step(156.,296.,np.hypot(x,y-LAB[1])))
    # Keep the town level; the apron joins the baked river valley at zero.
    base=np.clip(base,1.63,76.1)*step(500.,662.,r)
    base*=step(151.,302.,np.hypot(x,y-LAB[1]))
    base*=step(67.,208.,np.maximum(np.abs(x),np.abs(y-OFF)))
    from hinterland import shape
    return shape(x,y,base,water)
def grid():
    z,x=np.mgrid[-9600.:640.:641j,-5120.:5120.:641j]
    a=terrain(x,OFF-z).astype('<f4')
    return a
RASTER=None
def sample(x,y):
    global RASTER
    if RASTER is None:RASTER=grid()
    ix=np.clip((np.asarray(x)+5120.)/STEP,0.,639.999999)
    iz=np.clip((OFF-np.asarray(y)+9600.)/STEP,0.,639.999999)
    u=np.int32(np.floor(ix));v=np.int32(np.floor(iz))
    a=ix-u;b=iz-v
    h0=RASTER[v,u];h1=RASTER[v,u+1];h2=RASTER[v+1,u];h3=RASTER[v+1,u+1]
    return np.where(a+b<1.,h0+(h1-h0)*a+(h2-h0)*b,h3+(h2-h3)*(1.-a)+(h1-h3)*(1.-b))
if __name__=='__main__':
    folder=cache/'game';folder.mkdir(parents=True,exist_ok=True)
    a=grid()
    assert np.isfinite(a).all() and a.max()<90 and a.min()>=0 and sample(*LAB)==0
    assert sample(*LAKE)<LAKE_LEVEL and not any(sample(i,0) for i in range(-401,402,8))
    a.tofile(folder/'floor.f32')
    print('Height range',a.min(),a.max(),'m | grassland',sample(*GRASS),'| lakeside',sample(*LAKE),'| forest pass',sample(*PASS))

