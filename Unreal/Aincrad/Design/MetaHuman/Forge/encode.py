from PIL import Image, ImageStat
from pathlib import Path
for attr in ['Basecolor','Normal','Cavity']:
 f=Path('Ada_'+attr+'.raw')
 if not f.exists():continue
 data=f.read_bytes()
 mode={1048576:'L',4194304:'BGRA'}[len(data)]
 im=Image.frombytes('L' if mode=='L' else 'RGBA',(1024,1024),data,'raw',mode)
 if mode=='BGRA': im=im.convert('RGB')
 print(f,im.getextrema(),ImageStat.Stat(im).mean)
 assert max(ImageStat.Stat(im).stddev)>1
 im.save(f.with_suffix('.png'))
for attr in ['Iris','Sclera Basecolor']:
 f=Path('Ada_'+attr+'.tga')
 Image.open(f).convert('RGB').save('Ada_'+attr.split()[0]+'.png')
