import json,struct,numpy as np
d=json.load(open('../Forge/RenHands.json'));b=d['bones'];bones={n:np.array(t[4:7])*.01 for n,p,t in b}
digits=['thumb','index','middle','ring','pinky']
for left in (False,True):
 s='_l' if left else '_r';name='RenLeft' if left else 'RenRight'
 wrist=bones['hand'+s]; js=[wrist]
 def unit(v):return v/np.linalg.norm(v)
 for digit in digits:
  js.extend(bones[digit+'_0'+str(i)+s] for i in range(1,4))
  end=js[-1];axis=unit(end-js[-2])
  candidates=[np.array(v[:3])*.01 for v in d['vertices'] if any(b[i][0].startswith(digit+'_03') and b[i][0].endswith(s) and w>.15 for i,w in v[8])]
  tip=max(candidates,key=lambda p:(p-end)@axis)
  js.append(tip)
 f=unit(js[9]-wrist);z=unit(np.cross(js[5]-js[17],f))*(1 if left else -1);x=np.cross(f,z)*(1 if left else -1)
 print(name,[(np.round(np.array([x,f,z])@(p-wrist)*100,2)).tolist() for p in js])
 ids={};data=[]
 for i,v in enumerate(d['vertices']):
  if (v[0]>0)!=left:continue
  ws={}
  for k,w in v[8]:
   n=b[k][0].split('_');j=0
   if n[0] in digits:
    start=1+digits.index(n[0])*4
    j=start-1 if n[1]=='metacarpal' else start+int(n[1])-1
   ws[j]=ws.get(j,0)+w
  ids[i]=len(data);data.append(struct.pack('<8fI',*(np.array(v[:3])*.01),*v[3:6],v[6]-1,v[7],len(ws))+b''.join(struct.pack('<If',k,w) for k,w in ws.items()))
 tr=[ids[i] for _,a,c,e in d['triangles'] if a in ids for i in (a,c,e)]
 with open(name+'.bin','wb') as out:
  out.write(struct.pack('<4sIII66f',b'RNH1',left,len(data),len(tr),*np.array(js+[bones['lowerarm'+s]]).flatten()))
  out.write(b''.join(data));out.write(struct.pack('<%dI'%len(tr),*tr))
