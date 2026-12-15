"""Upgrade the articulated artist copy in a private staging directory.

This runs once on the v1 cabin. Subsequent edits export the resulting blend
directly with build.py --export-only. The original file stays untouched.
"""
import os,sys,json
from pathlib import Path
import bpy,bmesh
import numpy as np
sys.dont_write_bytecode=True
base=Path(__file__).resolve().parent
out=Path(os.environ['HOME_STAGE'])
sys.path.insert(0,str(base))
import studio
from emit_meshes import emit
dest=out/'移动城堡内舱·可动.blend'
scene=bpy.context.scene
assert Path(bpy.data.filepath).resolve()!=dest.resolve()
assert scene['motion_revision']==1
scene.frame_set(1)
studio.restore(out)
layout=json.loads(scene['floor_layout'])
ns={}
def run(file):
    p=base/(file+'.py')
    exec(compile(p.read_text(),str(p),'exec'),ns)
for name in ('workshop','fittings','structure','turn_house','loft','attic_layout','hearth','living','carriage'):
    run(name)

def remove_faces(name,ranges):
    # Original art split by separate.py retains the artist's polygon order.
    count=len(ns['groups'][name].tri)
    keep=np.ones(count,bool)
    for key,a,b,label in ns['ranges']:
        if key==name:keep[a:b]=False
    obj=bpy.data.objects[name]
    assert len(obj.data.polygons)==int(keep.sum()),(name,len(obj.data.polygons),keep.sum())
    cut=np.zeros(count,bool)
    for a,b in ranges:cut[a:b]=True
    ids=np.flatnonzero(cut[keep])
    assert len(ids)>0
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm,geom=[bm.faces[j] for j in ids],context='FACES')
    bm.to_mesh(obj.data)
    bm.free()
    print('Replaced',name,len(ids),'faces')
def remove_object(name):
    old=bpy.data.objects[name]
    me=old.data
    bpy.data.objects.remove(old,do_unlink=True)
    if not me.users:bpy.data.meshes.remove(me)
remove_faces('Landing',[(ns['old_end_start'],ns['old_end_stop'])])
remove_faces('Breakfast',ns['old_cups'])
remove_faces('TerraceTea',[ns['old_balcony_cup']])
for key in ['MoveLandingShutter','MoveCup','MoveCheese','MoveCheeseB','MoveTowel','MoveRunner','MoveBlanket']:
    remove_object(key)

hits=layout['shapes']
old=[s for s in hits if abs(s[2]+5.139)<.001 and abs(s[0]-4.125)<.001]
assert len(old)==1
hits.remove(old[0])
# Each curtain retains its editable brass track, sewn return and lining.
for name in ('珍珠白·纱','金线·藤叶织边'):
    m=bpy.data.materials.new(name)
    gold=name.startswith('金线')
    m['surface']=29 if gold else 28
    m.diffuse_color=(.94,.60,.19,1.) if gold else (1.,.979,.926,.48)
    m.metallic=.41 if gold else .0
    m.roughness=.49 if gold else .77
    if gold:embroidery=m
    else:voile=m
for ob in scene.objects:
    if not ob.name.startswith('MoveCurtain'):continue
    for i in range(len(ob.data.materials)):
        ob.data.materials[i]=voile if i==0 else embroidery
    for mod in ob.modifiers:
        if mod.type=='SOLIDIFY':mod.thickness=.00095

new={}
ns.update(layout=layout,sockets=layout['sockets'],shapes=hits,groups=new,replacements=new,G=None,A=ns['I'],B=ns['O'])
for file in ('lookout','breakfast_service','draped_linen'):
    run(file)
made=emit(ns,'12  观景门 · 白纱与茶点')
for name,data in layout.get('resting_linen',{}).items():
    ob=made[name]
    mod=ob.modifiers.new('织物厚度与折边','SOLIDIFY')
    mod.thickness=data['thickness']
    mod.offset=.0
    mod.use_even_offset=False
    mod.use_quality_normals=True
    mod.use_rim=True
    mod.thickness_clamp=.84
scene['floor_layout']=json.dumps(layout,ensure_ascii=False,separators=(',',':'))
scene['motion_revision']=2
bpy.context.preferences.filepaths.save_version=0
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)
