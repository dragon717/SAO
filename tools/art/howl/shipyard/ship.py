"""Rebuild the travelling workshop from source meshes or re-export the saved Blender file."""
import os,sys,json,struct
from pathlib import Path
import numpy as np
import bpy
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
from math import pi,cos,sin
root=Path(__file__).resolve().parent
art=root.parents[3]/'art/world/howl'
out=Path(os.environ['HOME_STAGE'])
scene=bpy.context.scene
sys.dont_write_bytecode=True

def section(name):
    if name not in bpy.data.collections:
        col=bpy.data.collections.new(name)
        scene.collection.children.link(col)
    return bpy.data.collections[name]

def node(name,me,layer):
    obj=bpy.data.objects.new(name,me)
    section(layer).objects.link(obj)
    return obj

def convert(a):
    a=a[:,[0,2,1]].copy()
    a[:,1]*=-1
    return a
def inverse(a):
    a=a[:,[0,2,1]].copy()
    a[:,2]*=-1
    return a

def plate(name,side,positions,normals,uv,faces,tex):
    # Exact Sutherland-Hodgman cut along the keel seam. Interpolate UVs
    # and split normals on the edge. No retopology or repaint outside it.
    vertices=[];triangles=[]
    for f in faces:
        row=np.column_stack((positions[f],normals[f],uv[f]))
        poly=[]
        for j,b in enumerate(row):
            a=row[j-1]
            if (a[0]*side>0)!=(b[0]*side>0):
                v=a*(1.-a[0]/(a[0]-b[0]))+b*(a[0]/(a[0]-b[0]))
                v[0]=0.
                v[3:6]/=max(1.e-7,np.linalg.norm(v[3:6]))
                poly.append(v)
            if b[0]*side>0:poly.append(b)
        if len(poly)<3:continue
        j=len(vertices)
        vertices.extend(poly)
        for t in range(1,len(poly)-1):triangles.append((j,j+t+1,j+t))
    data,ix=np.unique(np.array(vertices,'f'),axis=0,return_inverse=True)
    triangles=ix.ravel()[np.array(triangles)]
    label='CarapaceA' if side<0 else 'CarapaceB'
    me=bpy.data.meshes.new(label)
    me.from_pydata(convert(data[:,:3]).tolist(),[],triangles.tolist())
    me.materials.append(tex)
    layer=me.uv_layers.new(name='Enamel')
    layer.uv.foreach_set('vector',np.column_stack((data[:,6],1.-data[:,7]))[triangles].astype('f').ravel())
    me.polygons.foreach_set('use_smooth',np.ones(len(triangles),bool))
    me.attributes.new('paint_normal','FLOAT_VECTOR','POINT').data.foreach_set('vector',convert(data[:,3:6]).ravel())
    me.attributes.new('paint_uv','FLOAT2','POINT').data.foreach_set('vector',data[:,6:].copy().ravel())
    me.update()
    me.normals_split_custom_set_from_vertices(convert(data[:,3:6]).tolist())
    o=node(label,me,'02  水密舱与卷门')
    o['carapace']=True

