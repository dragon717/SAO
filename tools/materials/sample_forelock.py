"""Visibility measurements on the actual Blender head and combed clumps.
Run on the saved .blend. The output contains measurements, never pictures.
"""
from pathlib import Path
import math,sys
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
out.parent.mkdir(parents=True,exist_ok=True)
arm=bpy.data.objects['AincradHumanoid']
arm.data.pose_position="REST"
bpy.context.view_layer.update()
graph=bpy.context.evaluated_depsgraph_get()

def tree(names,surface=None):
    positions=[]
    faces=[]
    for name in names:
        obj=bpy.data.objects[name].evaluated_get(graph)
        mesh=obj.to_mesh()
        base=len(positions)
        positions.extend(obj.matrix_world@v.co for v in mesh.vertices)
        for f in mesh.polygons:
            if not surface or mesh.materials[f.material_index].name==surface:
                faces.append([i+base for i in f.vertices])
        obj.to_mesh_clear()
    print(names,len(positions),len(faces),flush=True)
    return BVHTree.FromPolygons(positions,faces)

face=tree(['Face'],'Skin')
hair=tree(['Locks','Flyaways'])
n=120
m=136
rays=[]
directions=[]
for j in range(n):
    z=(j+.5)/n
    az=j*2.399963229728653
    x=math.cos(az)*math.sqrt(1.-z*z)
    y=math.sin(az)*math.sqrt(1.-z*z)
    directions.append((x,y,z))
    rays.append(Vector((x,-z,y)))
heights=[]
raster=[]
visibility=[]
for j in range(m):
    z=1.624+(1.537+(j+.5)/m*.26-1.65)*1.021
    for i in range(m):
        x=((i+.5)/m-.5)*.208*1.014
        point,norm,idx,distance=face.ray_cast(Vector((x,-.36,z)),Vector((0.,1.,0.)),.4)
        if point is None or point.y>-.002:continue
        start=point+Vector((0.,-.0003,0.))
        raster.append((j,i))
        heights.append((x,point.y,z))
        visibility.append([float(hair.ray_cast(start,d,.29)[2] is None) for d in rays])
np.savez_compressed(out,coords=np.array(raster,dtype=np.int32),directions=np.array(directions,dtype=np.float32),
    xyz=np.array(heights,dtype=np.float32),clear=np.array(visibility,dtype=np.float32),width=m)
print("face samples",len(raster),"rays",len(raster)*n,"visible fraction",float(np.mean(visibility)))
