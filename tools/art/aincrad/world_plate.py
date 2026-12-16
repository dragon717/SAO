"""Translate an edited Blender shot into instanced surfaces and actual animation samples.
Only the renderer reads these files. The Godot export always uses the Blender scene directly.
"""
from pathlib import Path
import numpy as np,bpy,argparse,sys,os,json
from math import radians
sys.path.insert(0,str(Path(__file__).parent))
from cinema import activate,span,curves,WORK,SRC
from unit import isolate,trim
from radiometry import VTX,buffer
from scan_data import info

def scan(key):
    return {name:'sources/'+key+'/'+name+'.jpg' for name in ['Diffuse','Rough','nor_gl','Displacement'] if (SRC/key/(name+'.jpg')).exists()}

def photograph(key,i):
    data=info(key)
    mat=data['materials'][i]
    pbr=mat['pbrMetallicRoughness']
    def picture(x):
        return 'sources/'+key+'/'+data['images'][data['textures'][x['index']]['source']]['uri']
    maps={'Diffuse':picture(pbr['baseColorTexture'])}
    if 'normalTexture' in mat:maps['nor_gl']=picture(mat['normalTexture'])
    if 'metallicRoughnessTexture' in pbr:maps['arm']=picture(pbr['metallicRoughnessTexture'])
    if mat.get('alphaMode') in ('MASK','BLEND') and (SRC/key/'cutout.png').exists():maps['Alpha']='sources/'+key+'/cutout.png'
    return maps
def outfit(key):
    files=[str(next((WORK/'library').glob(key+str(i)+'.*')).relative_to(WORK)) for i in range(3)]
    return dict(zip(('Diffuse','arm','nor_gl'),files))
class Atlas:
    def __init__(self):
        self.keys={}
        self.entries=[{}]
        self.surfaces=[]
        self.known={}
        self.slopes=[self.add(key,scan(key)) for key in ('grass_ground','aerial_grass_rock','stony_dirt_path','mossy_rock')]
    def add(self,key,record):
        if key not in self.keys:
            self.keys[key]=len(self.entries)
            self.entries.append({'key':key,**record})
        return self.keys[key]
    def id(self,m):
        if m in self.known:return self.known[m]
        k=len(self.surfaces);self.known[m]=k
        name=m.name if m else 'white'
        vals=m or {}
        col=list(vals.get('base',[1.,1.,1.]))[:3]
        scale=list(vals.get('tiling',[1.,1.]))
        strength=float(vals.get('normal_strength',.76))
        metal=float(vals.get('metallic',0.))
        rough=float(vals.get('rough',.711))
        power=float(vals.get('glow',0.))
        turn=float(vals.get('turn',.0))
        style=0;layer=0;weather=.29;cut=0.;frequency=1.
        if 'scan' in vals:
            key=m['scan']
            layer=self.add(key,scan(key));weather=.69
            style=1
            if name in ('Pavement','Tread','Stones','Lichen'):style=2
            if name.startswith('Huckaback'):style=16;weather=.173;frequency=2.
            if name.startswith('Worn brass'):style=17;col=[.361,.197,.064];metal=.821;rough=.34
            if name.startswith('Sill · tufa'):weather=.836;frequency=4.
            if name in ('Tavern roof','Ashlar','Plaster','Sawn','Shingle'):weather=.61
        elif 'source' in vals:
            key=m['source'];index=m['primitive']
            images=photograph(key,index)
            layer=self.add(key+' '+str(index),images)
            style=3;rough=.989;metal=.0;weather=.04
            if 'Alpha' in images:
                style=4;cut=.279
                col=[1.537,1.578,1.129]
            if key in ('food_apple_01','yellow_onion','food_pomegranate_01'):style=5;frequency={'food_apple_01':1.,'yellow_onion':2.,'food_pomegranate_01':3.}[key]
            if key=='wicker_basket_01':style=6
            if 'glass' in name:power=1.79;col=[1.,.673,.367]
        elif 'costume' in vals:
            key=m['costume']
            layer=self.add(key,outfit(key));style=7;rough=.931;metal=.0
        elif name.startswith('Pale pasture'):style=8
        elif name.startswith('Seed stalks'):style=9
        elif name.startswith('Atmosphere · floor two'):style=10
        elif name.startswith('Lake ·'):style=11
        elif name=='Aqua beryl':style=12
        elif name=='Rain':style=13
        elif name in ('Window','Ember pane'):style=14;col=[.041,.073,.091];rough=.167;metal=.413
        elif name.startswith('Woad banner'):style=15
        elif name.startswith(('Hemp','Fabric','Huckaback','Sailcloth','Dyed','Wool','Canvas')):
            style=16
            if name.startswith(('Wool','Canvas','Sailcloth')):
                layer=self.add('poly_wool_herringbone',scan('poly_wool_herringbone'))
                scale=[.2701,.2757];col=[v*4.03 for v in col]
                frequency=3.
        elif name.startswith('Worn brass'):style=17;col=[.361,.197,.064];metal=.821;rough=.34
        elif name.startswith('Lamp ·'):style=18
        elif name.startswith('Aril ·'):style=19;rough=.217
        elif name.startswith(('Earthenware','Indigo slip')):style=20;rough=.328
        elif name.startswith('Pith ·'):style=21;rough=.69
        elif name.startswith('Apple · russet'):style=22;rough=.582
        elif name.startswith('Apple · twig'):style=23;rough=.773
        if name in ('Gilt','Brass','Gunmetal','Verde','Basalt','Timber','Brick','Tuff','Wool','Leaf','Sailcloth','Dyed'):
            defaults={'Gilt':.34,'Brass':.41,'Gunmetal':.39,'Verde':.53}
            rough=defaults.get(name,.746)
        if name.startswith('Rain'):rough=.114
        if name.startswith('Woad'):col=[1.,1.,1.]
        self.surfaces.append({'name':name,'colour':col,'params':[col+[rough],col+[power],scale+[layer,metal],
                       [style,strength,weather,turn],[cut,frequency,0.,0.]]})
        return k

