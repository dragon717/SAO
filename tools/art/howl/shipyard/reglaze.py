"""Recess the operating windows in the supplied cast. The frame positions
are exported from the game registration. No replacement façades are used.
"""
import bmesh
from pathlib import Path

def planes(row):
    t=row['yaw']
    A=np.array([[cos(t),0.,-sin(t)],[0.,1.,0.],[sin(t),0.,cos(t)]])
    w,h=row['size']
    c=np.array(row['center'])
    # Leave the original eaves beyond the cut. All cut edges end within
    # timber, including the coarse horizon mesh.
    limit=np.array((w*.5+.012,h*.5+.012,row['depth']))
    return A,c,limit

def edit_skin(obj,rows):
    me=obj.data
    n=len(me.vertices)
    def read(label,d,kind='f'):
        a=np.empty((n,d),kind)
        me.attributes[label].data.foreach_get('value' if d==1 else 'vector',a.ravel())
        return a
    mesh=np.empty((n,3),'f')
    me.vertices.foreach_get('co',mesh.ravel())
    pos=inverse(mesh)
    normals=inverse(read('paint_normal',3))
    uv=read('paint_uv',2)
    ids=np.column_stack([read('bind'+str(k),1,'i') for k in range(4)])
    weight=np.column_stack([read('weight'+str(k),1) for k in range(4)])
    indices=np.empty((len(me.polygons),3),'i')
    me.polygons.foreach_get('vertices',indices.ravel())
    original=len(indices)
    rejected=0
    for row in rows:
        axes,c,limit=planes(row)
        local=(pos-c)@axes.T
        region=local[indices]
        mask=((region.min(1)<limit)&(region.max(1)>-limit)).all(1)
        if not mask.any():continue
        cuts=[(np.eye(3)[j]*s,limit[j]) for j,s in [(2,-1),(2,1),(0,1),(0,-1),(1,-1),(1,1)]]
        if row['arch']>0.:
            ry0=row['arch']+.012
            for theta in np.linspace(0.,np.pi,21)[1:-1]:
                vector=np.array((np.cos(theta)/limit[0],np.sin(theta)/ry0,0.))
                cuts.append((vector,1.+vector[1]*(limit[1]-ry0)))
        pieces=[]
        incoming=[]
        cache={}
        def index_of(tri,q):
            d,b=q[:3],q[3:]
            if b.max()>1.-1.e-7:return tri[b.argmax()]
            key=tuple([*tri,*b.round(7)])
            if key not in cache:
                bone={}
                for k,v in enumerate(tri):
                    for slot,w in zip(ids[v],weight[v]):
                        if w>0.:bone[slot]=bone.get(slot,0.)+w*b[k]
                sorted0=sorted(bone.items(),key=lambda p:-p[1])[:4]
                empty=[(0,0.)]*(4-len(sorted0))
                ix,s=zip(*(sorted0+empty))
                normal=b@normals[tri]
                data=(b@pos[tri],normal/max(np.linalg.norm(normal),1.e-7),b@uv[tri],ix,np.array(s)/max(sum(s),1.e-8))
                cache[key]=len(pos)+len(incoming)
                incoming.append(data)
            return cache[key]
        for tri in indices[mask]:
            core=list(np.column_stack((local[tri],np.eye(3))))
            outside=[]
            for direction,bound in cuts:
                if not core:break
                keep=[];fragment=[]
                for j,u in enumerate(core):
                    v=core[(j+1)%len(core)]
                    h0=direction@u[:3]-bound
                    h1=direction@v[:3]-bound
                    (fragment if h0>0. else keep).append(u)
                    if (h0>0.)!=(h1>0.):
                        edge=u+(v-u)*(h0/(h0-h1))
                        keep.append(edge);fragment.append(edge)
                if len(fragment)>2:outside.append(fragment)
                core=keep
            if not core:
                pieces.append(tri)
                continue
            rejected+=1
            for patch in outside:
                loop=[index_of(tri,q) for q in patch]
                for j in range(1,len(loop)-1):
                    face=[loop[0],loop[j],loop[j+1]]
                    if len(set(face))==3:pieces.append(face)
        if incoming:
            cols=list(zip(*incoming))
            pos,normals,uv,ids,weight=[np.concatenate((a,np.array(b,dtype=a.dtype))) for a,b in zip((pos,normals,uv,ids,weight),cols)]
        indices=np.concatenate([indices[~mask],np.array(pieces,'i').reshape((-1,3))])
    if rejected==0:return
    print('Inset',obj.name,'previous triangles',original,'touched',rejected,'now',len(indices))
    # Retain every original index including the independent ankle anchors.
    result=bpy.data.meshes.new(obj.name+' · inset')
    result.from_pydata(convert(pos).tolist(),[],indices.tolist())
    for mat in me.materials:result.materials.append(mat)
    lv=result.uv_layers.new(name='Enamel')
    lv.uv.foreach_set('vector',np.column_stack((uv[:,0],1.-uv[:,1]))[indices].astype('f4').ravel())
    result.polygons.foreach_set('use_smooth',np.ones(len(indices),bool))
    for j in range(4):
        result.attributes.new('bind'+str(j),'INT','POINT').data.foreach_set('value',ids[:,j].copy())
        result.attributes.new('weight'+str(j),'FLOAT','POINT').data.foreach_set('value',weight[:,j].copy())
    result.attributes.new('paint_normal','FLOAT_VECTOR','POINT').data.foreach_set('vector',convert(normals).ravel())
    result.attributes.new('paint_uv','FLOAT2','POINT').data.foreach_set('vector',uv.ravel())
    result.update()
    result.normals_split_custom_set_from_vertices(convert(normals).tolist())
    obj.data=result
    if not me.users:bpy.data.meshes.remove(me)

