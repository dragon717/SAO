"""Optics, measured camera dolly paths, exposure, rendering, scene handoff."""
from geometry import *
from surfaces import Nodes, wire, material
import sys
FPS=24
TOTAL=2160
# In/out time (the end is exclusive), set, lens family, scene handles in frames.
SHOTS=[
    (0,4.5,'room','01 · 接入 / Glass'),
    (4.5,7.5,'link','02 · 穿越 / Phase'),
    (7.5,16.5,'forum','03 · 转移门广场 / Threshold'),
    (16.5,22.5,'forum','04 · 黑铁宫 / North Walk'),
    (22.5,28.5,'forum','05 · 拂晓市集 / Pears'),
    (28.5,35,'forum','06 · 东街 / Under the eaves'),
    (35,41.5,'forum','07 · 南缘 / City of Beginnings'),
    (41.5,48,'prairie','08 · 浅草 / Dew'),
    (48,55,'prairie','09 · 遗迹 / On the road'),
    (55,61.5,'prairie','10 · 湖区 / Silver water'),
    (61.5,67.5,'prairie','11 · 迷宫区 / The ascent'),
    (67.5,73.5,'tower','12 · 仰视 / The lip'),
    (73.5,82,'tower','13 · 百层 / Aincrad'),
    (82,90,'tower','14 · 俯瞰 / Above the crown'),
]
STAGES=list(dict.fromkeys(s[2] for s in SHOTS))
def frame(t):return int(round(t*FPS))+1
def span(i):
    a,b,group,name=SHOTS[i-1]
    return frame(a),frame(b)-1
def section(group):
    shots=[i+1 for i,k in enumerate(SHOTS) if k[2]==group]
    return span(shots[0])[0],span(shots[-1])[1]
def shot_for(f):return next(i+1 for i in range(len(SHOTS)) if span(i+1)[0]<=f<=span(i+1)[1])
def target(obj,p,bank=0.,euler=None):
    d=V(p)-obj.location
    m=d.to_track_quat('-Z','Y').to_matrix()@Matrix.Rotation(radians(bank),3,'Z')
    obj.rotation_euler=m.to_euler('XYZ',euler) if euler is not None else m.to_euler()
    return obj.rotation_euler.copy()
def putkey(obj,fields,fr,group='Performance'):
    for k in fields.split():obj.keyframe_insert(data_path=k,frame=fr,group=group)
def keys(obj,field,values,group='Performance'):
    for f,v in values:
        setattr(obj,field,v)
        putkey(obj,field,f,group)
def curves(ob):
    if not ob.animation_data or not ob.animation_data.action:return
    ad=ob.animation_data
    for layer in ad.action.layers:
        for strip in layer.strips:
            b=strip.channelbag(ad.action_slot)
            if b:
                for f in b.fcurves:yield f
def linear(obj):
    for curve in curves(obj):
        for point in curve.keyframe_points:point.interpolation='LINEAR'
def camera(scene,col,shot,knots,lens=42,aperture=5.6,sway=.002,bank=.034,clip=(.025,2200),ratio=1.,steps=6,interval=None):
    """Rows of (t,eye,aim[,focus[,roll[,lens[,T]]]]). Optical focus follows actual metres."""
    first,last=interval or span(shot)
    name=SHOTS[shot-1][3]
    data=bpy.data.cameras.new(name)
    data.sensor_width=36.;data.sensor_fit='HORIZONTAL'
    data.clip_start=clip[0];data.clip_end=clip[1]
    data.dof.use_dof=aperture>0
    data.dof.aperture_blades=9;data.dof.aperture_ratio=ratio
    ob=link(name,data,col)
    marker=scene.timeline_markers.new(name,frame=first);marker.camera=ob
    ob['start']=first;ob['end']=last;ob['shot']=shot
    if not scene.camera:scene.camera=ob
    def row(pt):
        t,co,lp,*rest=pt
        f,r,l,a=(rest+[None]*4)[:4]
        if f is None:f=(V(co)-V(lp)).length
        return [t,*co,*lp,f,r or 0.,l or lens,a if a else aperture]
    knots=np.array([row(k) for k in knots],float)
    def interp(u):
        i=max(0,min(len(knots)-2,np.searchsorted(knots[:,0],u)-1))
        a,b=knots[i:i+2];p,q=knots[max(0,i-1)],knots[min(i+2,len(knots)-1)]
        dt=b[0]-a[0];t=(u-a[0])/dt
        m0=(b-p)*dt/(b[0]-p[0]);m1=(q-a)*dt/(q[0]-a[0])
        return (2*t**3-3*t*t+1)*a+(t*t*t-2*t*t+t)*m0+(-2*t**3+3*t*t)*b+(t*t*t-t*t)*m1
    old=None
    for f in sorted(set([first,last]+list(range(first-steps,last+steps+1,steps)))):
        t=f/FPS
        k=interp((f-first)/(last-first))
        ob.location=V(k[1:4])+sway*V((sin(2.35*t)+.25*sin(6.6*t+.9),.3*sin(3.13*t),.63*sin(t*2.01)+.26*sin(t*4.2)))
        old=target(ob,k[4:7],k[8]+bank*(sin(t*2.4)+.27*sin(t*4.6+.4)),old)
        data.lens=k[9]
        data.dof.focus_distance=max(.001,k[7]);data.dof.aperture_fstop=max(.25,k[10])
        putkey(ob,'location rotation_euler',f,'Dolly')
        putkey(data,'lens',f,'Optics')
        for p in ('focus_distance','aperture_fstop'):data.keyframe_insert('dof.'+p,frame=f,group='Follow focus')
    return ob
