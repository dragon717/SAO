from pathlib import Path
import struct, json, numpy as np, sys, io
from PIL import Image
project=Path(__file__).resolve().parents[2]
src=Path(sys.argv[1]) if len(sys.argv)>1 else project.parents[1]/'art/characters/field_swordsman.glb'
f=src.read_bytes()
n=struct.unpack_from('<I',f,12)[0];g=json.loads(f[20:20+n]);data=f[28+n:]
def buf(i):
 v=g['bufferViews'][i];o=v.get('byteOffset',0);return data[o:o+v['byteLength']]
def read(i):
 a=g['accessors'][i]; c={'VEC3':3,'VEC2':2,'VEC4':4,'SCALAR':1,'MAT4':16}[a['type']]
 return np.frombuffer(buf(a['bufferView']),dtype={5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']],offset=a.get('byteOffset',0),count=a['count']*c).reshape(-1,c)
skin=g['skins'][0]
bind=np.linalg.inv(read(skin['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1))
# Match the original Godot scene's half turn, then convert to east/north/up.
def orient(p):
 return (p[:,[0,2,1]]*[-1,1,1]).astype('<f4')
def reduce(pos,faces,target):
 # Contract disjoint edges into endpoints, penalising fold and border loss.
 # Endpoint retention keeps the original sparse skin weights intact.
 while len(faces)>target:
  idx=faces
  a,b,c=pos[idx].transpose(1,0,2)
  norm=np.cross(b-a,c-a)
  norm/=np.maximum(1e-10,np.linalg.norm(norm,axis=1)[:,None])
  q=np.zeros((len(pos),3,3))
  for v in idx.T:np.add.at(q,v,norm[:,:,None]*norm[:,None,:])
  e,count=np.unique(np.sort(np.concatenate([idx[:,[0,1]],idx[:,[1,2]],idx[:,[2,0]]]),1),axis=0,return_counts=True)
  boundary=np.zeros(len(pos));boundary[e[count==1].ravel()]=1
  u,v=e.T;delta=pos[u]-pos[v]
  def cost(x):return np.einsum('ij,ijk,ik->i',delta,q[x],delta)+np.sum(delta**2,1)*(.09+boundary[x]*1.7)
  l,r=cost(u),cost(v)
  taken=np.zeros(len(pos),bool);m=np.arange(len(pos));left=max(1,(len(faces)-target)//2)
  for k in np.argsort(np.minimum(l,r)):
   i,j=e[k]
   if taken[i] or taken[j]:continue
   if l[k]>r[k]:i,j=j,i
   m[i]=j;taken[i]=taken[j]=True;left-=1
   if not left:break
  faces=m[faces];faces=faces[(faces[:,0]!=faces[:,1])&(faces[:,1]!=faces[:,2])&(faces[:,2]!=faces[:,0])]
  if len(faces)>=len(idx):break
 return faces
deltas=[]
def shape(i):
 a=g['accessors'][i]
 v=read(i).copy() if 'bufferView' in a else np.zeros((a['count'],3),np.float32)
 if 'sparse' in a:
  sparse=a['sparse'];idx=sparse['indices'];val=sparse['values'];count=sparse['count']
  ix=np.frombuffer(buf(idx['bufferView']),{5121:'u1',5123:'<u2',5125:'<u4'}[idx['componentType']],count,idx.get('byteOffset',0))
  v[ix]=np.frombuffer(buf(val['bufferView']),'<f4',count*3,val.get('byteOffset',0)).reshape(-1,3)
 return orient(v)
palette=[];vertices=[];tri=[];nv=0
for mat in g['materials']:
 p=mat['pbrMetallicRoughness'];palette.append([*p.get('baseColorFactor',[1,1,1])[:3],p.get('metallicFactor',1),0])
iris=Image.open(io.BytesIO(buf(g['images'][0]['bufferView']))).convert('RGB')
for mesh in g['meshes']:
 name=mesh['name'];before=nv;nf=0
 for p in mesh['primitives']:
  a=p['attributes'];mat=p['material'];pos=orient(read(a['POSITION']));j=read(a['JOINTS_0']);w=read(a['WEIGHTS_0']);fac=read(p['indices']).reshape(-1,3).astype(int)
  ratio={'Face':.106,'FieldCoat':.101,'Flexors':.068,'Flyaways':.095,'Locks':.077,'Mantle':.21,'Plate':.35}[name]
  if name=='Face' and mat!=0:ratio=1.0 if mat in (4,5,6,7) else .526
  if mat==1:
   uv=read(a['TEXCOORD_0'])[fac].mean(1)%1
   pixels=np.asarray(iris)[(uv[:,1]*iris.height).astype(int),(uv[:,0]*iris.width).astype(int)]
   image=Image.fromarray(pixels[None]).quantize(colors=45)
   colors=np.array(image.getpalette(),float).reshape(-1,3)/255
   for color in colors[:45]:palette.append([*np.where(color<=.04045,color/12.92,((color+.055)/1.055)**2.4),0,0])
   ids=np.asarray(image)[0].astype(int)+19
  else:
   fac=reduce(pos,fac,max(20,int(len(fac)*ratio)))
   ids=np.full(len(fac),mat)
  keep,remap=np.unique(fac.ravel(),return_inverse=True)
  if name=='Face':
   for key,target in enumerate(p['targets']):
    v=shape(target['POSITION'])[keep]
    for i in np.nonzero(np.linalg.norm(v,axis=1)>1e-7)[0]:
     deltas.append(struct.pack('<HH3f',nv+i,key,*v[i]))
  for i in keep:
   weights=w[i]/max(1e-10,w[i].sum())
   vertices.append(struct.pack('<3f4B4fI',*pos[i],*j[i],*weights,int(name=='Mantle')))
  tri.append(np.column_stack((remap.reshape(-1,3)+nv,ids)).astype('<u2'))
  nv+=len(keep);nf+=len(fac)
 print(name,nv-before,nf)
assert len(palette)<=64 and nv<65536
palette+=[[0]*5]*(64-len(palette))
with open('FieldSwordsman.bin','wb') as out:
 out.write(struct.pack('<4sIII',b'FS02',nv,sum(map(len,tri)),len(bind)))
 out.write(orient(bind[:,:3,3]).tobytes());out.write(np.asarray(palette,'<f4').tobytes());out.writelines(vertices);out.write(np.concatenate(tri).tobytes())
from scipy.spatial.transform import Rotation
samples=Path(sys.argv[2]) if len(sys.argv)>2 else project/'Design/MetaHuman/Samples'
def sample(name):return json.loads((samples/(name+'.json')).read_text())
def face(d):
 src={n.removeprefix('ctrl_expressions_'):a for n,a in zip(d['names'],np.array(d['frames']).T)}
 def c(k):return src.get(k,np.zeros(len(d['frames'])))
 m={'jawOpen':c('jawopen'),'jawForward':c('jawfwd'),'jawLeft':c('jawleft'),'jawRight':c('jawright'),
    'browInnerUp':.5*(c('browraiseinl')+c('browraiseinr')),'mouthPucker':.5*(c('mouthlipspurseul')+c('mouthlipspurseur')),
    'mouthLeft':c('mouthleft')*.28,'mouthRight':c('mouthright')*.28,'mouthClose':c('jawopen')*c('mouthlipstogetherul')}
 for side,letter,other in [('Left','l','right'),('Right','r','left')]:
  for a,b in dict(browDown='browdown',browOuterUp='browraiseouter',eyeBlink='eyeblink',eyeWide='eyewiden',eyeSquint='eyesquintinner',eyeLookDown='eyelookdown',eyeLookUp='eyelookup',eyeLookIn='eyelook'+other,eyeLookOut='eyelook'+side.lower(),cheekSquint='eyecheekraise',mouthSmile='mouthcornerpull',mouthFrown='mouthcornerdepress',mouthUpperUp='mouthupperlipraise',mouthLowerDown='mouthlowerlipdepress',mouthDimple='mouthdimple',mouthStretch='mouthstretch',noseSneer='nosewrinkleupper').items():m[a+side]=c(b+letter)
  for a in ('eyeSquint','eyeWide','eyeLookDown','eyeLookUp','eyeLookIn','eyeLookOut'):
   m[a+side]=m[a+side]*(1-m['eyeBlink'+side])
  # Limit the aperture to the narrower stylized mouth.
  for channel in ("mouthSmile","mouthUpperUp","mouthLowerDown","mouthDimple","mouthStretch"):
   m[channel+side]*=.52 if channel=="mouthSmile" else .22
 target=g['meshes'][0]['extras']['targetNames']
 frames=np.array([m.get(k,c(''))for k in target]).T
 print(d['path'],len(m),'blink',np.argmax(frames[:,8]),'smile',np.argmax(frames[:,43]))
 return np.round(np.clip(frames,0,1)*255).astype('u1')
# Component-space rotations reflect across X. Align A-pose segments to
# the GLB T-pose before applying deltas. Keep the GLB bone lengths.
bones=[1,2,3,4,6,7,8,10,11,12,13,14,15,16,32,33,34,35,36,37]
names='pelvis thigh_l calf_l foot_l thigh_r calf_r foot_r spine_01 spine_03 spine_05 clavicle_l upperarm_l lowerarm_l hand_l neck_01 head clavicle_r upperarm_r lowerarm_r hand_r'.split()
def body(d):
 ref=np.array(d['ref']);frames=np.asarray(d['frames']);indices=[d['names'].index(k) for k in names]
 origin=orient(bind[:,:3,3]);out=[]
 for j,ix in zip(bones,indices):
  q=Rotation.from_quat(frames[:,ix,:4])*Rotation.from_quat(ref[ix,:4]).inv()
  rot=q.as_matrix()*np.array([1,-1,-1])[None,:,None]*np.array([1,-1,-1])[None,None,:]
  if j in (2,3,6,7,13,14,15,34,35,36,16,37):
   k=j if j not in (16,37) else j-1
   a=origin[k+1]-origin[k];u=indices[bones.index(k)];v=indices[bones.index(k+1)]
   b=(ref[v,4:]-ref[u,4:])*[-1,1,1]
   rot=rot@Rotation.align_vectors(b/np.linalg.norm(b),a/np.linalg.norm(a))[0].as_matrix()
  out.append(Rotation.from_matrix(rot).as_quat())
 return np.round(np.stack(out,axis=1)*32767).astype('<i2')
with open('FieldSwordsman.bin','ab') as out:
 out.write(struct.pack('<I',len(deltas)));out.writelines(deltas)
 for key in ['face_idle','face_happy','idle','walk','run']:
  d=sample(key);a=face(d) if key.startswith('face') else body(d)
  out.write(struct.pack('<If',len(a),d['duration']));out.write(a.tobytes())
print('deltas',len(deltas))
