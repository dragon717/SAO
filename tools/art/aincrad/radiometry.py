"""Bring an edited Blender camera and its evaluated metric meshes into the small-memory film renderer.
The .blend remains the authoring source. All buffers are reproducible intermediates.
"""
from pathlib import Path
import sys,os,json,argparse,math
import bpy,numpy as np
sys.path.insert(0,str(Path(__file__).parent))
from cinema import activate,span,WORK,SRC
from plates import manifest

def buffer(mesh,attr,field,n,width,dtype='f'):
    data=np.empty((n,width),dtype=dtype)
    attr.foreach_get(field,data.reshape(-1))
    return data

VTX=np.dtype([('uv','<f4',(2,)),('normal','<f2',(4,)),('shade','<f2',(4,))])
class Survey:
    def __init__(self,path,scene):
        self.folder=path
        self.scene=scene
        path.mkdir(exist_ok=True,parents=True)
        self.positions=(path/'vertices.bin').open('wb')
        self.attributes=(path/'attributes.bin').open('wb')
        self.shaders={};self.models=[]
        self.maps=[]
        self.groups=[]
        self.n=0
    def shader(self,m):
        if m in self.shaders:return self.shaders[m]
        k=len(self.shaders)
        assert k<2048
        self.shaders[m]=k
        face={'name':m.name,'paint':list(m.get('base',(1.,1.,1.)))[:3],'rough':float(m.get('rough',.726)),
              'metal':float(m.get('metallic',.0)),'power':float(m.get('glow',.0)),'scale':list(m.get('tiling',(1.,1.))),
              'scan':m.get('scan',''),'normal':float(m.get('normal_strength',.757)),'style':0}
        if face['scan']:
            name=face['scan']
            if name not in self.maps:self.maps.append(name)
            face['map']=self.maps.index(name)+1
            face['style']=1
        if m.name.startswith('Recess · windows'):face['style']=2
        if m.name.startswith('Ruby ·'):face['style']=3
        if m.name.startswith('Keel ·'):face['style']=4
        if m.name.startswith(('Windows ·','Glow','Refraction')):face['style']=5
        if m.name.startswith('Garden ·'):face['style']=6
        if m.name.startswith('Fir tips'):face['style']=7
        self.models.append(face)
        return k
    def write(self,ob,mesh):
        if not mesh.vertices or not mesh.polygons or not mesh.materials:return
        s=len(mesh.loop_triangles)
        if not s:return
        n=len(mesh.vertices);m=len(mesh.loops)
        v=buffer(mesh,mesh.vertices,'co',n,3)
        xy=np.asarray(ob.matrix_world,dtype='f')
        v=v@xy[:3,:3].T+xy[:3,3]
        lut=buffer(mesh,mesh.loops,'vertex_index',m,1,np.int32).ravel()
        tris=buffer(mesh,mesh.loop_triangles,'loops',s,3,np.int32)
        pid=buffer(mesh,mesh.loop_triangles,'material_index',s,1,np.int32).ravel()
        uv=buffer(mesh,mesh.uv_layers.active.data,'uv',m,2) if mesh.uv_layers else np.zeros((m,2),'f')
        norms=buffer(mesh,mesh.corner_normals,'vector',m,3)@np.linalg.inv(xy[:3,:3])
        norms/=np.maximum(1.e-9,np.linalg.norm(norms,axis=1)[:,None])
        layer=mesh.color_attributes.get('Tint')
        color=np.ones((m,4),np.float32)
        if layer:
            if layer.domain=='CORNER':layer.data.foreach_get('color',color.ravel())
            else:color=buffer(mesh,layer.data,'color',n,4)[lut]
        f=tris.reshape(-1)
        coords=v[lut[f]].reshape(-1,3,3)
        va,vb,vc=coords.transpose(1,0,2)
        ok=np.linalg.norm(np.cross(vb-va,vc-va),axis=1)>1.e-10
        mids=np.array([self.shader(mat) for mat in mesh.materials],np.uint16)[pid[ok]]
        f=tris[ok].ravel()
        out=np.empty(len(f),VTX)
        out['uv']=uv[f]
        out['normal'][:,:3]=norms[f];out['normal'][:,3]=np.repeat(mids,3)
        out['shade']=color[f]
        xyz=coords[ok]
        assert np.all(np.isfinite(xyz)) and np.isfinite(out['uv']).all()
        self.groups.append({'name':ob.name,'base':self.n,'count':len(xyz),'floor':int(ob.get('floor',0))})
        xyz.astype('<f4',copy=False).tofile(self.positions);out.tofile(self.attributes)
        self.n+=len(xyz)
    def bake(self):
        self.scene.frame_set(1821)
        deps=bpy.context.evaluated_depsgraph_get()
        for ob in self.scene.objects:
            if ob.type!='MESH' or ob.hide_render or ob.name.startswith('Air column'):continue
            assert not ob.animation_data,'Dynamic geometry requires motion records'
            evaluated=ob.evaluated_get(deps)
            data=evaluated.to_mesh(preserve_all_data_layers=True,depsgraph=deps)
            self.write(evaluated,data)
            evaluated.to_mesh_clear()
        self.positions.close();self.attributes.close()
        sun=next(o for o in self.scene.objects if o.type=='LIGHT' and o.data.type=='SUN')
        report={'triangles':self.n,'images':self.maps,'materials':self.models,'groups':self.groups,
                'sun_energy':sun.data.energy,'sun_colour':list(sun.data.color),'angular_radius':sun.data.angle*.5,
                'sky':'qwantani_late_afternoon_puresky','azimuth':math.radians(-74.35)}
        assert os.path.getsize(self.folder/'vertices.bin')==36*self.n
        assert os.path.getsize(self.folder/'attributes.bin')==72*self.n
        (self.folder/'geometry.json').write_text(json.dumps(report,ensure_ascii=False))
        assert sorted([x['floor'] for x in self.groups if x['floor']])==list(range(1,101))
        print('BLENDER GEOMETRY',len(self.groups),'meshes',self.n,'triangles',len(self.maps),'texture sets',len(self.models),'materials',flush=True)
    def camera(self):
        s=self.scene
        manifest(s,self.folder)
        beam={}
        for f in range(1621,2161):
            activate(s,f)
            camera=s.camera
            records=[]
            for sub in (-.5,.0,.5):
                u=f+sub*s.render.motion_blur_shutter
                s.frame_set(math.floor(u),subframe=u%1.)
                m=camera.matrix_world
                c=camera.data
                settings=[c.sensor_width/(2.*c.lens),c.dof.focus_distance,c.lens*.0005/c.dof.aperture_fstop if c.dof.use_dof else 0.,s.view_settings.exposure]
                records.append([list(v)+[x] for v,x in zip((m.translation,m.col[0].xyz,m.col[1].xyz,-m.col[2].xyz),settings)])
            beam[f]=records
        (self.folder/'lenses.json').write_text(json.dumps(beam))
        print('FILM GATES',len(beam),flush=True)
if __name__=='__main__':
    a=argparse.ArgumentParser()
    a.add_argument('folder',type=Path)
    args=a.parse_args(sys.argv[sys.argv.index('--')+1:])
    scene=bpy.context.window.scene=next(s for s in bpy.data.scenes if s.get('stage')=='tower')
    x=Survey(args.folder,scene)
    x.bake();x.camera()