def light(col,name,loc,aim,watts,color,width=1.,height=None,angle=None,kind='AREA',spread=155,shadow=True):
    if angle!=None:kind='SUN'
    d=bpy.data.lights.new(name,kind);d.energy=watts;d.color=tint(color);d.use_shadow=shadow
    if kind=='AREA':
        d.shape='RECTANGLE' if height else 'DISK'
        d.size=width
        if height:d.size_y=height
        d.spread=radians(spread)
    elif kind=='SUN':
        d.angle=radians(angle);d.use_shadow_jitter=True
    else:d.shadow_soft_size=width
    ob=link(name,d,col);ob.location=loc
    if aim is not None:target(ob,aim)
    return ob
def world(scene,color=(.33,.47,.64),power=.55,sky=None,rotation=0.,background=None,ceiling=None):
    w=bpy.data.worlds.new(scene.name+' · daylight');w.use_nodes=True
    scene.world=w
    s=Nodes(w.node_tree)
    v=s.node('TexCoord',-8).outputs['Generated']
    if sky:
        scale=s.node('VectorRotate',-7,inputs={'Vector':v,'Angle':rotation},rotation_type='Z_AXIS').outputs[0]
        img=bpy.data.images.load(str(SRC/sky/'sky.hdr'),check_existing=True)
        color=s.node('TexEnvironment',-6,image=img,inputs=[scale]).outputs[0]
        # Keep highlights in the picture. The directional key below supplies the sun for lighting.
        clipped=s.vec('MINIMUM',color,(4.8,4.8,4.8),x=-5)
        eye=s.node('LightPath',-4).outputs['Is Camera Ray']
        color=s.mix(clipped,color,eye,x=-3)
    if ceiling:
        # Seen through kilometres of haze. A separate mesh carries the ribs at the rim.
        z=s.node('SeparateXYZ',-6,inputs=[v]).outputs[2]
        veil=s.ramp(z,[(.005,0.),(.055,.065),(.168,.53),(.34,.95),(.69,1.)],-4)
        swirl=s.noise(v,3.2,5,.61,-5)
        steel=s.ramp(swirl,[(.13,(.37,.45,.54)),(.72,(.65,.735,.925))],-3)
        color=s.mix(color,s.product(steel,ceiling,-2),veil,x=-1)
    b=s.node('Background',1,inputs=[color,power])
    out=b.outputs[0]
    if background is not None:
        seen=s.node('LightPath',0).outputs['Is Camera Ray']
        bg=s.node('Background',1,inputs=[background,1.])
        out=s.node('MixShader',3,inputs=[seen,b.outputs[0],bg.outputs[0]]).outputs[0]
    s.node('OutputWorld',5,inputs=[out])
    return w
def air(col,name,center,size,density,shade=(.75,.83,.99),g=.35,noise=0,scale=1.,glow=0,phase=0):
    mat,s=material(name)
    if noise:
        p=s.node('TexCoord',-7).outputs['Object']
        mask=s.noise(p,scale,4,.63,-5)
        density=s.math('MULTIPLY',s.ramp(mask,[(.18,1.-noise),(.8,1.)],-3),density,x=0)
    k=s.node('VolumePrincipled',3,inputs={'Color':shade,'Density':density,'Anisotropy':g,'Emission Color':shade,'Emission Strength':glow})
    s.output(None,5,vol=k.outputs['Volume'])
    b=Batch();b.box(center,size,mat)
    ob=b.put(name,col);ob.display_type='WIRE'
    return ob