def source(name,tex):
    with (out/(name+'.raw')).open('rb') as f:
        v,n=np.fromfile(f,'i',2)
        p=np.fromfile(f,'f',3*v).reshape((-1,3))
        normal=np.fromfile(f,'f',3*v).reshape((-1,3))
        uv=np.fromfile(f,'f',2*v).reshape((-1,2))
        index=np.fromfile(f,'i',n).reshape((-1,3))
        ids=np.fromfile(f,'i',v*4).reshape((-1,4))
        w=np.fromfile(f,'f',v*4).reshape((-1,4))
    # The old cap belonged to the shin mesh. Remove static faces only.
    # The new bulkhead overlaps the cut by at least 15 cm on every side.
    face=p[index]
    bounds=np.maximum(face.min(1),-face.max(1))[:,[0,2]].max(1)
    cut=(bounds<1.899)&(face[:,:,1].min(1)<-3.8)
    assert (ids[index[cut]][w[index[cut]]>.0001]==0).all()
    print(name,'bottom faces removed',int(cut.sum()))
    if name=='legs':
        for side in [-1,1]:
            plate(name,side,p,normal,uv,index[cut],tex)
    index=index[~cut]
    # Five additional soft seams link the face plates to the boiler.
    # Unrelated wing, hip and toe binds remain the exact source values.
    if name!='legs':
        x,y,z=p.T
        def smooth(a,b,t):
            f=np.clip((t-a)/(b-a),0.,1.)
            return f*f*(3-2*f)
        span=abs(z-.47)
        head=smooth(3.45,5.81,x)*(1.-smooth(2.13,3.18,span))*(1.-smooth(2.71,3.57,y))
        head*=smooth(-6.45,-5.3,y)
        mask=(head>.00001)&((ids*w).sum(1)==0)
        brow=smooth(-1.51,-.264,y)
        lower=1.-smooth(-5.16,-4.428,y)
        cheek=smooth(.32,1.51,span)*smooth(-5.874,-4.958,y)*(1.-smooth(-4.61,-3.47,y))
        ids[mask,0]=0
        ids[mask,1]=5
        ids[mask,2]=np.where(y[mask]<-2.,7,6)
        ids[mask,3]=np.where(z[mask]>.47,9,8)
        w[mask,0]=1.-head[mask]
        w[mask,1]=(head*(1.-lower-brow)*(1.-cheek))[mask]
        w[mask,2]=(head*(lower+brow)*(1.-cheek))[mask]
        w[mask,3]=(head*cheek)[mask]
    me=bpy.data.meshes.new(name)
    me.from_pydata(convert(p).tolist(),[],index[:,[0,2,1]].tolist())
    me.materials.append(tex)
    lv=me.uv_layers.new(name='Enamel')
    lv.uv.foreach_set('vector',np.column_stack((uv[:,0],1.-uv[:,1]))[index[:,[0,2,1]]].astype('f4').ravel())
    me.polygons.foreach_set('use_smooth',np.ones(len(index),bool))
    # Keep all vertex weights, including zeros. Skin data is independent
    # of the editable faces, avoiding any lossy GLB rebinding at export.
    for column in range(4):
        me.attributes.new('bind'+str(column),'INT','POINT').data.foreach_set('value',ids[:,column].copy())
        me.attributes.new('weight'+str(column),'FLOAT','POINT').data.foreach_set('value',w[:,column].copy())
    me.attributes.new('paint_normal','FLOAT_VECTOR','POINT').data.foreach_set('vector',convert(normal).ravel())
    me.attributes.new('paint_uv','FLOAT2','POINT').data.foreach_set('vector',uv.ravel())
    me.update()
    me.normals_split_custom_set_from_vertices(convert(normal).tolist())
    obj=node(dict(near='Cowling',far='Horizon',legs='Bore')[name],me,'01  原铸件 · 井口重拓扑')
    obj['ship_skin']=True
    if name=='far':
        obj.hide_render=True
        obj.hide_set(True)
    if name=='near':
        return BVHTree.FromPolygons(p.tolist(),index.tolist(),all_triangles=True)

def enamel():
    paint=bpy.data.materials.new('原壳 · 彩绘与旧搪瓷')
    paint.use_nodes=True
    graph=paint.node_tree
    image=graph.nodes.new('ShaderNodeTexImage')
    image.image=bpy.data.images.load(str(art/'enamel.webp'))
    image.image.pack()
    image.location=(-364,295)
    graph.links.new(image.outputs[0],graph.nodes['Principled BSDF'].inputs['Base Color'])
    return paint

def fit(ns):
    slots={}
    for title,group in ns['groups'].items():
        me=bpy.data.meshes.new(title)
        me.from_pydata([(x,-z,y) for x,y,z in group.vertices],[],group.tri)
        keys={}
        ix=[]
        for color,k in group.colors:
            key=(color,k)
            if key not in slots:
                m=bpy.data.materials.new(str(k)+'-'+color)
                m.diffuse_color=tuple((int(color[j:j+2],16)/255.)**2.2 for j in (0,2,4))+(1.,)
                m.metallic=.0 if k==14 else .77 if k in [3,4] else .04
                m.roughness=1. if k==14 else .36 if k in [3,4] else .69
                m['finish']=k
                slots[key]=m
            if key not in keys:
                keys[key]=len(me.materials)
                me.materials.append(slots[key])
            ix.append(keys[key])
        me.polygons.foreach_set('material_index',np.array(ix,dtype='i'))
        me.polygons.foreach_set('use_smooth',np.array(group.smooth,bool))
        me.update()
        group_id='02  水密舱与卷门' if title.startswith(('Throat','Drum','Track','Shutter','Lift')) else '03  瓦檐 · 舷窗 · 烟囱'
        obj=node(title,me,group_id)
        obj['forged']=True
        v=group.pivot
        obj.location=v.x,-v.z,v.y

