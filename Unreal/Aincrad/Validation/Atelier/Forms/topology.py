import numpy as np
def boundary(tri):
 e=np.stack([tri,np.roll(tri,-1,axis=1)],axis=2).reshape(-1,2)
 eu,ind,c=np.unique(np.sort(e,axis=1),axis=0,return_counts=True,return_index=True)
 t=dict(e[ind[c==1]])
 loops=[]
 while len(t):
  x=next(iter(t));curve=[]
  while x in t:
   curve.append(x);x=t.pop(x)
  assert x==curve[0];loops.append(np.array(curve))
 return loops
