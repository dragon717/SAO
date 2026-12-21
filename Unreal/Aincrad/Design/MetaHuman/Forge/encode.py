from PIL import Image, ImageDraw, ImageFilter,ImageStat
from pathlib import Path
import json
for name in ['Ren','Ada']:
 for attr in ['Basecolor','Normal','Cavity']:
  f=Path(name+'_'+attr+'.raw')
  if not f.exists():continue
  data=f.read_bytes()
  mode={1048576:'L',4194304:'BGRA'}[len(data)]
  im=Image.frombytes('L' if mode=='L' else 'RGBA',(1024,1024),data,'raw',mode)
  if mode=='BGRA': im=im.convert('RGB')
  print(f,im.getextrema(),ImageStat.Stat(im).mean)
  assert max(ImageStat.Stat(im).stddev)>1
  im.save(f.with_suffix('.png'))
 for attr in ['Iris','Sclera Basecolor']:
  f=Path(name+'_'+attr+'.tga')
  Image.open(f).convert('RGB').save(name+'_'+attr.split()[0]+'.png')
 d=json.load(open(name+'Hands.json'))
 size=2048
 mask=Image.new('L',(size,size));draw=ImageDraw.Draw(mask)
 uv=[(round((v[6]-1)*size),round(v[7]*size)) for v in d['vertices']]
 for _,a,b,c in d['triangles']:draw.polygon([uv[a],uv[b],uv[c]],fill=255)
 mask=mask.filter(ImageFilter.MaxFilter(9))
 print(name,mask.getbbox());assert mask.getbbox()
 for attr in ['Basecolor','Normal']:
  f=Path(name+'_Temp_'+attr+'.tga')
  if not f.exists():continue
  im=Image.open(f);im.draft('RGB',(size,size))
  im=im.resize((size,size),Image.BILINEAR).convert('RGB')
  clipped=Image.new('RGB',im.size,(128,128,255) if attr=='Normal' else (0,0,0))
  clipped.paste(im,mask=mask)
  clipped.save(name+'_Hands_'+attr+'.png')
  f.unlink()
