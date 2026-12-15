"""Split the artist's current cabin using the blueprint only as a face map.
The input Blend is never overwritten. The derived file is fully editable.
"""
import bpy,sys,os,json,math
from pathlib import Path
from collections import defaultdict
import numpy as np
from mathutils import Vector as V,Matrix
sys.dont_write_bytecode=True
base=Path(__file__).resolve().parent
out=Path(os.environ['HOME_STAGE'])
sys.path.insert(0,str(base))
import studio
studio.restore(out)
scene=bpy.context.scene
scene.frame_set(1)
ns={}
for filename in ('workshop','fittings','structure','turn_house','loft','attic_layout','hearth','living','carriage'):
    file=base/(filename+'.py')
    exec(compile(file.read_text(),str(file),'exec'),ns)
layout=json.loads(scene['floor_layout'])
originals={o.name:o for o in scene.objects if o.get('room_piece')}
marks=defaultdict(list)
for key,first,last,name in ns['ranges']:
    marks[key].append((first,last,name))
for name,slices in marks.items():
    obj=originals[name]
    me=obj.data
    assert len(ns['groups'][name].tri)==len(me.polygons),(name,len(ns['groups'][name].tri),len(me.polygons))
    used=set()
    for a,b,label in slices:
        assert a<b and not used.intersection(range(a,b)),(name,a,b,label)
        used.update(range(a,b))
print('Checked',len(marks),'original batches',sum(len(s) for s in marks.values()),'face ranges.')
print('Opening pairs',len(ns['apertures']))
if '--check' in sys.argv:sys.exit()
def packed(obj,name,mask):
    src=obj.data
    faces=[src.polygons[k] for k in np.nonzero(mask)[0]]
    # Keep the hand-lettered diffuse rather than the old raised lines
    # which would float between the flexible leaves at close range.
    if name.startswith("MovePage"):
        faces=[t for t in faces if src.materials[t.material_index].get('surface')!=17]
    if not faces:return None
    loops=np.empty(len(src.loops),'i')
    src.loops.foreach_get('vertex_index',loops)
    tex=np.empty((len(loops),2),'f')
    src.uv_layers.active.uv.foreach_get('vector',tex.ravel())
    pts=np.empty((len(src.vertices),3),'f')
    src.vertices.foreach_get('co',pts.ravel())
    uv=tex[np.concatenate([np.arange(t.loop_start,t.loop_start+t.loop_total) for t in faces])]
    used,ix=np.unique(np.concatenate([list(t.vertices) for t in faces]),return_inverse=True)
    ends=np.cumsum([len(t.vertices) for t in faces])[:-1]
    local=pts[used]
    center=(local.min(axis=0)+local.max(axis=0))*.5 if name!=obj.name else np.zeros(3)
    # Reserve the old origin for pieces driven through an authored hinge.
    if name in ('MoveWash0','MoveWash1'):center=np.zeros(3)
    for t in ('MoveLetter','MoveCard'):
        if name!=t:continue
        center=pts[list(faces[0].vertices)].mean(axis=0)
    indices=[v.tolist() for v in np.split(ix.ravel(),ends)]
    pos=(local-center).tolist()
    mid=[t.material_index for t in faces]
    smooth=[t.use_smooth for t in faces]
    # Subdivide paper without changing the original graphic, seal or ink.
    if name in ('MoveLetter','MoveCard'):
        a,b,c,d=[V(pos[i]) for i in indices.pop(0)]
        mt=mid.pop(0)
        smooth.pop(0)
        extra=[]
        nx,ny=24,16
        for j in range(ny+1):
            for i in range(nx+1):
                pos.append(tuple(a.lerp(b,i/nx).lerp(d.lerp(c,i/nx),j/ny)))
                if i and j:
                    z=len(pos)-1
                    indices.append([z-nx-2,z-nx-1,z,z-1])
                    extra.extend([((i-1)/nx,(j-1)/ny),(i/nx,(j-1)/ny),(i/nx,j/ny),((i-1)/nx,j/ny)])
                    mid.append(mt)
                    smooth.append(True)
        uv=np.vstack([uv[4:],np.array(extra,'f')])
    result=bpy.data.meshes.new(name)
    result.from_pydata(pos,[],indices)
    for mat in src.materials:result.materials.append(mat)
    result.polygons.foreach_set('material_index',np.array(mid,'i'))
    result.polygons.foreach_set('use_smooth',np.array(smooth,bool))
    result.uv_layers.new(name='Painting',do_init=False).uv.foreach_set('vector',uv.ravel())
    result.update()
    new=bpy.data.objects.new(name,result)
    new['room_piece']=True
    obj.users_collection[0].objects.link(new)
    new.matrix_world=obj.matrix_world@Matrix.Translation(V(center))
    return new

for key,slices in marks.items():
    obj=originals[key];me=obj.data
    labels=np.zeros(len(me.polygons),'i')
    names=[key]
    for a,b,name in slices:
        if name not in names:names.append(name)
        labels[a:b]=names.index(name)
    obj.name='Source_'+key
    # Assign pieces using artist mesh data. Keep manually moved pivots.
    for i,name in enumerate(names):
        if name!='Replace' and not name.startswith('MoveDrapes'):packed(obj,name,labels==i)
    bpy.data.objects.remove(obj,do_unlink=True)
    if not me.users:bpy.data.meshes.remove(me)

