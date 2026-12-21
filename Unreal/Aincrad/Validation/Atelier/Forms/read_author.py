from pathlib import Path
import json,numpy as np,bpy
import struct
assert not bpy.context.preferences.filepaths.use_scripts_auto_execute
p=Path("geom")
rig=bpy.data.objects['Armature']
names=[b.name for b in rig.data.bones]
print("RIG",len(names),'root count',sum(b.parent is None for b in rig.data.bones))
world=np.array([np.array(rig.matrix_world@b.matrix_local) for b in rig.data.bones])
bones=[(b.name,names.index(b.parent.name) if b.parent else -1,b.use_deform) for b in rig.data.bones]
(p/'joints.json').write_text(json.dumps(bones,ensure_ascii=False))
np.save(p/'joints.npy',world)
print("RIG determinants",np.linalg.det(world).min(),np.linalg.det(world).max())
def get(group,key,n,dtype=np.float32):
 data=np.empty((len(group),n),dtype=dtype)
 group.foreach_get(key,data.ravel())
 return data
for j,name in enumerate(['Body','Hair Outfit 01','Outfit 01']):
 ob=bpy.data.objects[name]
 d=ob.data
 assert ob.find_armature()==rig and np.max(abs(np.array(ob.matrix_world)-np.eye(4)))<1.e-5
 groups=[g.name for g in ob.vertex_groups]
 table={n:i for i,(n,f,u) in enumerate(bones) if u}
 indices=np.zeros((len(d.vertices),4),np.uint16)
 weights=np.zeros((len(d.vertices),4),np.float32)
 for idx,v in enumerate(d.vertices):
  links=sorted([(w.weight,table[groups[w.group]]) for w in v.groups if w.weight>1.e-5 and groups[w.group] in table],reverse=True)
  assert len(links)>0 and len(links)<=4
  for wi,(amount,joint) in enumerate(links):indices[idx,wi]=joint;weights[idx,wi]=amount
 print(j,name,'weighted',len(set(indices[weights>0].tolist())),float(weights.sum(1).min()),float(weights.sum(1).max()))
 weights/=weights.sum(1,keepdims=True)
 coord=get(d.vertices,'co',3)
 d.calc_loop_triangles()
 li=get(d.loop_triangles,'loops',3,'i')
 verti=get(d.loop_triangles,'vertices',3,'i')
 mid=get(d.loop_triangles,'material_index',1,'i').ravel()
 uv=get(d.uv_layers[0].data,'uv',2)
 if j==0:uv[li[(mid==0)|(mid==11)]]=0
 np.savez(p/('skin-%d.npz'%j),xyz=coord,vid=verti,loops=li,mat=mid,uv=uv,joints=indices,weights=weights)
 if j:continue
 sk=d.shape_keys
 targets=[];deltas=[]
 for b in sk.key_blocks[1:]:
  delta=get(b.data,'co',3)-get(b.relative_key.data,'co',3)
  if np.max(np.linalg.norm(delta,axis=1))<=1.e-6:continue
  targets.append(b.name);deltas.append(delta)
 (p/'morph.json').write_text(json.dumps(targets,ensure_ascii=False))
 np.save(p/'morph.npy',np.asarray(deltas,dtype='f'))
 print('morph count',len(targets))

for j,ob in enumerate([bpy.data.objects['Body'],bpy.data.objects['Hair Outfit 01']]):
    for i,material in enumerate(ob.data.materials):
        if material is None or 'Outline' in material.name:continue
        if j==0:
            cand={1:'cf_m_mayuge_00_MT_CT.png',4:'cf_m_eyeline_00_up_MT_CT.png',5:'cf_m_eyeline_00_up_MT_CT.png',6:'cf_m_eyeline_down_MT_CT.png',8:'cf_m_hitomi_00_cf_Ohitomi_L02_MT_CT.png',9:'cf_m_hitomi_00_cf_Ohitomi_R02_MT_CT.png'}.get(i)
            if not cand:continue
        else:
            slot=material.node_tree.nodes.get('Gentex')
            if not slot or not slot.node_tree:continue
            tex={node.name:node.image.name for node in slot.node_tree.nodes if node.type=='TEX_IMAGE' and node.image}
            cand=tex.get('hairMainTex') or tex.get('hairAlpha') or tex.get('hairDetail')
        img=bpy.data.images.get(cand) if cand else None
        if img is None:continue
        w,h=img.size
        if w*h==0:continue
        v=np.empty((h,w,4),np.float32)
        img.pixels.foreach_get(v.reshape(-1))
        alpha=v[:,:,3]
        lum=(v[:,:,:3]@np.array([.2126,.7152,.0722],np.float32))
        print('MAP',j,i,cand,w,h, np.around([alpha.min(),alpha.max(),np.mean(alpha>.34),lum.min(),lum.max()],3))
        if j==0 or float(alpha.min())<.9:
            file='mask-%s-%s.rg'%(j,i)
            with open(p/file,'wb') as f:
                f.write(struct.pack('II',w,h))
                f.write(np.round(np.clip(np.stack([alpha,lum],2),0,1)*255).astype(np.uint8).tobytes())
