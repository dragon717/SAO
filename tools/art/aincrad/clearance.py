"""Capsule clearance on a real Blender camera track, including interpolated shutter travel.
Only persistent structures are considered. The glass front element is intentionally crossed.
"""
import bpy,sys,math
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from cinema import activate,span
def audit(scene,shot):
    activate(scene,span(shot)[0])
    graph=bpy.context.evaluated_depsgraph_get()
    unit=scene.get('stage')
    obstacles=[]
    for o in scene.objects:
        if o.type!='MESH' or o.hide_render:continue
        if unit=='entry':
            if o.name.startswith(('Inside the instrument','AR coat','Cleaning traces','Suspension','Specks','Cyan','Salt light')):continue
        elif unit=='forum':
            if o.name.startswith(('Ground ·','Low mist','Treads ·','Filament','Gravel ·','Pooled','Floor 02')):continue
        elif unit=='prairie' and o.get('game','') not in ('ruin','labyrinth','windmill','tolbana','rotor'):continue
        ob=o.evaluated_get(graph)
        mat=ob.matrix_world
        bounds=[mat@Vector(pt) for pt in ob.bound_box]
        lower=[min(pt[k] for pt in bounds) for k in range(3)]
        high=[max(pt[k] for pt in bounds) for k in range(3)]
        obstacles.append([o,lower,high,None])
    clearance=99.;last=None
    danger=[]
    for fi in range(span(shot)[0]*2,span(shot)[1]*2+1):
        f=fi*.5
        scene.frame_set(int(f),subframe=f%1)
        eye=scene.camera.matrix_world.translation.copy()
        probe=.0031 if unit=='entry' else 1.1
        for row in obstacles:
            ob,lo,hi,acc=row
            if any(eye[i]<lo[i]-probe or eye[i]>hi[i]+probe for i in range(3)):continue
            if not acc:
                acc=row[-1]=BVHTree.FromObject(ob,graph)
            mat=ob.matrix_world;inv=mat.inverted_safe()
            loc=inv@eye
            near=acc.find_nearest(loc)
            if near[0]!=None:
                d=(mat@near[0]-eye).length
                if d<clearance:clearance=d;source=(f,ob.name)
            if last:
                start=inv@last
                ray=loc-start
                if ray.length>1.e-8:
                    hit=acc.ray_cast(start,ray.normalized(),ray.length)
                    if hit[0] is not None:danger.append((f,ob.name))
        last=eye
    print('AXIS',shot,'clearance',clearance,'nearest',source if clearance<99 else None,'hits',len(danger),danger[:12],flush=True)
if __name__=='__main__':
    for key in sys.argv[sys.argv.index('--')+1:]:
        i=int(key)
        stage='entry' if i<=2 else 'forum' if i<=7 else 'prairie' if i<=11 else 'tower'
        scene=next(s for s in bpy.data.scenes if s.get('stage')==stage)
        if bpy.context.window.scene!=scene:bpy.context.window.scene=scene
        audit(scene,i)
