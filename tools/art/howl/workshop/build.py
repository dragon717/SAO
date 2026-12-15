"""Generate or re-export the editable cabin. Run only with Blender in background."""
import bpy,sys,os,json,struct
from pathlib import Path
from mathutils import Vector as V
import numpy as np

out=Path(os.environ['HOME_STAGE'])
folder=Path(__file__).resolve().parent
sys.path.insert(0,str(folder))
sys.dont_write_bytecode=True
import studio

bpy.context.preferences.filepaths.save_version=0
def linear(css):
    v=[int(css[i:i+2],16)/255 for i in (0,2,4)]
    return tuple((x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in v)+(1.,)

def author():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ns={}
    for name in ('workshop','fittings','structure','turn_house','loft','attic_layout','hearth','living','carriage'):
        path=folder/(name+'.py')
        if path.exists():exec(compile(path.read_text(),str(path),'exec'),ns)
    groups=ns['groups']
    colors={}
    texture={}
    for name in sorted(list(out.glob('ornament_*.png'))+[out/(n+'.png') for n in ['oak','plaster','stone','wood','metal','char','ash','end','cracks']]):
        img=studio.image(name)
        img.use_fake_user=True
        texture[name.stem]=img
    def surface(k):
        key='ornament_'+str(k-32) if k>=32 else {1:'oak',2:'plaster',3:'metal',4:'metal',19:'stone'}.get(k)
        return texture.get(key)
    def collection(t):
        if t.startswith(('Hearth','Hutch','Clock','MoveShell')):return '03  火炉厨房 · 砖石与器皿'
        if t.startswith("Car"):return "01  升降台与绞盘"
        if t in ["LiftLobby","MoveLiftR","MoveLiftL"]:return "02  门厅与绿门"
        if t.startswith(("Chart","Breakfast","WindowSeat","Sunroom","Bread","Table","Buffet")):return "04  阳光餐区与舵台"
        if t.startswith(("Stair","Gallery","MoveSun","MoveMoon","MoveHat","MoveBath")):return "05  楼梯与走廊"
        if t.startswith(("Moon","Night","Canopy","Scholar")):return "06  哈尔的卧室"
        if t.startswith(("Millinery","Sew","Sophie","MoveFlower")):return "07  苏菲的房间"
        if t.startswith(("Bath","MoveSketch","Enamel")):return "08  浴室"
        if t.startswith(("Awning","MoveWash","Terrace")):return "09  阳台"
        return "00  木梁与墙体"
    for title,group in groups.items():
        me=bpy.data.meshes.new(title)
        pivot=group.pivot
        me.from_pydata([(x,-z,y) for x,y,z in group.vertices],[],group.tri)
        slots={}
        indices=[]
        for color,k in group.colors:
            key=(color,k)
            if key not in colors:
                mat=bpy.data.materials.new('%02d-%s'% (k,color))
                mat.diffuse_color=linear(color)
                mat['surface']=k
                mat.metallic=.64 if k in (3,4) else 0
                mat.roughness=.28 if k in (3,5) else .72
                studio.map_layer(mat,surface(k))
                colors[key]=mat
            if key not in slots:
                slots[key]=len(me.materials)
                me.materials.append(colors[key])
            indices.append(slots[key])
        me.polygons.foreach_set('material_index',np.asarray(indices,dtype=np.int32))
        me.polygons.foreach_set('use_smooth',np.asarray(group.smooth,dtype=bool))
        layer=me.uv_layers.new(name='Painting',do_init=False)
        layer.uv.foreach_set('vector',np.asarray(group.uv,dtype=np.float32).ravel())
        me.update()
        obj=bpy.data.objects.new(title,me)
        studio.section(collection(title)).objects.link(obj)
        obj['room_piece']=True
        obj.location=(pivot.x,-pivot.z,pivot.y)
    scene=bpy.context.scene
    kitchen=studio.fire_and_lift(out,ns['stove_origin'],ns['S'])
    studio.lighting_and_lenses(out,kitchen,ns['stove_origin'],ns['S'])
    scene['floor_layout']=json.dumps(dict(shapes=ns['shapes'],sockets=ns['sockets']),separators=(',',':'))
    scene.unit_settings.system='METRIC'
    bpy.context.view_layer.update()
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                a.spaces.active.shading.color_type='MATERIAL'
                a.spaces.active.region_3d.view_location=(0,0,2)
                a.spaces.active.region_3d.view_distance=15.
    studio.inspection_view()
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'移动城堡内舱.blend'),compress=True)

