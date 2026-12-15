"""Convert just the rectangular north landing in an existing v2 cabin.
The brass threshold, arched door and every other room keep their transforms.
"""
import bpy,sys,json,os
from mathutils import Vector
from pathlib import Path
sys.dont_write_bytecode=True
base=Path(__file__).resolve().parent
sys.path.insert(0,str(base))
from emit_meshes import emit
import studio

scene=bpy.context.scene
scene.frame_set(1)
out=Path(os.environ['HOME_STAGE'])
dest=out/'移动城堡内舱·可动.blend'
assert Path(bpy.data.filepath).resolve()!=dest.resolve()
assert scene['motion_revision']==2
studio.restore(out)
layout=json.loads(scene['floor_layout'])
def remove(item):
    mesh=item.data
    bpy.data.objects.remove(item,do_unlink=True)
    if not mesh.users:bpy.data.meshes.remove(mesh)

# The lower wall cap was exactly coplanar with the walking face at 3.45 m.
# Recess just the cap into the frame. The visible thickness stays positive.
obj=scene.objects['GreatRoom']
to_local=obj.matrix_world.inverted()
trimmed=0
for v in obj.data.vertices:
    world=obj.matrix_world@v.co
    if world.z>3.393 and 5.176<world.y<6.61:
        world.z=3.393+(world.z-3.393)*.204
        v.co=to_local@world
        trimmed+=1
assert trimmed>0
obj.data.update()
print('Crown vertices recessed',trimmed)
remove(scene.objects['NorthLookout'])
cut=[q for q in layout['shapes'] if q[0]>3. and q[2]<-5.28]
assert len(cut)==4,cut
for obj in cut:layout['shapes'].remove(obj)
ns={'layout':layout}
exec(compile((base/'workshop.py').read_text(),str(base/'workshop.py'),'exec'),ns)
ns.update(shapes=layout['shapes'],replacements=ns['groups'])
exec(compile((base/'semicircle.py').read_text(),str(base/'semicircle.py'),'exec'),ns)
made=emit(ns,'13  半圆观景台 · 榆木与熟铁')
assert list(made)==['NorthLookout']
scene['floor_layout']=json.dumps(layout,ensure_ascii=False,separators=(',',':'))
scene['motion_revision']=3
bpy.context.preferences.filepaths.save_version=0
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)
