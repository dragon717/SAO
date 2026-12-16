"""Sample moving boundaries for the smoke domain and motion-driven sound."""
import sys,os,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from chassis import *
rows=[]
for f in range(-216,721):
 t=f/FPS;p,q=support(t)
 outlets=[(-2.009,2.29,7.974),(-4.17,-3.61,6.824),(-4.17,3.61,6.824),(-1.91,-.263,7.711)]
 rows.append([list(p-track(t)+q@V(v)) for v in outlets])
(WORK/'vents.json').write_text(json.dumps(rows))
print('Boiler samples',len(rows),rows[216],flush=True)
