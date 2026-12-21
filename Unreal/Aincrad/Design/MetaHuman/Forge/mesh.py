import unreal as u,json
from pathlib import Path
root=Path(__file__).parent
r=u.AssetRegistryHelpers.get_asset_registry();r.wait_for_completion();r.scan_paths_synchronous(['/Game','/MetaHumanCharacter/Optional/Presets'],force_rescan=True)
def log(x):u.log('TEST '+str(x))
copy=next(getattr(u,x).copy_mesh_from_skeletal_mesh for x in dir(u) if x.startswith('GeometryScript_') and hasattr(getattr(u,x),'copy_mesh_from_skeletal_mesh'))
def xyz(v):return [v.x,v.y,v.z]
def tf(t):return [*xyz(t.rotation),t.rotation.w,*xyz(t.translation),*xyz(t.scale3d)]
def mesh(name,m,hand,lod):
 d=u.DynamicMesh()
 opt=u.GeometryScriptMeshReadLOD();opt.lod_index=lod
 assert copy(m,d,u.GeometryScriptCopyMeshFromAssetOptions(),opt)[1]==u.GeometryScriptOutcomePins.SUCCESS
 bones=[[str(b.name),b.parent_index,tf(b.world_transform)] for b in d.get_all_bones_info()[1]]
 log((name,len(bones),bones[:1]))
 pos={};weights={};verts=[];ids={};tri=[]
 for i in range(d.get_vertex_count()):
  p=xyz(d.get_vertex_position(i)[0])
  if hand and not any(sum((a-b)**2 for a,b in zip(p,t[4:7]))<23**2 for t in wrists):continue
  pos[i]=p
  weights[i]=[[w.bone_index,w.weight] for w in d.get_vertex_bone_weights(i)[1]]
 for i in range(d.get_triangle_count()):
  v=d.get_triangle_indices(i)[0];vi=(v.x,v.y,v.z)
  if not all(j in pos for j in vi):continue
  mat=d.get_triangle_material_id(i)[0]
  row=[mat]
  for j,n,t in zip(vi,d.get_triangle_normals(i)[1:4],d.get_triangle_u_vs(0,i)[:3]):
   key=(j,n.x,n.y,n.z,t.x,t.y)
   if key not in ids:
    ids[key]=len(verts);verts.append([*pos[j],*key[1:],weights[j]])
   row.append(ids[key])
  tri.append(row)
 log((name,len(verts),len(tri)))
 (root/(name+'.json')).write_text(json.dumps(dict(bones=bones,materials=[str(x.material_slot_name) for x in m.materials],vertices=verts,triangles=tri),separators=(',',':')))
def process(name,body,head):
 global wrists
 d=u.DynamicMesh()
 copy(body,d,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
 wrists=[tf(b.world_transform) for b in d.get_all_bones_info()[1] if str(b.name) in ('hand_l','hand_r')]
 log(wrists);assert len(wrists)==2
 mesh(name+'Head',head,False,0)
 mesh(name+'Hands',body,True,0)
process('Ren',u.load_asset('/Game/ForgeResident/Ren_Body'),u.load_asset('/Game/ForgeResident/Ren_Head'))
s=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
c=u.load_asset('/MetaHumanCharacter/Optional/Presets/Ada')
assert s.try_add_object_to_edit(c)
ms={m.get_name().split('_')[0]:m for m in u.ObjectIterator(u.SkeletalMesh) if m.get_path_name().startswith('/Engine/Transient')}
process('Ada',ms['BodyMesh'],ms['FaceMesh'])
s.remove_object_to_edit(c)