def upper_rings():
    # The lower eyes are already authored and painted. Their geometry
    # survives the correction exactly, with its own name and motion.
    if bpy.data.objects['Iris0'].location.z>0:
        for i in [0,1]:
            old=bpy.data.objects['Iris'+str(i)]
            me=old.data
            bpy.data.objects.remove(old,do_unlink=True)
            if not me.users:bpy.data.meshes.remove(me)
            eye=bpy.data.objects['StarPort'+str(i)]
            eye.name='Iris'+str(i)
            eye.data.name=eye.name
    ns={}
    for p in [root.parent/'workshop/workshop.py',root/'upper_rings.py']:
        exec(compile(p.read_text(),str(p),'exec'),ns)
    assert 'StarPort0' not in bpy.data.objects
    fit(ns)
    scene['sight_revision']=2

def correct_face():
    dest=out/'移动城堡外壳与升降舱.blend'
    assert dest.resolve()!=Path(bpy.data.filepath).resolve()
    upper_rings()
    scene.frame_set(1)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)

def sleeve():
    # Preview the same ordering as the Godot mechanism, clearing the outer
    # panels before the two nested sections travel into the empty opening.
    me=bpy.data.objects['Bore'].data
    points=[(v.co.x,v.co.z,-v.co.y) for v in me.vertices]
    faces=[tuple(f.vertices) for f in me.polygons]
    ns={'keel':BVHTree.FromPolygons(points,faces,all_triangles=True)}
    for path in (root.parent/'workshop/workshop.py',root/'well.py'):
        exec(compile(path.read_text(),str(path),'exec'),ns)
    assert not any(key in bpy.data.objects for key in ns['groups'])
    fit(ns)
    for name in ('CarapaceA','CarapaceB','LiftCuff','LiftCollar'):
        obj=bpy.data.objects[name]
        obj.animation_data_clear()
        for t in [1,*range(4,55,3),55,97,*range(100,151,3),151]:
            a=min(1.,max(0.,min(t-1,151-t)/54.))*1.514
            def smooth(lo,hi):
                u=min(1.,max(0.,(a-lo)/(hi-lo)))
                return u*u*(3.-2.*u)
            if name.startswith('Carapace'):
                side=1 if name.endswith('B') else -1
                up=.183*smooth(.01,.359)+.817*smooth(.739,1.258)
                travel=smooth(.083,.764)
                angle=-side*.084*up*(1.-.75*travel)
                obj.location=(side*(.106*up+1.689*travel)-7.07*sin(angle),0,1.595*up+7.07*(cos(angle)-1.))
                obj.rotation_euler.y=angle
                obj.keyframe_insert('rotation_euler',frame=t)
            else:
                obj.location.z=-.937*smooth(.771,1.32)
                if name=='LiftCuff':obj.location.z-=.362*smooth(.929,1.494)
            obj.keyframe_insert('location',frame=t)
    bell=bpy.data.objects['LiftBell']
    bell.shape_key_add(name='Basis')
    tuck=bell.shape_key_add(name='收起折边')
    for pt in tuck.data:
        x,y,z=pt.co
        r=max(.1,abs(x),abs(y))
        factor=(1.418+.142*(r-1.418))/r
        pt.co=(x*factor,y*factor,-6.932+(z+6.932)*.128)
    for t in [1,*range(4,55,3),55,97,*range(100,151,3),151]:
        a=min(1.,max(0.,min(t-1,151-t)/54.))*1.514
        travel=.937*smooth(.771,1.32)+.362*smooth(.929,1.494)
        bell.location.z=1.299-travel
        bell.keyframe_insert('location',frame=t)
        a=travel
        tuck.value=1.-smooth(.911,1.297)
        tuck.keyframe_insert('value',frame=t)
    scene['nested_guide_revision']=1
    scene.frame_set(1)
    bpy.context.view_layer.update()

def upgrade():
    dest=out/'移动城堡外壳与升降舱.blend'
    assert dest.resolve()!=Path(bpy.data.filepath).resolve()
    upper_rings()
    sleeve()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)

