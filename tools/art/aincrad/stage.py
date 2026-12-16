"""Author one stage of the movie or render its existing .blend, preserving manual edits."""
from pathlib import Path
import argparse,sys,os,time,bpy,importlib
sys.path.insert(0,str(Path(__file__).parent))
from cinema import *
import surfaces
ap=argparse.ArgumentParser()
ap.add_argument("set",choices=STAGES)
ap.add_argument("--out",default=str(WORK/'inspect'))
ap.add_argument("--frames",default='')
ap.add_argument("--width",type=int,default=960)
ap.add_argument("--samples",type=int,default=8)
ap.add_argument("--quality",type=int,default=98)
ap.add_argument("--cycles",action="store_true")
ap.add_argument("--final",action="store_true")
ap.add_argument("--pack",action="store_true")
ap.add_argument("--save")
ap.add_argument("--existing",action="store_true")
ap.add_argument("--continuous",action="store_true")
ap.add_argument("--empty",action="store_true")
ap.add_argument("--unit",type=int)
ap.add_argument("--lean",action='store_true')
ap.add_argument("--animation",action='store_true')
ap.add_argument("--interval",type=int,nargs=2,default=[None,None])
args=ap.parse_args(sys.argv[sys.argv.index('--')+1:])
group=args.set
t=time.monotonic()
if args.existing:
    s=next(s for s in bpy.data.scenes if s.get('stage')==('entry' if args.continuous else group))
    bpy.context.window.scene=s
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=setup(bpy.context.scene,group)
    surfaces.specs(group)
    if args.continuous:importlib.import_module('entry').create(s)
    elif not args.empty:importlib.import_module(group).create(s)
    else:
        optics(s);world(s)
        c=collection("Test");camera(s,c,shot_for(s.frame_start),[(0,(2,-4,1),(0,0,0)),(1,(1,-4,2),(0,0,0))],35)
        b=Batch();b.box((0,0,0),(1,1,1),'Gunmetal');b.cyl((-.8,.2,0),.25,1,'Brass')
        b.put("Test",c,.032);light(c,"test",(0,-2,3),(0,0,0),200,'#feae5a')
    bpy.context.view_layer.update()
    print('BUILD',group,round(time.monotonic()-t,2),len(s.objects),'objects',sum(len(m.polygons) for m in bpy.data.meshes),'polygons',flush=True)
if args.save:save(s,args.save,args.pack)
if args.unit:
    from unit import isolate,batch
    isolate(s,args.unit)
    if args.lean:
        from unit import trim
        trim(s,args.unit)
        s.eevee.shadow_pool_size='256'
    if args.animation:
        batch(s,args.unit,args.out,args.width,args.samples,*args.interval,quality=args.quality)
if args.frames:
    frames=[]
    for r in args.frames.split(','):
        x=list(map(int,r.split(':')))
        if len(x)==1:frames+=x
        else:frames.extend(range(x[0],x[1]+1,x[2] if len(x)>2 else 1))
    assert min(frames)>=s.frame_start and max(frames)<=s.frame_end
    render(s,args.out,frames,args.width,args.samples,args.cycles,not args.final,args.quality)

