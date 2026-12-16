"""Render a single unit from its edited scene. Camera culling is per shot, never per frame."""
from cinema import *
import math
def isolate(s,shot):
    # Broad rectangles preserve shadow casters and reflections outside the film gate.
    # Static sweeps never vary as the camera moves within a shot.
    first,last=span(shot);activate(s,(first+last)//2)
    if shot==10:
        from shallows import reflection_settings
        reflection_settings(s)
    if s.get('stage')!='forum':return
    count=0;masked=0
    for obj in list(s.objects):
        if obj.type not in ('MESH','CURVE','FONT','LIGHT') or obj.hide_render:continue
        count+=1
        if obj.type=='LIGHT':
            if obj.data.type=='SUN':continue
            if shot==5 and not obj.name.startswith(('Market','Scale')):obj.hide_render=True
            continue
        mat=obj.get('game','')
        if mat=='pavement' or obj.name.startswith(('Low mist','Substrate','Floor 02','Filament')):continue
        box=obj.bound_box
        mn=obj.matrix_world@V(box[0]);mx=obj.matrix_world@V(box[6])
        center=(mx+mn)*.5
        radius=.5*(mx-mn).length
        if obj.get('route'):
            p=obj.get('route')
            center.x=p[0];center.y=p[1]
            radius+=5.8*obj.get('pace',0)
        x,y,z=center
        if radius>610:continue
        visible=True
        if shot==3:
            visible=(-24-radius<y<192+radius and -116-radius<x<141+radius)
            if mat=='traveller':visible=y>3-radius and y<97+radius and abs(x)<32+radius
        elif shot==4:
            visible=26-radius<y<204+radius and abs(x)<97+radius
            if mat=='traveller':visible=44-radius<y<131+radius and abs(x)<22+radius
        elif shot==5:
            visible=46-radius<x<109+radius and abs(y)<24+radius
            if mat=='traveller':visible=False
        elif shot==6:
            visible=(x>65-radius and abs(y)<max(31,.28*x)+radius)
            if mat=='traveller':visible=x>68-radius and abs(y)<9+radius
        elif shot==7:
            visible=x>-376-radius and y>-179-radius
        if not visible:
            obj.hide_render=True;masked+=1
    print('SET',shot,'held out',masked,'of',count,flush=True)
    # Resolve only the slicing density that the clip uses.
    e=s.eevee
    e.volumetric_tile_size='8'
    e.volumetric_samples=72
    if shot==5:
        e.volumetric_end=15.
        e.use_volumetric_shadows=False
        e.fast_gi_distance=.79
        e.fast_gi_thickness_near=.054
        s.render.motion_blur_shutter=.312
        e.use_raytracing=False
    if shot in (3,4,6):
        e.volumetric_end=230.
        e.fast_gi_distance=3.4
        e.fast_gi_thickness_near=.216
    e.fast_gi_ray_count=2
    e.shadow_ray_count=1
    e.shadow_step_count=7
def trim(scene,shot):
    """Drop other shots in the disposable render process only, after saving the edit master."""
    # Use the same fixed masks for all frames. Do not remove animated visibility
    # outside the camera range (e.g. a first or last bird disappearing in the cut).
    lost=[]
    for ob in list(scene.objects):
        if ob.type not in ("MESH","CURVE","FONT","LIGHT","LIGHT_PROBE","EMPTY"):continue
        unit=ob.get("unit")
        if unit is not None and unit!=shot:
            lost.append(ob)
            continue
        if ob.type=="LIGHT_PROBE" and shot!=10:lost.append(ob);continue
        if ob.get("shape"):lost.append(ob);continue
        if scene.get('stage')=='forum' and ob.hide_render and not ob.name.startswith("Bird"):
            if not any(k.data_path=="hide_render" for k in curves(ob)):lost.append(ob)
    if lost:bpy.data.batch_remove(ids=lost)
    bpy.data.orphans_purge(do_recursive=True)
    print('RESIDENT',len(scene.objects),'objects',len(bpy.data.meshes),'meshes',len(bpy.data.images),'images',flush=True)

def batch(scene,shot,path,width,samples,start=None,end=None,quality=99):
    """For long runs keep Blender and its shader caches resident. Respect existing valid frames."""
    folder=Path(path);folder.mkdir(exist_ok=True,parents=True)
    first,last=span(shot)
    scene.frame_start=max(first,start or first)
    scene.frame_end=min(last,end or last)
    assert scene.frame_start<=scene.frame_end
    scene.eevee.taa_render_samples=samples
    r=scene.render
    r.resolution_x=width;r.resolution_y=width*9//16;r.resolution_percentage=100
    r.image_settings.file_format='JPEG';r.image_settings.quality=quality
    r.use_overwrite=False;r.use_placeholder=False;r.filepath=str(folder)+'/'
    r.use_file_extension=True
    activate(scene,scene.frame_start)
    import time
    start_time=time.monotonic()
    def progress(scene,*args):
        nonlocal start_time
        now=time.monotonic()
        print('FRAME',scene.frame_current,'unit',shot,round(now-start_time,3),flush=True)
        start_time=now
    bpy.app.handlers.render_write.append(progress)
    try:bpy.ops.render.render(animation=True)
    finally:bpy.app.handlers.render_write.remove(progress)
    for f in range(scene.frame_start,scene.frame_end+1):
        target=folder/('%04d.jpg'%f)
        if not target.exists():raise FileNotFoundError(str(target))
        with target.open('rb') as h:
            h.seek(-2,2)
            if h.read()!=b'\xff\xd9':raise ValueError('Truncated '+str(target))