def author():
    global scene
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    mat=enamel()
    tree=source('near',mat)
    source('legs',mat)
    source('far',mat)
    ns={'probe':tree,'facades':json.loads((art/'anchors.json').read_text())['windows']}
    for path in (root.parent/'workshop/workshop.py',root/'foundry.py'):
        exec(compile(path.read_text(),str(path),'exec'),ns)
    fit(ns)
    upper_rings()
    sleeve()
    # The two articulated leaves are a sequence of hinged iron-bound staves.
    marker=scene.timeline_markers
    marker.new('锁闭',frame=1)
    marker.new('卷门让出井口',frame=55)
    marker.new('重新合拢',frame=151)
    scene.frame_end=151
    scene.render.fps=60
    scene['slats_each_side']=10
    for side in [-1,1]:
        for i in range(10):
            ob=bpy.data.objects['Shutter'].copy()
            ob.name=('Port' if side==1 else 'Starboard')+str(i).zfill(2)
            section('02  水密舱与卷门').objects.link(ob)
            ob['forged']=False
            for t in [1,*range(4,55,3),55,97,*range(100,151,3),151]:
                u=min(1.,max(0.,min(t-1,151-t)/54.))
                z,y,angle=ns['track']((i+.5)*.159+1.849*u*u*(3.-2.*u))
                ob.location=0,-side*z,y
                ob.rotation_euler.x=-side*angle
                ob.keyframe_insert('location',frame=t)
                ob.keyframe_insert('rotation_euler',frame=t)
    bpy.data.objects['Shutter'].hide_render=True
    bpy.data.objects['Shutter'].hide_set(True)
    scene.unit_settings.system='METRIC'
    scene.frame_set(1)
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                sp=a.spaces.active
                sp.shading.color_type='TEXTURE'
                sp.region_3d.view_distance=23.
                sp.region_3d.view_location=(0,0,-1.1)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'移动城堡外壳与升降舱.blend'),compress=True)

def export():
    scene.frame_set(1)
    graph=bpy.context.evaluated_depsgraph_get()
    metadata=[]
    with (out/'outer.bin').open('wb') as f:
        for o in scene.objects:
            if not (o.get('ship_skin',False) or o.get('forged',False) or o.get('carapace',False)):continue
            skin=1 if o.get('ship_skin',False) else 2 if o.get('carapace',False) else 0
            # The bell's registered rest geometry is deployed. Game and
            # authoring file use the same tuck and travel coefficients.
            rest=skin or o.name=='LiftBell'
            ob=o if rest else o.evaluated_get(graph)
            me=ob.data if rest else ob.to_mesh()
            me.calc_loop_triangles()
            n=len(me.vertices)
            p=np.empty((n,3),'f')
            me.vertices.foreach_get('co',p.ravel())
            matrix=np.asarray(ob.matrix_world.to_3x3(),'f')
            origin=ob.matrix_world.translation
            center=[origin.x,origin.z,-origin.y]
            vert=inverse(p@matrix.T)
            index=np.empty((len(me.loop_triangles),3),'i')
            if skin:
                me.loop_triangles.foreach_get('vertices',index.ravel())
                def attr(name,dim=1,dtype='f'):
                    vals=np.empty((n,dim),dtype)
                    me.attributes[name].data.foreach_get('value' if dim==1 else 'vector',vals.ravel())
                    return vals
                uv=attr('paint_uv',2)
                weights=np.hstack([attr('weight'+str(i)) for i in range(4)]) if skin==1 else None
                ids=np.hstack([attr('bind'+str(i),1,'i') for i in range(4)]) if skin==1 else None
                normals=inverse(attr('paint_normal',3)@np.linalg.inv(matrix))
                arrays=[vert,normals,uv,ids,weights] if skin==1 else [vert,normals,uv]
            else:
                me.loop_triangles.foreach_get('loops',index.ravel())
                count=len(me.loops)
                normal=np.empty((count,3),'f')
                me.corner_normals.foreach_get('vector',normal.ravel())
                normal=inverse(normal@np.linalg.inv(matrix))
                normal/=np.maximum(1.e-7,np.linalg.norm(normal,axis=1,keepdims=True))
                vertices=np.empty(count,'i')
                me.loops.foreach_get('vertex_index',vertices)
                ix=np.empty(len(me.polygons),'i')
                me.polygons.foreach_get('material_index',ix)
                lengths=np.empty_like(ix)
                me.polygons.foreach_get('loop_total',lengths)
                colors=np.array([[*list(m.diffuse_color)[:3],(float(m['finish'])+.5)/16.] for m in me.materials],'f')
                data=np.column_stack((vert[vertices],normal,colors[np.repeat(ix,lengths)]))
                compact,remap=np.unique(data,axis=0,return_inverse=True)
                index=remap.ravel()[index].astype('i')
                arrays=[compact[:,:3],compact[:,3:6],compact[:,6:10]]
                if not rest:ob.to_mesh_clear()
            for a in arrays+[index[:,[0,2,1]]]:
                f.write(a.tobytes('C'))
            metadata.append([o.name,center,len(arrays[0]),index.size,skin])
    print('Export',len(metadata),'parts',sum(x[3]//3 for x in metadata),'triangles')
    (out/'outer.json').write_text(json.dumps(metadata))
if '--glazing' in sys.argv:
    script=root/'reglaze.py'
    exec(compile(script.read_text(),str(script),'exec'),globals())
elif '--upper-rings' in sys.argv:correct_face()
elif '--add-well' in sys.argv:upgrade()
elif '--export-only' not in sys.argv:author()
export()
