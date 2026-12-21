import bpy, json, sys
from pathlib import Path
import math
name=sys.argv[-1]
src=Path('neutral/glb')/(name+'.glb')
assert not bpy.context.preferences.filepaths.use_scripts_auto_execute and src.exists()
spec=json.loads(src.with_suffix('.json').read_text())
original=set(bpy.data.objects)
status=bpy.ops.import_scene.gltf(filepath=str(src.resolve()),import_pack_images=True,merge_vertices=False,disable_bone_shape=True)
assert 'FINISHED' in status
expect={s['name']:s for s in spec['meshes']}
found=set();weighted=set();total=0;bound=0;keys=set();armatures=[]
for o in bpy.data.objects:
 if o in original:continue
 if o.type=='ARMATURE':
  armatures.append(len(o.data.bones))
  continue
 if o.type!='MESH':continue
 d=o.data
 tag=o.name
 assert tag in expect,('unknown',tag)
 t=len(d.loops)-2*len(d.polygons)
 morph=set(x.name for x in d.shape_keys.key_blocks[1:]) if d.shape_keys else set()
 if morph:assert morph==set(json.load(open('geom/morph.json')))
 assert (len(d.vertices),t,len(morph))==(expect[tag]['v'],expect[tag]['t'],expect[tag]['morphs']),(tag,len(d.vertices),t,len(morph),expect[tag])
 assert o.find_armature()
 if tag=='Body':
  assert len(d.uv_layers)==0 and len(d.materials)==1 and not d.shape_keys
 for v in d.vertices:
  assert all(math.isfinite(p) for p in v.co)
  assert 1<=len(v.groups)<=4
  assert abs(sum(g.weight for g in v.groups)-1.)<1.e-5
  for g in v.groups:
   if g.weight>0:weighted.add(o.vertex_groups[g.group].name)
 keys.update(morph);total+=t;found.add(tag);bound+=len(d.vertices)
assert set(expect)==found and len(weighted)==spec['used'] and armatures==[spec['skeleton']]
assert not bpy.data.actions
if name in ['Kirito','Asuna']:assert found=={'Head','Hair','Body'}
if name=='Asuna-Outfit':assert found=={'Top','Skirt','Boots','Rings'}
if name.endswith('-Body'):assert found=={'Body'}
print('PASS',name,'points',bound,'triangles',total,'bones',armatures[0],'weighted',len(weighted),'morphs',len(keys),'meshes',','.join(sorted(found)))
