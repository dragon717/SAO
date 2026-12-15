"""Read the three edited Blender models and test their contact surfaces.

blender -b --factory-startup --python-exit-code 1 -P tools/art/check_guest_fit.py
"""
from collections import Counter
from pathlib import Path
from mathutils.bvhtree import BVHTree
import bpy

ROOT=Path(__file__).resolve().parents[2]/"制作/角色/来客"


def read(label):
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/(label+".blend")),load_ui=False)
    return bpy.data.objects


def geometry(obj):
    current=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    data=current.data
    data.calc_loop_triangles()
    points=[current.matrix_world@v.co for v in data.vertices]
    faces=[tuple(tri.vertices) for tri in data.loop_triangles]
    return BVHTree.FromPolygons(points,faces,all_triangles=True),points,faces


def check_folds(bvh,faces):
    overlap=[(i,j) for i,j in bvh.overlap(bvh)
             if i<j and set(faces[i]).isdisjoint(faces[j])]
    assert not overlap,overlap[:4]


def rider():
    objects=read("琪琪")
    cloth=objects["Skirt"]
    pole,_,_=geometry(objects["Broomstick"])
    limbs,points,triangles=geometry(objects["Dress"])
    keys=cloth.data.shape_keys.key_blocks
    for a in range(5):
        for b in range(5):
            keys["LiftL"].value=a*.25
            keys["LiftR"].value=b*.25
            bpy.context.view_layer.update()
            fabric,_,faces=geometry(cloth)
            check_folds(fabric,faces)
            assert not fabric.overlap(pole),(a,b,"shaft")
            # Only lower body and lining. The upper piece is sewn into
            # the sleeves, which intentionally meet the bodice.
            crossed=[j for i,j in fabric.overlap(limbs)
                     if max(points[x].z for x in triangles[j])<.92]
            assert not crossed,(a,b,crossed[:4])
    print("PASS 25 skirt poses / zero shaft, lower lining or separated cloth triangle intersections")


def ember():
    objects=read("卡西法")
    flame,points,faces=geometry(objects["Flame"])
    check_folds(flame,faces)
    edges=Counter(tuple(sorted((f[j],f[(j+1)%3]))) for f in faces for j in range(3))
    assert set(edges.values())=={2} and len(points)-len(edges)+len(faces)==2
    print("PASS closed flame volume, edges",len(edges),"triangles",len(faces))
    for name in ("BlinkL","BlinkR","Laugh"):
        obj=objects[name]
        for step in range(21):
            obj.data.shape_keys.key_blocks["Closed"].value=step/20.
            bpy.context.view_layer.update()
            bvh,_,surface=geometry(obj)
            check_folds(bvh,surface)
            assert not flame.overlap(bvh),(name,step)
        print("PASS",name,"21 expression samples / no intersections with flame")


def soot():
    obj=read("煤球")["Down"]
    assert len(obj.data.vertices)%5==0
    cells=Counter()
    for index in range(0,len(obj.data.vertices),5):
        root=(obj.data.vertices[index].co+obj.data.vertices[index+1].co)*.5
        root.z-=.041
        cells[tuple(c>0 for c in root)]+=1
    assert len(cells)==8 and min(cells.values())>340
    print("PASS curved locks",sum(cells.values()),"octants",sorted(cells.values()))


if __name__=="__main__":
    rider()
    ember()
    soot()