def collect(obj,graph):
    ob=obj.evaluated_get(graph)
    mesh=ob.to_mesh()
    mesh.calc_loop_triangles()
    n=len(mesh.loops)
    vert=np.empty((len(mesh.vertices),3),np.float32)
    mesh.vertices.foreach_get('co',vert.ravel())
    idx=np.empty(n,np.int32);mesh.loops.foreach_get('vertex_index',idx)
    pos=vert[idx].astype('f4')
    norm=np.empty((n,3),np.float32);mesh.corner_normals.foreach_get('vector',norm.ravel())
    uv=np.empty((n,2),np.float32);mesh.uv_layers.active.uv.foreach_get('vector',uv.ravel())
    mi=np.empty(len(mesh.polygons),np.int32);mesh.polygons.foreach_get('material_index',mi)
    sizes=np.empty(len(mi),np.int32);mesh.polygons.foreach_get('loop_total',sizes)
    mat=np.array([[*list(m.diffuse_color),float(m.get('surface',0))] for m in mesh.materials],np.float32)[np.repeat(mi,sizes)]
    loops=np.empty((len(mesh.loop_triangles),3),np.int32);mesh.loop_triangles.foreach_get('loops',loops.ravel())
    transform=ob.matrix_world.copy()
    if obj.name.startswith('Car'):
        transform=ob.matrix_local.copy()
        transform.translation.x+=10.
    elif obj.name=='MoveShell':
        transform=transform.Translation(transform.translation)
    axes=np.asarray(transform.to_3x3(),dtype='f4')
    origin=transform.translation
    ob.to_mesh_clear()
    def conv(arr):
        a=arr[:,[0,2,1]].copy()
        a[:,2]*=-1
        return a
    normal=norm@np.linalg.inv(axes)
    normal/=np.maximum(1.e-10,np.linalg.norm(normal,axis=1,keepdims=True))
    data=np.column_stack((conv(pos@axes.T),conv(normal),uv,mat))
    data,renumber=np.unique(data,axis=0,return_inverse=True)
    ix=renumber.ravel()[loops]
    return [obj.name,np.array([origin.x,origin.z,-origin.y],dtype='f4'),data.astype('f4'),ix.astype('i4')]

def export():
    bpy.context.scene.frame_set(1)
    graph=bpy.context.evaluated_depsgraph_get()
    studio.restore(out)
    batches=[collect(o,graph) for o in bpy.context.scene.objects if o.type=='MESH' and (not o.hide_render or o.name=='CarRamp') and o.get('room_piece',False)]
    meta=json.loads(bpy.context.scene['floor_layout'])
    print('CABIN',len(batches),'batches',sum(len(b[2]) for b in batches),'verts',sum(len(b[3]) for b in batches),'triangles')
    meta['parts']=[]
    with (out/'home.bin').open('wb') as f:
        for name,origin,arr,idx in batches:
            ao=np.ones(len(arr),np.float32)
            meta['parts'].append([name,origin.tolist(),len(arr),idx.size])
            for data in (arr[:,0:3],arr[:,3:6],arr[:,6:8],arr[:,8:12],np.column_stack((arr[:,12],ao)),idx[:,[0,2,1]]):
                f.write(data.tobytes('C'))
    (out/'home.json').write_text(json.dumps(meta,ensure_ascii=False),encoding='utf-8')
if '--export-only' not in sys.argv:author()
export()
