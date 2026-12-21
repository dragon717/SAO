import numpy as np,ctypes as ct,json,struct,glob
from PIL import Image
from scipy.ndimage import distance_transform_edt
draw=ct.CDLL('./render.dylib').draw
def render(out,depth,tex,verts,faces):
 verts=np.ascontiguousarray(verts,np.float32);faces=np.ascontiguousarray(faces,np.int32)
 ptr=lambda a:ct.c_void_p(a.ctypes.data)
 draw(len(faces),len(out),ptr(out),ptr(depth),len(tex),ptr(tex),ptr(verts),ptr(faces))
def unit(a):return a/np.maximum(1e-9,np.linalg.norm(a,axis=1,keepdims=True))
def read(name,idx):
 j=json.load(open(name+'_1k.gltf'));raw=open(name+('.bin' if idx else '.dat'),'rb').read()
 def get(k):
  a=j['accessors'][k];b=j['bufferViews'][a['bufferView']]
  return np.frombuffer(raw,{5123:'H',5125:'I',5126:'f'}[a['componentType']],a['count']*{'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']],b.get('byteOffset',0)+a.get('byteOffset',0)).reshape(a['count'],-1)
 for p in j['meshes'][idx]['primitives']:
  a=p['attributes'];t=j['materials'][p['material']]['pbrMetallicRoughness']['baseColorTexture'];x=t.get('extensions',{}).get('KHR_texture_transform',{})
  uv=get(a['TEXCOORD_'+str(t.get('texCoord',0))])*x.get('scale',[1,1])+x.get('offset',[0,0])
  img=j['images'][j['textures'][t['index']]['source']]['uri'].split('/')[-1]
  tex=np.array(Image.open(img).convert('RGBA'))
  if idx or p['material']==1:
   alpha=Image.open(glob.glob(name+'*alpha*png')[0]);tex[:,:,3]=np.asarray(alpha)//257 if alpha.mode=='I' else np.asarray(alpha.convert('L'))
  yield get(a['POSITION'])[:,[0,2,1]]*[1,-1,1],get(a['NORMAL'])[:,[0,2,1]]*[1,-1,1],uv,get(p['indices']).reshape(-1,3),tex
atlas=Image.new('RGBA',(4096,4096));parts=[]
def put(k,tex):
 t=tex.copy();mask=t[:,:,3]==0
 ii,jj=distance_transform_edt(mask,return_distances=False,return_indices=True);t[mask,:3]=t[ii[mask],jj[mask],:3]
 atlas.paste(Image.fromarray(t),((k%4)*1024,(k//4)*1024))
def add(group,pos,norm,uv,faces,k):
 group.append((np.c_[pos,unit(norm),(np.clip(uv,.001,.999)+[k%4,k//4])/4],faces))
def plane(group,angle,depth,left,right,base,top,k,dep=None):
 x=np.array([np.cos(angle),np.sin(angle),0]);y=np.array([-x[1],x[0],0])
 if dep is not None:
  from scipy.ndimage import gaussian_filter
  valid=dep>-90
  delta=np.where(valid,dep-depth,0)
  blur=lambda a:gaussian_filter(a.reshape(16,64,16,64).mean((1,3)),1.1)
  delta=blur(delta)/np.maximum(.015,blur(valid))
  delta=np.pad(delta,((0,1),(0,1)),mode='edge')[::2,::2]
  verts=[];uvs=[];faces=[]
  for j in range(9):
   for i in range(9):
    u=i/8;t=j/8;idx=j*9+i
    verts.append(x*(left+(right-left)*u)+y*(depth+delta[j,i]*.91)+[0,0,top-(top-base)*t])
    uvs.append([u,t])
    if i<8 and j<8 and valid[j*128:j*128+128,i*128:i*128+128].any():faces.extend([[idx,idx+9,idx+10],[idx,idx+10,idx+1]])
  n=np.array(verts);n[:,2]=.6
  add(group,np.array(verts),n,uvs,np.array(faces),k);return
 v=np.array([x*u+y*depth+[0,0,z] for u,z in [(left,base),(right,base),(right,top),(left,top)]])
 n=v.copy();n[:,2]=.6
 add(group,v,n,[[0,1],[1,1],[1,0],[0,0]],np.array([[0,1,2],[0,2,3]]),k)
for sp,name in enumerate(['tree_small_02','fir_sapling_medium']):
 src=list(read(name,0));near=[];far=[];parts.extend([near,far])
 height=max(v[:,2].max() for v,*_ in src)
 for v,*_ in src:v/=height
 for axis in range(2):
  angle=axis*np.pi/2;d=np.array([np.cos(angle),np.sin(angle),0]);side=np.array([-d[1],d[0],0])
  leaf=src[1][0];a,b=(leaf@d).min()-.008,(leaf@d).max()+.008
  bounds=np.percentile(leaf@side,[0,33,67,100]);low=.305 if not sp else .042
  outs=[np.zeros((1024,1024,4),'B') for _ in range(4)];depths=[np.full((1024,1024),-99,'f') for _ in outs]
  for m,(v,n,uv,f,t) in enumerate(src):
   light=.94+.17*n[:,2]+.13*v[:,2]-.13*(1-np.clip(np.linalg.norm(v[:,:2],axis=1)*3,0,1))
   z=v@side
   verts=np.c_[(v@d-a)/(b-a)*1024,(1.006-v[:,2])/(1.006-low)*1024,z,uv,light]
   if not axis:
    full=verts.copy();full[:,1]=(1.006-v[:,2])/1.006*1024
    render(outs[3],depths[3],t,full,f)
   if m==2 and not sp:continue
   seq=np.searchsorted(bounds[1:3],z[f].mean(1))
   for i in range(3):render(outs[i],depths[i],t,verts,f[seq==i])
  for i in range(3):
   k=7*sp+axis*3+i;put(k,outs[i]);plane(near,angle,bounds[i:i+2].mean(),a,b,low,1.006,k,depths[i])
  if axis==0:
   k=7*sp+6;put(k,outs[3])
   for l in range(3):plane(far,l*np.pi/3,0,a,b,0,1.006,k)
 v,n,uv,f,t=src[0 if sp else 2]
 if not sp:put(14,t)
 if sp:
  f=f[v[f,2].min(1)<.35];uv=np.c_[(np.arctan2(v[:,1],v[:,0])+np.pi)/(2*np.pi),1-v[:,2]*2]
 _,first,rev=np.unique(np.round(v*(105 if not sp else 170)),axis=0,return_index=True,return_inverse=True)
 f=rev.reshape(-1)[f];f=f[(np.diff(np.sort(f),axis=1)!=0).all(1)]
 used,ix=np.unique(f,return_inverse=True);sel=first[used]
 add(near,v[sel],n[sel],uv[sel]%1,ix.reshape(-1,3),14)
 print(name,len(f),flush=True)
for i in range(3,9):
 v,n,uv,f,t=next(read('grass_bermuda_01',i));v/=v[:,2].max();g=[];parts.append(g)
 add(g,v,n,uv,f,15)
put(15,t);atlas.save('Grove.png',compress_level=1)
with open('Grove.bin','wb') as file:
 file.write(b'GRV1')
 for group in parts:
  vs=[];fs=[];base=0
  for v,f in group:vs.append(v);fs.append(f+base);base+=len(v)
  v=np.vstack(vs).astype('f');f=np.vstack(fs).astype('I');print(len(v),len(f));file.write(struct.pack('II',len(v),f.size)+v.tobytes()+f.tobytes())
