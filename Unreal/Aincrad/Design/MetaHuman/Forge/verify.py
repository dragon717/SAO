from pathlib import Path
import json,math
from collections import Counter
for f in sorted(Path('.').glob('*Head.json'))+sorted(Path('.').glob('*Hands.json')):
 d=json.loads(f.read_text());v=d['vertices'];tr=d['triangles'];b=d['bones']
 assert all(len(row)==4 and 0<=row[0]<len(d['materials']) and all(0<=i<len(v) for i in row[1:]) for row in tr)
 assert all(all(math.isfinite(x) for x in p[:8]) and abs(sum(w for _,w in p[8])-1)<.0001 and all(0<=i<len(b) for i,w in p[8]) for p in v)
 print(f,len(v),len(tr),len(b),Counter(t[0] for t in tr))
 for mat in [3,4] if 'Head' in f.name else []:
  vs=[v[i] for t in tr if t[0]==mat for i in t[1:]]
  print('eye center by bounds',mat,[round((min(x)+max(x))/2,4) for x in zip(*(p[:3] for p in vs))])
 print('normal length range',*[func(sum(q*q for q in p[3:6])**.5 for p in v) for func in (min,max)])