def remove_lights(obj,rows):
    # Remove the complete old ornamental insert if its centre belongs to a
    # glazed area. The other lanterns and roof details retain artist meshes.
    me=obj.data
    bm=bmesh.new()
    bm.from_mesh(me)
    bm.faces.ensure_lookup_table()
    centres=np.array([list(face.calc_center_median()) for face in bm.faces])
    centres=inverse(centres)
    omit=np.zeros(len(centres),bool)
    for r in rows:
        A,c,limit=planes(r)
        omit|=(np.abs((centres-c)@A.T)<limit+np.array([.074,.068,.02])).all(1)
    bmesh.ops.delete(bm,geom=[bm.faces[i] for i in np.flatnonzero(omit)],context='FACES')
    bm.to_mesh(me)
    bm.free()
    me.update()
    for material in me.materials:
        if material and material.get("finish",0)==5:
            # The small non-opening lights are dimmer than the irises.
            slot=list(me.materials).index(material)
            mat=material.copy()
            mat['finish']=8
            me.materials[slot]=mat

destination=out/'移动城堡外壳与升降舱.blend'
assert destination.resolve()!=Path(bpy.data.filepath).resolve()
assert 'CastGlazing' not in bpy.data.objects
rows=json.loads((out/'apertures.json').read_text())
assert len(rows)==23
for label in ['Cowling','Horizon','Bore']:edit_skin(bpy.data.objects[label],rows)
remove_lights(bpy.data.objects['Lanterns'],rows)
scan=bpy.data.objects['Cowling'].data
probe=BVHTree.FromPolygons([(v.co.x,v.co.z,-v.co.y) for v in scan.vertices],[list(f.vertices) for f in scan.polygons],all_triangles=True)
context={'links':rows,'survey':probe}
for sourcefile in [root.parent/'workshop/workshop.py',root/'reveals.py',root/'cabinetry.py']:
    exec(compile(sourcefile.read_text(),str(sourcefile),'exec'),context)
fit(context)
scene['glazing']=json.dumps(rows,separators=(',',':'))
for r in rows:
    ob=node('窗位 · '+r['name'],None,'04  折叠空间 · 门窗定位')
    x,y,z=r['center']
    ob.location=x,-z,y
    ob.rotation_euler.z=r['yaw']
    ob.empty_display_type='ARROWS'
    ob.empty_display_size=.159
    ob['aperture']=r['name']
scene.frame_set(1)
bpy.context.view_layer.update()
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(destination),compress=True)
