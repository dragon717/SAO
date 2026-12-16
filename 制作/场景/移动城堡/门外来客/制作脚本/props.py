"""Load only attributed CC0 prop meshes into the shot. No external GLTF link."""
from studio import *
bank={}
def props(key,assembly=False):
 if (key,assembly) in bank:return bank[key,assembly]
 file=ASSETS/key/(key+'.gltf')
 if not file.exists():raise FileNotFoundError(file)
 old=set(D.objects)
 bpy.ops.import_scene.gltf(filepath=str(file),import_pack_images=True,merge_vertices=False)
 bpy.context.view_layer.update()
 items=sorted(set(D.objects)-old,key=lambda o:o.name)
 meshlist=[o for o in items if o.type=='MESH' and not any(tag in o.name.lower()for tag in ('_lod1','_lod2','_lod3','_lod4','_lod5','_proxy'))]
 if not meshlist:raise ValueError(key)
 groups=[meshlist] if assembly else [[o] for o in meshlist]
 res=[]
 for g in groups:
  bounds=np.array([list(o.matrix_world@V(p)) for o in g for p in o.bound_box])
  lo=bounds.min(axis=0);hi=bounds.max(axis=0);center=V((lo+hi)*.5);center.z=lo[2]
  ext=V(hi-lo)
  grouped=[]
  for o in g:
   me=o.data.copy() if o.data.users>1 else o.data
   tr=Matrix.Translation(-center)@o.matrix_world
   me.transform(tr);me.update()
   me['源']='https://polyhaven.com/a/'+key
   me['许可']='CC0 1.0'
   grouped.append(me)
  res.append((grouped,ext))
 for o in items:D.objects.remove(o,do_unlink=True)
 bank[key,assembly]=res
 return res
def setprop(part,xyz,dim,rot=0,group='04 收藏',parent=None,axis=-1,stretch=(1,1,1),name=None):
 ms,ext=part;q=dim/(max(ext) if axis==-1 else ext[axis])
 r=(0,0,rot)if isinstance(rot,(float,int)) else rot
 if len(ms)>1:
  piv=obj(name or ms[0].name, None,xyz,r,parent,group);piv.scale=V(stretch)*q
  for me in ms:obj(me.name,me,parent=piv,group=group)
  return piv
 o=obj(name or ms[0].name,ms[0],xyz,r,parent,group);o.scale=V(stretch)*q;return o
def place(key,p,dim,rot=0,group='04 收藏',parent=None,index=None,axis=-1,name=None):
 opts=props(key,index is None)
 return setprop(opts[index or 0],p,dim,rot,group,parent,axis,name=name)