def optics(scene,threshold=1.38,strength=.062,size=.48,streak=0.):
    t=bpy.data.node_groups.new(scene.name+' · lens','CompositorNodeTree')
    scene.compositing_node_group=t
    t.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    s=Nodes(t)
    src=s.node('CompositorNodeRLayers',-2,scene=scene)
    v=src.outputs['Image']
    for i,(kind,power,thresh) in enumerate([('Fog Glow',strength,threshold),('Streaks',streak,threshold*2.4)]):
        if not power:continue
        n=s.node('CompositorNodeGlare',2*i,label='Optical scatter',inputs={'Image':v,'Type':kind,'Quality':'Medium','Threshold':thresh,'Strength':power,'Saturation':.825,'Size':size,'Streaks':2,'Iterations':3,'Fade':.92,'Color Modulation':.05})
        v=n.outputs['Image']
    s.node('NodeGroupOutput',5,inputs=[v])
def setup(scene,group):
    scene.name=('%02d  '%(STAGES.index(group)+1))+{'room':'暗室','link':'光纤','forum':'起始之城镇','prairie':'第一层 · 北境','tower':'艾恩葛朗特 · 百层'}[group]
    scene['stage']=group
    scene.frame_start,scene.frame_end=section(group)
    scene.unit_settings.system='METRIC'
    r=scene.render
    r.engine='BLENDER_EEVEE';r.resolution_x=3840;r.resolution_y=2160;r.resolution_percentage=100;r.fps=FPS
    r.image_settings.file_format='PNG';r.image_settings.color_mode='RGB';r.image_settings.color_depth='16'
    r.filepath='//renders/'+group+'/';r.use_persistent_data=True
    r.use_motion_blur=True;r.motion_blur_shutter=.48
    r.use_compositing=True;r.compositor_device='GPU'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    e=scene.eevee;e.taa_render_samples=32;e.shadow_ray_count=2;e.shadow_step_count=8;e.shadow_pool_size='512'
    e.gi_cubemap_resolution='1024'
    e.use_fast_gi=True;e.fast_gi_method='GLOBAL_ILLUMINATION';e.fast_gi_distance=3.1;e.fast_gi_quality=.5;e.fast_gi_ray_count=3
    e.use_volumetric_shadows=True;e.volumetric_shadow_samples=14;e.volumetric_tile_size='4';e.volumetric_samples=96;e.volumetric_sample_distribution=.59
    e.use_volume_custom_range=True;e.volumetric_start=.08;e.volumetric_end=220
    e.motion_blur_steps=1;e.bokeh_max_size=136
    scene.cycles.samples=32;scene.cycles.max_bounces=6;scene.cycles.diffuse_bounces=2
    scene.cycles.glossy_bounces=3;scene.cycles.volume_bounces=1;scene.cycles.use_denoising=True
    scene.cycles.sample_clamp_indirect=4.;scene.cycles.adaptive_threshold=.045
    scene.cycles.adaptive_min_samples=4
    return scene
def activate(scene,f):
    cameras={o.get('shot'):o for o in scene.objects if o.type=='CAMERA' and o.get('shot')}
    if shot_for(f) in cameras:scene.camera=cameras[shot_for(f)]
    scene.frame_set(f)
def inspect_view(scene):
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.clip_end=60000.;space.clip_start=.01
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='MATERIAL'
                space.shading.light='STUDIO'
def save(scene,dest,pack=False):
    activate(scene,scene.frame_start)
    inspect_view(scene)
    if pack:bpy.ops.file.pack_all()
    bpy.context.preferences.filepaths.save_version=0
    dest=Path(dest);dest.parent.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True,relative_remap=False)
def render(scene,out,frames,width=960,samples=8,cycles=False,test=True,quality=98):
    path=Path(out);path.mkdir(parents=True,exist_ok=True)
    r=scene.render
    r.resolution_x=width;r.resolution_y=int(width*9/16);r.resolution_percentage=100
    r.image_settings.file_format='JPEG';r.image_settings.quality=quality
    if cycles:
        prefs=bpy.context.preferences.addons['cycles'].preferences
        try:
            prefs.compute_device_type='METAL';prefs.refresh_devices()
            for d in prefs.devices:d.use=d.type=='METAL'
            if any(d.use for d in prefs.devices):scene.cycles.device='GPU'
        except Exception:pass
        r.engine='CYCLES';scene.cycles.samples=samples
    else:
        scene.eevee.taa_render_samples=samples
        if test and width<1500:
            scene.eevee.shadow_ray_count=1;scene.eevee.fast_gi_ray_count=2;scene.eevee.volumetric_samples=min(64,scene.eevee.volumetric_samples)
            scene.eevee.bokeh_max_size*=width/3840
    import time
    for f in frames:
        fn=path/('%04d.jpg'%f)
        if not test and fn.exists():continue
        t=time.monotonic()
        activate(scene,f)
        r.filepath=str(fn.with_suffix('.working.jpg'))
        bpy.ops.render.render(write_still=True)
        os.replace(r.filepath,fn)
        print('FRAME',f,scene.camera.name,round(time.monotonic()-t,3),flush=True)

