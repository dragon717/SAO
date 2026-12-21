"""Offline only. NumPy + Pillow. One repeat covers two metres."""
from pathlib import Path
from PIL import Image
import numpy as np
out=Path(__file__).resolve().parent
n=512
y,x=np.indices((n,n))/n
rng=np.random.default_rng(6723)
def noise(w,h=None,u=x,v=y):
    h=h or w
    a=rng.normal(size=(h,w))
    i,j=np.floor(u*w).astype(int),np.floor(v*h).astype(int)
    f,g=u*w-i,v*h-j
    f,g=f*f*(3-2*f),g*g*(3-2*g)
    def row(k):
        return a[k%h,i%w]*(1-f)+a[k%h,(i+1)%w]*f
    return row(j)*(1-g)+row(j+1)*g
def clip(t):return np.clip(t,0,1)
def ridge(z):
    return np.roll(z,1,0)-np.roll(z,-1,0)+.6*(np.roll(z,1,1)-np.roll(z,-1,1))
dust=noise(319)
grain=noise(132)
rock=noise(6)*.52+noise(15)*.35+noise(31)*.23+noise(66)*.14
vein=clip(1-abs(rock+.05*grain)*12)
stone=.946+rock*.134+.049*grain+.051*dust-.078*vein+.073*ridge(rock)
soil=.966+.094*noise(7)+.067*noise(22)+.081*noise(69)+.058*dust
for count in [44,93,178]:
    m=noise(count,int(count*.66))
    z=clip((m-.82)*2)
    soil+=.08*ridge(z)-.105*z
def masonry(cols,rows,warp,depth):
    u=x+warp*(noise(8)+noise(25)*.3+grain*.11)
    v=y+warp*(noise(7)+noise(19)*.31+dust*.09)
    j=np.floor(v*rows).astype(int)
    a=u*cols+.5*(j%2)+rng.uniform(-.16,.16,rows)[j%rows]
    i=np.floor(a).astype(int)
    col=rng.normal(size=(rows,cols))[j%rows,i%cols]
    dx=(.5-abs(a%1-.5))/cols
    dy=(.5-abs(v*rows%1-.5))/rows
    edge=np.minimum(np.minimum(dx,dy),(dx+dy-.009)*.72)
    height=clip((edge-.0015-.00085*grain)/.007)
    return (1-depth)*(1-height)+height*(1.013+.063*col+.12*rock)+.125*ridge(height)+.043*dust+.043*grain
road=masonry(6,9,.005,.4)
brick=masonry(5,11,.0018,.49)
u=x+.011*noise(6,3)+.004*noise(22,4)
phase=u*38+noise(15,4,u,y)*.68
rings=(.5+.5*np.cos(phase*2*np.pi))**5
wood=1.013-.188*rings+.101*noise(32,3,u,y)+.062*noise(156,9,u,y)+.048*noise(310,46,u,y)+.022*dust
tiles=[soil,road,brick,wood,stone,np.ones_like(x)]
def encode(t):return np.rint(np.clip(t,.44,1.185)*200).astype('uint8')
for i,name in enumerate(['T_FieldMasonry','T_FieldGrain']):
    Image.fromarray(np.stack([encode(t) for t in tiles[i*3:i*3+3]],2)).save(out/(name+'.png'))
for t in tiles[:5]:
    a=encode(t).astype(float)/200
    seam=max(np.abs(a[0]-a[-1]).mean(),np.abs(a[:,0]-a[:,-1]).mean())
    print('mean/std/seam',a.mean(),a.std(),seam)
    assert seam<.13 and .90<a.mean()<1.02 and a.std()>.05
