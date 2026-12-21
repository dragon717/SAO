import numpy as np
from PIL import Image
from pathlib import Path
r=np.random.default_rng(377)
x=np.fft.fftfreq(512)*512
f=np.hypot(x[:,None],x)
def band(low,high):
    a=np.fft.ifft2(np.fft.fft2(r.normal(size=f.shape))*np.exp(-(f/high)**2)*np.minimum(1,f/low)**3/np.maximum(1,f)**1.55).real
    return a/a.std()
a=band(4,86)
b=band(11,140)
Image.fromarray(np.clip(128+45*np.stack([a,b,np.roll(a,5,axis=0)-a],2),0,255).astype('uint8')).save(Path(__file__).with_name('T_WaterNoise.png'))
