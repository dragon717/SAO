import numpy as np
from assemble import prep,boundary
def stats(who):
 d,w=prep(who);p=d['xyz'].astype('d')
 loops=[]
 for slot in [0,11]:
  tri=d['vid'][d['mat']==slot]
  verts=np.unique(tri)
  edges=np.stack((tri,np.roll(tri,-1,axis=1)),2).reshape(-1,2)
  und=np.sort(edges,axis=1)
  eu,ix,count=np.unique(und,axis=0,return_counts=True,return_inverse=True)
  assert np.max(count)==2 and np.sum(count==1)==26 and len(np.unique(edges,axis=0))==len(edges)
  assert np.unique(np.sort(tri,axis=1),axis=0).shape==tri.shape
  rims=boundary(tri)
  assert len(rims)==1
  loops.append(rims[0])
  pairs=np.argsort(ix.ravel())[np.repeat(count==2,count)].reshape(-1,2)//3
  q=p[tri]
  cross=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
  area=np.linalg.norm(cross,axis=1);assert area.min()>1.e-12
  n=cross/area[:,None]
  dot=(n[pairs[:,0]]*n[pairs[:,1]]).sum(1)
  cen=q.mean(1)
  print(who,'slot',slot,'tri',len(tri),'open',np.sum(count==1),'min area mm2',round(area.min()*5e5,6),'Euler',len(verts)-len(eu)+len(tri))
  if slot==11:
   for hi in (False,True):
    z=cen[:,2];mask=(abs(cen[:,0])<.137)&(z>1.058)&(z<1.278)&(cen[:,1]<.015) if hi else (abs(cen[:,0])<.071)&(z>.738)&(z<.926)
    include=mask[pairs[:,0]]|mask[pairs[:,1]]
    print('trunk' if hi else 'pelvis','min angle cos',round(dot[include].min(),4),'folds',sum(dot[include]<-.35),'min area',round(area[mask].min()*5e5,5))
    assert not np.any(dot[include]<-.35)
 for ix in loops[0]:
  j=loops[1][np.argmin(np.linalg.norm(p[loops[1]]-p[ix],axis=1))]
  for a in ['xyz','joints','weights','shared_normals']:assert np.array_equal(d[a][ix],d[a][j]),a
 print('26/26 exact seam positions, normals, weights, joints')
for who in ('Asuna','Kirito'):stats(who)
