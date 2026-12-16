"""Bound the resident film-buffer footprint for Apple unified memory.
The windows are translated parts of one physical 36 mm film gate. No image scaling.
"""
from pathlib import Path
def partitions(w,h,nx,ny,pad):
    assert w%nx==0 and h%ny==0
    for j in range(ny):
        for i in range(nx):
            x=max(0,i*w//nx-pad);y=max(0,j*h//ny-pad)
            x1=min(w,(i+1)*w//nx+pad);y1=min(h,(j+1)*h//ny+pad)
            yield (i+j*nx,x,y,x1,y1)

def plate(args):
    import bpy,time
    from cinema import shot_for,span,activate,curves
    from unit import isolate,trim
    s=bpy.context.window.scene=next(o for o in bpy.data.scenes if o.get('stage')==args.stage)
    isolate(s,args.shot)
    trim(s,args.shot)
    first,last=span(args.shot)
    first=max(first,args.interval[0]);last=min(last,args.interval[1])
    assert first<=last
    s.frame_start=first;s.frame_end=last
    activate(s,first)
    camera=s.camera.data
    initial=camera.sensor_width
    sensor_curves=[c for c in curves(camera) if c.data_path=='sensor_width']
    s.eevee.taa_render_samples=args.samples
    if args.pool:s.eevee.shadow_pool_size=str(args.pool)
    if args.light:
        s.eevee.gi_cubemap_resolution='512'
        s.eevee.volumetric_tile_size='8'
        s.eevee.shadow_pool_size='256'
    r=s.render
    r.resolution_percentage=100
    r.image_settings.file_format='OPEN_EXR'
    r.image_settings.color_depth='16'
    r.image_settings.color_mode='RGB'
    r.image_settings.exr_codec='ZIPS'
    r.use_overwrite=False;r.use_placeholder=False
    r.use_file_extension=True
    exposure={}
    for f in range(first,last+1):
        s.frame_set(f)
        exposure[f]=s.view_settings.exposure
    path=Path(args.path)
    path.mkdir(exist_ok=True,parents=True)
    import json
    (path/'meta.json').write_text(json.dumps({'exposure':exposure,'look':s.view_settings.look,'transform':s.view_settings.view_transform,
        'width':3840,'height':2160,'nx':args.cols,'ny':args.rows,'pad':args.pad,'first':first,'last':last,'shot':args.shot}))
    start=time.monotonic();index=-1
    def progress(scene,*unused):
        nonlocal start
        now=time.monotonic()
        print('WINDOW',index,'frame',scene.frame_current,'seconds',round(now-start,3),flush=True)
        start=now
    bpy.app.handlers.render_write.append(progress)
    try:
        w,h=3840,2160
        for index,x,y,x1,y1 in partitions(w,h,args.cols,args.rows,args.pad):
            if args.only>=0 and index!=args.only:continue
            tw=x1-x;th=y1-y
            initial_key=camera.sensor_width
            activate(s,first)
            camera.sensor_fit='HORIZONTAL'
            scale=tw/w
            for c in sensor_curves:
                for kp in c.keyframe_points:
                    kp.co.y*=scale;kp.handle_left.y*=scale;kp.handle_right.y*=scale
            camera.sensor_width=initial*scale
            camera.shift_x=((x+x1)-w)*.5/tw
            camera.shift_y=(h-(y+y1))*.5/tw
            r.resolution_x=tw;r.resolution_y=th
            subdir=path/str(index);subdir.mkdir(exist_ok=True)
            r.filepath=str(subdir)+'/'
            print('FILM GATE',index,x,y,x1,y1,camera.shift_x,camera.shift_y,flush=True)
            bpy.ops.render.render(animation=True)
            for f in range(first,last+1):assert (subdir/f'{f:04d}.exr').exists(),(index,f)
            for c in sensor_curves:
                for kp in c.keyframe_points:
                    kp.co.y/=scale;kp.handle_left.y/=scale;kp.handle_right.y/=scale
            camera.sensor_width=initial_key
    finally:bpy.app.handlers.render_write.remove(progress)
def main():
    import sys,argparse
    sys.path.insert(0,str(Path(__file__).parent))
    ap=argparse.ArgumentParser()
    ap.add_argument('stage');ap.add_argument('--path',required=True);ap.add_argument('--shot',type=int,required=True)
    ap.add_argument('--interval',type=int,nargs=2,default=[1,2160]);ap.add_argument('--pad',type=int,default=136)
    ap.add_argument('--cols',type=int,default=2);ap.add_argument('--rows',type=int,default=2)
    ap.add_argument('--samples',type=int,default=18);ap.add_argument('--pool',type=int,default=0)
    ap.add_argument('--light',action='store_true')
    ap.add_argument('--only',type=int,default=-1)
    plate(ap.parse_args(sys.argv[sys.argv.index('--')+1:]))
if __name__=='__main__':main()
