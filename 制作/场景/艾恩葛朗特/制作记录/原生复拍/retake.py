"""Render an actual UHD frame or frame range without the source repository.
Usage in the delivered directory: python3.13 -B retake.py 1856 --out /tmp/take
For frames 1..180 use the editable Blender scene. Frames 181..2160 use the
archived geometry, lens and light tracks at the instant of picture lock.
"""
from pathlib import Path
from collections import defaultdict
from tempfile import TemporaryDirectory
import hashlib,zipfile,argparse,sys,os,shutil,json,subprocess as sp,shlex
D=Path(__file__).resolve().parent
def read(p):return json.loads(p.read_text(encoding='utf-8'))
def frames(value):
    for v in value.split(','):
        n=[int(i) for i in v.split(':')]
        if len(n) not in (1,2) or not 1<=n[0]<=n[-1]<=2160:raise ValueError(v)
        yield from range(n[0],n[-1]+1)
def assets(shots,folder):
    index=read(D/'原生数据索引.json')['files']
    base=folder.resolve()
    with zipfile.ZipFile(D/'原生数据.zip') as z:
        for name,meta in index.items():
            if not set(meta['shots']).intersection(shots):continue
            target=(base/name).resolve()
            if not target.is_relative_to(base):raise ValueError(name)
            target.parent.mkdir(parents=True,exist_ok=True)
            with z.open(name) as src,target.open('xb') as dst:shutil.copyfileobj(src,dst,2**20)
            with target.open('rb') as f:got=hashlib.file_digest(f,'sha256').hexdigest()
            if got!=meta['sha256']:raise OSError('Data error: '+name)
    (base/'library').mkdir(exist_ok=True)
def develop(frame_list,out,root):
    settings=read(D/'摄影预设.json')
    jobs=defaultdict(list)
    need=set()
    entry=[]
    for f in frame_list:
        if f<=180:
            entry.append(f);continue
        if f>=1621:
            shot=12 if f<=1764 else 13 if f<=1968 else 14
            engine='photography.py';key='sun4';flags=settings['outer']
        else:
            row=next(v for v in settings['floor'] if v['lo']<=f<=v['hi'])
            slot=row.get('high_sample_range',[0,0])
            flags=row['high_settings'] if slot[0]<=f<=slot[1] else row['settings']
            shot=row['shot'];key=row['set'];engine='follow.py'
        jobs[(engine,key,flags)].append(f)
        need.add(shot)
    if entry:
        code="""import bpy,os
from pathlib import Path
s=next(t for t in bpy.data.scenes if t.get('stage')=='entry')
bpy.context.window.scene=s
s.render.resolution_percentage=100
s.render.resolution_x=3840
s.render.resolution_y=2160
s.render.image_settings.file_format='JPEG'
s.render.image_settings.quality=99
for n in map(int,os.environ['TAKE_NUMBERS'].split(',')):
    s.frame_set(n)
    s.render.filepath=str(Path(os.environ['TAKE_DEST'])/('%04d.jpg'%n))
    bpy.ops.render.render(write_still=True,scene=s.name)
"""
        app=os.environ.get('BLENDER','/Applications/Blender.app/Contents/MacOS/Blender')
        sp.run([app,'-b','--factory-startup',str(D.parents[1]/'艾恩葛朗特·潜行.blend'),'-t','4',
                '--python-exit-code','1','--python-expr',code],check=True,
               env=dict(os.environ,TAKE_NUMBERS=','.join(map(str,entry)),TAKE_DEST=str(out)))
    if need:assets(need,root)
    for (engine,source,flags),seq in jobs.items():
        cmd=[sys.executable,'-B',str(D/'native'/engine),'--source',str(root/'optical'/source),
            '--out',str(out),'--frames',','.join(map(str,seq)),*shlex.split(flags)]
        sp.run(cmd,check=True,env=dict(os.environ,AINCRAD_WORK=str(root)))
    for n in frame_list:
        image=out/f'{n:04d}.jpg'
        if not image.exists() or image.stat().st_size<1000:raise OSError(str(image))
    print(len(frame_list),'frames written to',out)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('frames',help='1856 or 308,631,1856 or 1477:1480')
    p.add_argument('--out',type=Path,default=Path.cwd()/'takes')
    args=p.parse_args()
    seq=list(dict.fromkeys(frames(args.frames)))
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=True)
    for f in seq:
        if (out/f'{f:04d}.jpg').exists():raise FileExistsError('Use an empty destination or choose other frames')
    with TemporaryDirectory(prefix='film-retake-') as name:develop(seq,out,Path(name))