class Set:
    def __init__(self,scene,args):
        self.folder=args.out
        self.folder.mkdir(exist_ok=True,parents=True)
        self.unit=args.unit;self.scene=scene
        self.atlas=Atlas();self.naturals=[]
        if self.unit==10:
            self.naturals=[self.atlas.add(key,scan(key)) for key in ("aerial_ground_rock","aerial_mud_1","forest_leaves_02","leafy_grass","aerial_rocks_01")]
        self.nodes=[];self.pieces=[];self.groups=[];self.shapes=[]
        self.tape={k:(self.folder/(k+'.bin')).open('wb') for k in ('xyz','indices','attributes','morph')}
        self.vertices=0;self.triangles=0;self.deltas=0
        self.start,self.end=span(self.unit)
        isolate(scene,self.unit)
        trim(scene,self.unit)
        activate(scene,(self.start+self.end)//2)
        self.camera=scene.camera
        self.sun=next(o for o in scene.objects if o.type=='LIGHT' and o.data.type=='SUN' and not o.hide_render)
        self.lights=[o for o in scene.objects if o.type=='LIGHT' and o.data.type in ('POINT','AREA','SPOT') and not o.hide_render]
        self.dynamic=[]
        self.fixed=[]
    def geometry(self,ob,mesh):
        if not len(mesh.polygons):return None
        n=len(mesh.vertices);m=len(mesh.loops);s=len(mesh.loop_triangles)
        if not n or not s or not mesh.materials:return None
        shapes=mesh.shape_keys
        if shapes:
            xyz=buffer(mesh,shapes.key_blocks[0].data,'co',n,3)
        else:xyz=buffer(mesh,mesh.vertices,'co',n,3)
        lut=buffer(mesh,mesh.loops,'vertex_index',m,1,np.int32).ravel()
        tris=buffer(mesh,mesh.loop_triangles,'loops',s,3,np.int32)
        ids=buffer(mesh,mesh.loop_triangles,'material_index',s,1,np.int32).ravel()
        norms=buffer(mesh,mesh.corner_normals,'vector',m,3)
        if mesh.uv_layers:uv=buffer(mesh,mesh.uv_layers.active.data,'uv',m,2)
        else:uv=np.zeros((m,2),np.float32)
        color=np.ones((m,4),np.float32)
        layer=mesh.color_attributes.get('Occlusion') or mesh.color_attributes.get('Tint')
        if layer:
            if layer.domain=='CORNER':layer.data.foreach_get('color',color.ravel())
            else:color=buffer(mesh,layer.data,'color',n,4)[lut]
        slots=[self.atlas.id(mat) for mat in mesh.materials]
        allow_alpha=any(self.atlas.surfaces[i]['params'][4][0]>0. for i in slots)
        slot=np.asarray(slots)[ids]
        # Index the original editable points. Only split UVs, tints and normals at face corners.
        idx=lut[tris]
        ok=(idx[:,0]!=idx[:,1])&(idx[:,0]!=idx[:,2])&(idx[:,1]!=idx[:,2])
        idx=idx[ok].astype('<u4')
        slot=slot[ok];f=tris[ok].ravel();s=len(slot)
        if s==0:return None
        attributes=np.empty(s*3,VTX)
        attributes['uv']=np.nan_to_num(uv[f]);attributes['normal'][:,:3]=np.nan_to_num(norms[f])
        attributes['normal'][:,3]=np.repeat(slot,3)
        attributes['shade']=np.clip(color[f],.0,16.)
        assert np.isfinite(xyz).all()
        metas=[self.vertices,self.triangles,n,s,len(self.shapes),0,self.deltas,int(allow_alpha)]
        if shapes:
            for k in list(shapes.key_blocks)[1:]:
                delta=buffer(mesh,k.data,'co',n,3)-xyz
                assert np.isfinite(delta).all()
                self.shapes.append(k)
                self.deltas+=n;metas[5]+=1
                delta.astype('<f4').tofile(self.tape['morph'])
        xyz.astype('<f4').tofile(self.tape['xyz'])
        idx.tofile(self.tape['indices'])
        attributes.tofile(self.tape['attributes'])
        self.vertices+=n;self.triangles+=s
        self.groups.append(metas)
        self.pieces.append(mesh.name)
        return len(self.groups)-1
    def node_table(self):
        deps=bpy.context.evaluated_depsgraph_get()
        by_asset={}
        self.attrs=[]
        self.labels=[]
        for ob in self.scene.objects:
            # The survey mesh beyond the dressed clearings has no faces, only
            # point attributes and a viewport geometry-nodes scatter modifier.
            if 'woodlot_species' in ob:continue
            if ob.type!='MESH' or ob.hide_render or ob.name.startswith(('Air column','Low mist','Ground haze')):continue
            mesh=ob.data
            if ob.modifiers and not mesh.shape_keys:
                ev=ob.evaluated_get(deps)
                full=ev.to_mesh(preserve_all_data_layers=True,depsgraph=deps)
                key=self.geometry(ob,full)
                ev.to_mesh_clear()
            else:
                if mesh not in by_asset:by_asset[mesh]=self.geometry(ob,mesh)
                key=by_asset[mesh]
            if key is None:continue
            # Per-instance material variation and visibility. The first-floor sky is luminous
            # to camera, while the sunlight is explicitly supplied through the outer openings.
            flags=1 if ob.name.startswith(('Floor 02','Salt light','Blown down')) else 3
            tint=list(ob.color[:3])
            if ob.name.startswith('Harvest'):tint=[i*1.066 for i in tint]
            self.attrs.append(tint+[flags])
            self.labels.append(ob.name)
            self.nodes.append((ob,key))
            if ob.parent or any(k.data_path not in ('hide_render','hide_viewport') for k in curves(ob)):self.dynamic.append(len(self.nodes)-1)
        for fp in self.tape.values():fp.close()
        assert self.vertices and self.triangles
        print('FILM SET',self.unit,len(self.nodes),'instances',len(self.groups),'assets',self.vertices,'points',
              self.triangles,'triangles',len(self.atlas.entries),'layers',len(self.shapes),'shape curves',len(self.lights),'emitters',flush=True)
    def matrices(self,indices):
        result=np.empty((len(indices),3,4),np.float32)
        for j,i in enumerate(indices):
            ob,k=self.nodes[i]
            result[j]=np.array(ob.matrix_world,dtype=np.float32)[:3]
            if ob.hide_render and not ob.get("unit"):result[j,:,3]=[0,0,-3934.]
        assert np.isfinite(result).all()
        return result
    def lens(self):
        c=self.camera
        m=c.matrix_world
        optics=c.data
        settings=[optics.sensor_width/(2*optics.lens),optics.dof.focus_distance,
            optics.lens*.0005/optics.dof.aperture_fstop if optics.dof.use_dof else 0.,self.scene.view_settings.exposure]
        return [list(v)+[x] for v,x in zip((m.translation,m.col[0].xyz,m.col[1].xyz,-m.col[2].xyz),settings)]
    def lamps(self):
        records=[]
        for o in self.lights:
            m=o.matrix_world;d=o.data
            is_area=d.type=='AREA'
            x=d.size if is_area else d.shadow_soft_size
            y=d.size_y if is_area and d.shape=='RECTANGLE' else x
            records.append([list(m.translation)+[d.energy],list(m.col[0].xyz)+[x],list(m.col[1].xyz)+[y],
                            list(d.color)+[1. if is_area else .0]])
        return records or [np.zeros((4,4)).tolist()]
    def animate(self):
        s=self.scene
        meta={'name':s.name,'shot':self.unit,'start':self.start,'end':self.end,'shutter':s.render.motion_blur_shutter,
              'sun':list(self.sun.matrix_world.col[2].xyz),'radius':self.sun.data.angle*.5,'sunlight':[i*self.sun.data.energy for i in self.sun.data.color],
              'sky':'qwantani_late_afternoon_puresky' if self.unit<8 else 'kloofendal_38d_partly_cloudy_puresky',
              'rotation':radians(-27.1 if self.unit<8 else -23.),'skylight':.765 if self.unit<8 else .853,
              'lut':self.atlas.keys,'soil':self.atlas.slopes,'naturals':self.naturals,'maps':self.atlas.entries,'materials':self.atlas.surfaces,
              'groups':self.groups,'assets':self.pieces,'objects':self.labels,'instances':len(self.nodes),'vertices':self.vertices,
              'triangles':self.triangles,'weights':len(self.shapes),'lights':[o.name for o in self.lights]}
        times=[];lenses=[];pose=[];lights=[]
        fixed=self.matrices(range(len(self.nodes)))
        for f in range(self.start-1,self.end+2):
            s.frame_set(f)
            lenses.append(self.lens());lights.append(self.lamps())
            pose.append(self.matrices(self.dynamic))
            times.append([k.value for k in self.shapes])
        np.savez(self.folder/'animation.npz',lens=np.asarray(lenses,'f'),poses=np.asarray(pose,'f'),lights=np.asarray(lights,'f'),
                 weights=np.asarray(times,'f'),dynamic=np.asarray(self.dynamic,'i'),matrices=fixed,attrs=np.array(self.attrs,'f'),
                 mesh=np.array([k for o,k in self.nodes],'i'))
        (self.folder/'scene.json').write_text(json.dumps(meta,ensure_ascii=False))
        print('EDIT TRACKS',self.unit,len(self.dynamic),'moving nodes',len(lenses)-2,'exposures',flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--unit',type=int,required=True)
    p.add_argument('--out',type=Path,required=True)
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    stage='forum' if args.unit<8 else 'prairie'
    scene=bpy.context.window.scene=next(s for s in bpy.data.scenes if s.get('stage')==stage)
    shot=Set(scene,args)
    shot.node_table();shot.animate()
