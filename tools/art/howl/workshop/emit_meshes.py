"""Emit the workshop's Y-up mesh batches into a standalone Z-up file."""
import bpy
import numpy as np
import studio

def emit(ns,title):
    made={}
    materials={(int(m.get('surface',-1)),tuple(round(k,4)for k in m.diffuse_color[:3])):m for m in bpy.data.materials}
    for name,part in ns['replacements'].items():
        data=bpy.data.meshes.new(name)
        data.from_pydata([(x,-z,y)for x,y,z in part.vertices],[],part.tri)
        slots={};ix=[]
        for css,k in part.colors:
            rgb=[int(css[i:i+2],16)/255. for i in (0,2,4)]
            color=[c/12.92 if c<.04045 else ((c+.055)/1.055)**2.4 for c in rgb]
            key=(k,tuple(round(v,4)for v in color))
            if key not in materials:
                m=bpy.data.materials.new(f'{k:02d}-{css}')
                m['surface']=k
                m.diffuse_color=color+[1.]
                m.metallic=.6 if k in (3,4) else 0.
                m.roughness=.32 if k==3 else .67
                materials[key]=m
            if key not in slots:
                slots[key]=len(slots)
                data.materials.append(materials[key])
            ix.append(slots[key])
        data.polygons.foreach_set('material_index',np.asarray(ix,'i'))
        data.polygons.foreach_set('use_smooth',np.asarray(part.smooth,bool))
        data.uv_layers.new(name='Painting',do_init=False).uv.foreach_set('vector',np.array(part.uv,'f').ravel())
        data.update()
        obj=bpy.data.objects.new(name,data)
        studio.section(title).objects.link(obj)
        obj['room_piece']=True
        obj.location=studio.to_zup(part.pivot)
        made[name]=obj
    return made