# Give hems and quilts a second skin and real sewn return at the edge.
# Offset inward. Both skins use the same dynamic control lattice at runtime.
def backing(obj,thickness):
    mod=obj.modifiers.new('包边与衬里','SOLIDIFY')
    mod.thickness=thickness
    mod.offset=-.87
    mod.use_even_offset=False
    mod.use_quality_normals=True
    mod.use_rim=True
    mod.thickness_clamp=.68
for o in list(scene.objects):
    if o.name.startswith(('MoveTowel','MoveHandTowel','MoveWash','MoveBlanket','MoveRunner','MoveQuilt')):
        mm=24 if 'Quilt' in o.name else 12 if 'Blanket' in o.name else 7 if 'Towel' in o.name else 4 if 'Runner' in o.name else 2
        backing(o,.001*mm)
    if o.name=='MoonPlush':
        o.name='MoveMoonPlush'
        # Its assembly includes both button eyes, thread and the five
        # stuffed chambers. Keep a model-centred pivot for picking it up.
        center=sum((V(c)for c in o.bound_box),V())/8
        o.data.transform(Matrix.Translation(-center))
        o.location+=center
    if o.name.startswith(('MovePage1','MoveLetter','MoveCard')):
        backing(o,.00058 if 'Page' in o.name else .0011)
# Cut the actual pastries and spread at a real seam. Only the newly
# exposed faces get a crumb finish. Frosting and fruit stay with their half.
import bmesh
def divide(name,plane,css,kind):
    old=bpy.data.objects[name]
    mesh=old.data
    material=bpy.data.materials.new('切面_'+name)
    material.diffuse_color=tuple((int(css[j:j+2],16)/255.)**2.2 for j in (0,2,4))+(1.,)
    material['surface']=kind
    old.name='Template_'+name
    for side in [0,1]:
        clone=old.copy()
        clone.data=mesh.copy()
        clone.name=name+('B' if side else '')
        old.users_collection[0].objects.link(clone)
        clone.data.materials.append(material)
        core=len(clone.data.materials)-1
        for suffix,tone in [('鲜果','bd4044'),('奶油','ffeed0')]:
            extra=bpy.data.materials.new(suffix+name)
            extra.diffuse_color=tuple((int(tone[j:j+2],16)/255.)**2.2 for j in (0,2,4))+(1.,)
            extra['surface']=28
            clone.data.materials.append(extra)
        bm=bmesh.new()
        bm.from_mesh(clone.data)
        cut=bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
            plane_co=(.00113,0.,0.),plane_no=plane,dist=.000001,clear_inner=bool(side),clear_outer=not side)
        boundary=[e for e in cut['geom_cut'] if isinstance(e,bmesh.types.BMEdge) and e.is_boundary]
        faces=bmesh.ops.holes_fill(bm,edges=boundary,sides=0)['faces'] if boundary else []
        if not faces:
            # The wedge is modelled with an open, flat underside.
            coords=[v.co.copy() for e in boundary for v in e.verts]
            if coords:
                corners=sorted(coords,key=lambda q:q.z)
                height=max(q.z for q in coords)-min(q.z for q in coords)
                q=min(q.y for q in coords);r=max(q.y for q in coords)
                vs=[bm.verts.new((.00113,a,corners[0].z+height*b)) for a,b in [(q,0.),(q,1.),(r,1.),(r,0.)]]
                faces=[bm.faces.new(vs if not side else list(reversed(vs)))]
        assert faces,(name,side,len(boundary))
        uv=bm.loops.layers.uv.active
        for face in faces:
            height=face.calc_center_median().z
            face.material_index=core
            if name.startswith('MoveCake') and height>.002:
                face.material_index=core+(1 if height>.031 else 2)
            face.smooth=False
            for corner in face.loops:corner[uv].uv=corner.vert.co.yz*7.
        bm.normal_update()
        bm.to_mesh(clone.data)
        bm.free()
        clone.data.update()
    bpy.data.objects.remove(old,do_unlink=True)
    if not mesh.users:bpy.data.meshes.remove(mesh)
for obj,css,kind in [('MoveCake0','edc486',26),('MoveCake1','f4c983',26),('MoveToast','edc780',26),('MoveCheese','f9d574',27)]:
    divide(obj,(1.,0.,0.),css,kind)

# The sliding panel replaces the original unbroken end rail and collision.
# The gimballed well in the new hull replaces the dummy cage shaft.
for name in ('CarShaft',):
    if name in originals:bpy.data.objects.remove(originals[name],do_unlink=True)
hits=layout['shapes']
end_rail=[s for s in hits if abs(s[0]+8.665)<.007 and abs(s[1]-4.544)<.02 and max(s[12:])>7.9]
assert len(end_rail)==1,end_rail
hits.remove(end_rail[0])
ns.update(layout=layout)
exec(compile((base/'moving_parts.py').read_text(),str(base/'moving_parts.py'),'exec'),ns)
from emit_meshes import emit
for name,obj in emit(ns,'11  窗扇 · 伸缩平台 · 点心').items():
    if name.startswith('MoveCurtain'):backing(obj,.0024)
scene['floor_layout']=json.dumps(layout,ensure_ascii=False,separators=(',',':'))
scene['motion_revision']=1
bpy.context.preferences.filepaths.save_version=0
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'移动城堡内舱·可动.blend'),compress=True)
