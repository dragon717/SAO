"""Capture scene-linear native Blender plates with coverage, camera matrices and true Z."""
from pathlib import Path
import sys,os,json,argparse
sys.path.insert(0,str(Path(__file__).parent))
from cinema import *
def manifest(scene,folder):
    folder=Path(folder);folder.mkdir(exist_ok=True,parents=True)
    activate(scene,1621)
    objects=[]
    for ob in scene.objects:
        if ob.type=='VOLUME':
            objects.append({'source':Path(bpy.path.abspath(ob.data.filepath)).name,'liquid':ob.get('liquid_water',1.),'matrix':[list(i) for i in ob.matrix_world]})
    sun=next(k for k in scene.objects if k.type=='LIGHT' and k.data.type=='SUN')
    keys={}
    for f in range(1621,2161):
        activate(scene,f)
        k=scene.camera
        m=k.matrix_world
        keys[f]=[list(m.translation)+[k.data.sensor_width/(2.*k.data.lens)],list(m.col[0]),list(m.col[1]),list(-m.col[2])]
    (folder/'lights.json').write_text(json.dumps({'clouds':objects,'sun':list(sun.matrix_world.col[2])[:3],'cameras':keys}))
def capture(scene,folder,seq,width,samples):
    folder=Path(folder);manifest(scene,folder)
    for ob in scene.objects:
        if ob.type=='VOLUME' or ob.name.startswith('Air column'):ob.hide_render=True
    r=scene.render
    r.use_compositing=False
    r.film_transparent=True
    r.resolution_x=width;r.resolution_y=width*9//16;r.resolution_percentage=100
    scene.view_layers[0].use_pass_z=True
    scene.eevee.taa_render_samples=samples
    r.image_settings.media_type='MULTI_LAYER_IMAGE'
    r.image_settings.file_format='OPEN_EXR_MULTILAYER'
    r.image_settings.color_mode='RGBA'
    r.image_settings.color_depth='16'
    r.image_settings.exr_codec='ZIP'
    r.use_overwrite=False
    r.use_placeholder=False
    r.filepath=str(folder)+'/'
    count=0
    def track(s,*args):
        import time
        print('PLATE',s.frame_current,round(time.time()),flush=True)
    bpy.app.handlers.render_write.append(track)
    try:
        for part in seq.split(','):
            endpoints=list(map(int,part.split(':')))
            start=endpoints[0];end=endpoints[-1]
            scene.frame_start=start;scene.frame_end=end
            activate(scene,start)
            bpy.ops.render.render(animation=True)
            for i in range(start,end+1):
                if not (folder/f'{i:04d}.exr').exists():raise RuntimeError('Missing plate '+str(i))
                count+=1
    finally:bpy.app.handlers.render_write.remove(track)
    print('Wrote',count,'camera plates')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--out',type=Path,default=WORK/'plates');p.add_argument('--frames',default='1663,1833,1937,2081')
    p.add_argument('--width',type=int,default=1440);p.add_argument('--samples',type=int,default=8)
    p.add_argument('--manifest-only',action='store_true')
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    s=next(x for x in bpy.data.scenes if x.get('stage')=='tower')
    bpy.context.window.scene=s
    if args.manifest_only:manifest(s,args.out)
    else:capture(s,args.out,args.frames,args.width,args.samples)

