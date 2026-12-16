"""Develop high-quality RGB camera frames in order, no frame synthesis.
Each image is individually recoverable. Reject scale changes inside a roll.
"""
from pathlib import Path
import os,sys,time,hashlib
from negative import Negative
import cv2 as cv,numpy as np
base=Path(os.environ['D'])
roll=sys.argv[1]
src=base/'frames'/roll
work=base/'workprint'/roll;work.mkdir(exist_ok=True,parents=True)
a,b=map(int,sys.argv[2:4])
stage=None
for n in range(a,b+1):
 neg=src/('%04d.jpg'%n)
 image=work/neg.name;stamp=work/(neg.name+'.md5')
 if not neg.exists():print('MISSING',neg);continue
 checksum=hashlib.md5(neg.read_bytes()).hexdigest()
 if image.exists() and stamp.exists() and stamp.read_text()==checksum:continue
 if (work/'STOP').exists():break
 start=time.time();im=cv.imread(str(neg),cv.IMREAD_COLOR)
 if not stage:stage=Negative(*im.shape[:2],threads=int(os.getenv('WORK_THREADS','4')))
 assert (stage.h,stage.w)==im.shape[:2]
 result=stage.develop(im)
 if not np.any(result):raise ValueError(neg)
 tmp=image.with_suffix('.tmp.jpg')
 assert cv.imwrite(str(tmp),result,[1,99])
 os.replace(tmp,image);stamp.write_text(checksum)
 print('develop',n,round(time.time()-start,3),round(float(result.mean()),3),flush=True)
if stage:stage.close()

