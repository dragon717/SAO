"""Read the edited Blender scene and write native geometry streams to an isolated Godot bake.
Usage: Blender -b source.blend -P transfer.py -- --out build/sky100/game --stage forum
"""
from pathlib import Path
import argparse,sys,os,json,math
import bpy
import numpy as np
from mathutils import Matrix,Vector as V
sys.path.insert(0,str(Path(__file__).parent))
from geometry import WORK,SRC
from plaza import OFFSET
from scan_data import info
conv=Matrix(((1,0,0),(0,0,1),(0,-1,0)))
origins={'forum':V((0,0,OFFSET)),'prairie':V((0,0,OFFSET)),'tower':V((0,0,0))}
def move(v):return [round(x,5) for x in v]
class Geometry:
    def __init__(self,out,stage):
        self.out=out
        out.mkdir(exist_ok=True,parents=True)
        self.stage=stage;self.origin=origins[stage]
        self.s=bpy.context.window.scene=next(x for x in bpy.data.scenes if x.get('stage')==stage)
        self.s.frame_set({'forum':338,'prairie':1180,'tower':1980}[stage])
        self.seen={};self.tiles={};self.meshes={};self.clips=[];self.solids=[];self.tape={};self.opaque=[]
        self.count=0;self.instances=0;self.reduced={}
        self.path=out/(stage+'.meshbin')
        self.bin=self.path.open('wb')
        self.layers=[{'key':'white','map':None}]
        self.lookup={'white':0}
        if (out/'layers.json').exists() and stage!='forum':
            self.layers=json.loads((out/'layers.json').read_text())
            self.lookup={m['key']:i for i,m in enumerate(self.layers)}
    def index(self,key,data):
        if key in self.lookup:return self.lookup[key]
        self.lookup[key]=len(self.layers)
        self.layers.append({'key':key,**data})
        return self.lookup[key]
    def material(self,mat):
        if mat in self.seen:return self.seen[mat]
        layer=0;uvscale=mat.get('tiling',(1.,1.));turn=mat.get('turn',0.)
        emit=mat.get('glow',0)
        rough=mat.get('rough',.77)
        metal=mat.get('metallic',0.)
        base=list(mat.get('base',(1.,1.,1.)))[:3]
        def rel(p):return str(Path(p).relative_to(WORK)) if p else None
        if 'scan' in mat:
            name=mat['scan']
            folder=SRC/name
            layer=self.index(name,{'map':rel(folder/'Diffuse.jpg'),'normal':rel(folder/'nor_gl.jpg'),'rough':rel(folder/'Rough.jpg')})
        elif 'source' in mat:
            key=mat['source'];mi=mat['primitive'];j=info(key)
            sm=j['materials'][mi];folder=SRC/key;pbr=sm['pbrMetallicRoughness']
            def pic(desc):return rel(folder/j['images'][j['textures'][desc['index']]['source']]['uri']) if desc is not None else None
            a=folder/'cutout.png' if sm.get('alphaMode') in ('BLEND','MASK') else None
            layer=self.index(key+' '+str(mi),{'map':pic(pbr['baseColorTexture']),'normal':pic(sm.get('normalTexture')),'arm':pic(pbr.get('metallicRoughnessTexture')),'alpha':rel(a) if a and a.exists() else None})
            rough=.981;metal=.0
            if a and a.exists():base=(1.29,1.38,.98)
        elif 'costume' in mat:
            key=mat['costume'];folder=WORK/'library'
            def costume(i):return rel(next(folder.glob(key+str(i)+'.*')))
            layer=self.index(key,{'map':costume(0),'arm':costume(1),'normal':costume(2)})
            rough=1.05;metal=0.
        elif mat.name=='Glow':emit=.35
        elif mat.name=='Window':base=(.077,.129,.162);rough=.218;metal=.54
        elif mat.name=='Woad banner':base=(1.,1.,1.)
        if mat.name in ('Black iron','Patina','Blocks','Rampart','Plaster','Sawn'):base=[v*.887 for v in base]
        if emit:
            metal=1.+min(3.,emit)
        self.seen[mat]=(layer,base,metal,rough,uvscale,turn)
        return self.seen[mat]
    def emit(self,arr):
        self.bin.write(np.ascontiguousarray(arr).tobytes())
    def proxy(self,ob):
        shape=ob['shape']
        p=conv@ob.location+self.origin
        size=move(abs(k) for k in conv@ob.scale)
        self.solids.append([shape,*move(p),*size,round(ob.rotation_euler.z,6)])
        # Buildings, not courtyards or open arches. These conservative inner
        # boxes stay inside the masonry even when the upper storeys project.
        label=ob.name.removeprefix('∷ ')
        if shape=='box' and label.startswith(('House','East guild','Iron bay','Curtain','Windmill town')):
            if label.startswith('Iron bay'):scale=(.821,.874,.693)
            elif label.startswith('Curtain'):scale=(.872,.736,.573)
            else:scale=(.884,.873,.813)
            self.opaque.append([*move(p),*move(q*v for q,v in zip(size,scale)),round(ob.rotation_euler.z,6)])
    def staticmesh(self,mesh,tag):
        """Build a compact, indexed mesh with true split normals, seam UVs and a material index."""
        if not mesh.uv_layers:return None
        n=len(mesh.vertices);f=len(mesh.loop_triangles);k=len(mesh.loops)
        if not n or not f:return None
        xy=np.empty((n,3),'f');mesh.vertices.foreach_get('co',xy.ravel())
        uv=np.empty((k,2),'f');mesh.uv_layers.active.data.foreach_get('uv',uv.ravel())
        corner=np.empty((k,3),'f');mesh.corner_normals.foreach_get('vector',corner.ravel())
        col=mesh.color_attributes.get('Occlusion') or mesh.color_attributes.get('Tint')
        vtx=np.empty(k,np.int32);mesh.loops.foreach_get('vertex_index',vtx)
        tris=np.empty((f,3),np.int32);mesh.loop_triangles.foreach_get('loops',tris.ravel())
        pid=np.empty(f,np.int32);mesh.loop_triangles.foreach_get('material_index',pid)
        xyz=xy[vtx];colors=np.ones((k,4),'f')
        if col:
            if col.domain=='CORNER':col.data.foreach_get('color',colors.ravel())
            else:
                rgb=np.empty((n,4),'f');col.data.foreach_get('color',rgb.ravel());colors=rgb[vtx]
        params=np.zeros((k,2),'f')
        # Dismiss tiny concealed sub-centimetre details of distant sets, without moving walls or portals.
        a,b,c=xyz[tris[:,0]],xyz[tris[:,1]],xyz[tris[:,2]]
        twice=np.linalg.norm(np.cross(b-a,c-a),axis=1)
        threshold={'abbey':.002,'garden':.0012,'district':.0022,'outskirts':.014,'perimeter':.014,'highstreet':.00051,'market':.00007,'plaza':.00025,'ceiling':.042,'ruin':.002,'labyrinth':.03,'floorband':.013,'keel':.017,'outerwall':.008,'sky_pier':.006,'buttress':.023,'tolbana':.005}.get(tag,1.e-10)
        if mesh.get('source') or mesh.get('role'):threshold=1.e-12
        keep=twice>=threshold
        if not np.count_nonzero(keep):return None
        tris=tris[keep];pid=pid[keep]
        for i in np.unique(pid):
            if not mesh.materials[i]:continue
            layer,base,metal,rough,tiling,turn=self.material(mesh.materials[i])
            ids=np.unique(tris[pid==i].ravel())
            colors[ids,:3]*=base;colors[ids,3]=layer/255.
            params[ids,0]=metal;params[ids,1]=rough
            if turn:
                a=math.cos(turn);b=math.sin(turn);uv[ids]=uv[ids]@np.array([[a,b],[-b,a]],dtype='f')
            if not layer:uv[ids]=0.
            else:uv[ids]/=tiling
        colors[:,:3]=np.sqrt(np.clip(colors[:,:3]/2.,0.,1.))
        uv[:,1]=1.-uv[:,1]
        # Corner uniqueness includes all split channels, preserving hard edges and UV boundaries.
        pos=xyz[:,[0,2,1]].copy();pos[:,2]*=-1
        nr=corner[:,[0,2,1]].copy();nr[:,2]*=-1
        cols=np.rint(255.*np.clip(colors,0.,1.)).astype('u1')
        ids=tris[:,[0,2,1]].ravel()
        key=np.ascontiguousarray(np.column_stack((vtx,np.rint(nr*500),np.rint(uv*6000),cols,np.rint(params*512))),dtype=np.int32)
        unique,remap=np.unique(key.view('V'+str(key.strides[0])).ravel()[ids],return_inverse=True)
        # Reduce to first matching corner using the inverse table.
        take=np.empty(len(unique),np.int32);take[remap]=ids
        m=len(take)
        off=self.bin.tell()
        self.emit(pos[take]);self.emit(nr[take]);self.emit(uv[take]);self.emit(params[take]);self.emit(cols[take]);self.emit(remap.astype('<i4'))
        self.count+=len(tris)
        return {'name':mesh.name,'offset':off,'vertices':m,'triangles':len(tris),'tag':tag,'instances':[]}
    def add(self,ob):
        if ob.get('shape'):self.proxy(ob);return
        if ob.type!='MESH':return
        tag=ob.get('game','')
        # The camera can be carried right up to the east stall. Its suspended
        # pans, fine willow and split pomegranate must retain closed silhouettes.
        if ob.name.startswith(('Linen · held','Pearl slip ·','Pomegranate ·','Harvest ·',
                               'Onion skins','Apple · fine','Apple · splintered')):
            tag='produce'
        elif ob.name.startswith(('Counter ·','wicker_basket_01','Wicker ·','Tarnished coins','food_pomegranate_01')):
            center=ob.matrix_world@((V(ob.bound_box[0])+V(ob.bound_box[6]))*.5)
            if 62.<center.x<66.61 and center.y<0.:tag='produce'
        if not tag or tag in ('pavement','ceiling'):return
        mesh=ob.data
        if tag=='traveller' and not ob.get('route'):return
        # The runtime animates townspeople and wind from a shared clock.
        if tag=='trees' and mesh.get('source') and mesh.get('lod',2)<2:
            import library
            mesh=library.geometry(mesh['source'],0,2)
        if tag=='market' and mesh.get('source','') and mesh.get('lod',0)<2:
            import library
            key=mesh['source']
            if key in ['yellow_onion','food_pomegranate_01','food_apple_01','wicker_basket_01','wooden_bowl_01','wooden_crate_01','wooden_crate_02','wine_barrel_01','wooden_bucket_02']:
                mesh=library.geometry(key,0,2)
        source=mesh.get('source','')
        # Collapse copies only. Leave the costume's shape keys and the artist's meshes untouched.
        ratio=.173 if tag=='traveller' else .155 if source=='shrub_02' else .29 if tag=='market' and source and len(mesh.polygons)>1200 else .53 if tag=='trees' else None
        if tag=='produce':
            # Do not replace fruit with the undeformed library meshes. In
            # particular, preserve the calculated contact points and vertex dye.
            if source in ('food_apple_01','food_pomegranate_01','yellow_onion'):ratio=.316
            elif source=='wicker_basket_01':ratio=.773
            elif mesh.name.startswith('Linen ·'):ratio=.33
            elif mesh.name.startswith('Pomegranate · five'):ratio=.49
            elif mesh.name.startswith('Apple · fine'):ratio=.36
        if ratio and mesh not in self.reduced:
            temp=mesh.copy()
            proxy=bpy.data.objects.new('Runtime LOD',temp)
            self.s.collection.objects.link(proxy)
            if temp.shape_keys:proxy.shape_key_clear()
            modifier=proxy.modifiers.new('Distance','DECIMATE')
            modifier.ratio=ratio;modifier.use_collapse_triangulate=True
            evaluated=proxy.evaluated_get(bpy.context.evaluated_depsgraph_get())
            self.reduced[mesh]=bpy.data.meshes.new_from_object(evaluated)
            bpy.data.objects.remove(proxy,do_unlink=True)
            if not temp.users:bpy.data.meshes.remove(temp)
        mesh=self.reduced.get(mesh,mesh)
        if mesh not in self.meshes:
            self.meshes[mesh]=self.staticmesh(mesh,tag)
        part=self.meshes[mesh]
        if not part:return
        mat=ob.matrix_world
        p=conv@mat.translation+self.origin
        if ob.get('route'):
            x,y,heading,f,duration=ob['route']
            p=conv@V((x,y,.011))+self.origin
        basis=conv@mat.to_3x3()@conv.transposed()
        color=list(ob.color[:3]) if hasattr(ob,'color') else [1.,1.,1.]
        block=[*move(basis.col[0]),*move(basis.col[1]),*move(basis.col[2]),*move(p),*move(color)]
        if tag=='traveller':
            block.extend([float(ob['pace']),float(ob['period'])])
        part['instances'].append(block)
        self.instances+=1
    def build(self):
        for ob in list(self.s.objects):self.add(ob)
        self.bin.close()
        for key in ('cobblestone_floor_08','grass_ground','stony_dirt_path','mossy_rock','rock_pitted_mossy','gravel_road','jolcham_oak_bark_01','medieval_wall_02'):
            self.index(key,{'map':f'sources/{key}/Diffuse.jpg','normal':f'sources/{key}/nor_gl.jpg','rough':f'sources/{key}/Rough.jpg'})
        assert len(self.layers)<256
        chunks=[d for d in self.meshes.values() if d]
        from static_cells import combine
        chunks=combine(self.path,chunks,self.stage)
        (self.out/(self.stage+'.json')).write_text(json.dumps({'pieces':chunks,'shapes':self.solids,'occlusion':self.opaque},separators=(',',':'),ensure_ascii=False))
        (self.out/'layers.json').write_text(json.dumps(self.layers,indent=2,ensure_ascii=False))
        print('EXPORT',self.stage,len(chunks),'draw groups',self.instances,'objects',self.count,'unique triangles',len(self.layers),'layers',len(self.solids),'solids',round(self.path.stat().st_size/1e6,2),'MB',flush=True)
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--stage',choices=tuple(origins),default='forum')
    ap.add_argument('--out',type=Path,default=WORK/'game')
    a=ap.parse_args(sys.argv[sys.argv.index('--')+1:])
    Geometry(a.out,a.stage).build()

