"""Render named camera ranges using a recorded per-shot recipe. No automatic quality fallbacks."""
import argparse,hashlib,json,os,shlex,shutil,subprocess,sys,time
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[3]
R=Path(os.environ.get('AINCRAD_WORK',ROOT/'build/sky100')).resolve()
def render(press,settings,directory,shots,limit=None):
    for row in settings:
        unit=int(row['shot'])
        if shots and unit not in shots:continue
        opts=shlex.split(row["settings"])
        assert opts[opts.index('--width')+1]=='3840'
        seq=range(row['lo'],row['hi']+1)
        if limit:
            frames=[j for j in limit if j in seq]
            if not frames:continue
            span=','.join(map(str,frames))
            seq=frames
        else:span=f"{row['lo']}:{row['hi']}"
        if shutil.disk_usage(R).free<5*1024**3:raise OSError('Insufficient work volume reserve')
        log=R/'logs'/('production-'+str(unit) if not limit else 'pilot-'+str(unit))
        source=R/'optical'/row['set']
        meta=json.loads((source/'scene.json').read_text(encoding='utf-8'))
        assert (meta['shot'],meta['start'],meta['end'])==(unit,row['lo'],row['hi'])
        cmd=[sys.executable,'-B',str(press/'follow.py'),'--source',str(source),'--out',str(directory),
             '--frames',span,*opts,'--resume']
        print('PHOTOGRAPH',unit,span,directory,flush=True)
        with log.open('a',encoding='utf-8') as handle:
            handle.write('\n'+time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())+' '+shlex.join(cmd)+'\n')
            handle.flush()
            proc=subprocess.run(cmd,cwd=ROOT,stdout=handle,stderr=subprocess.STDOUT)
        if proc.returncode:
            raise RuntimeError(log.read_text(encoding='utf-8')[-1856:])
        digest=hashlib.sha256()
        for f in seq:
            path=directory/f'{f:04d}.jpg'
            with Image.open(path) as im:
                assert im.size==(3840,2160)
                im.verify()
            digest.update(path.read_bytes())
        record=dict(**row,pass_name=press.name,digest=digest.hexdigest(),frames=len(seq),interval=[seq[0],seq[-1]])
        (R/'records'/(log.name+'.json')).write_text(json.dumps(record,indent=2,ensure_ascii=False),encoding='utf-8')
        print('VERIFIED',unit,len(seq),digest.hexdigest(),flush=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--press',type=Path,required=True)
    parser.add_argument('--output',type=Path,default=R/'final-frames')
    parser.add_argument('--units',type=int,nargs='+')
    parser.add_argument('--samples-at',type=int,nargs='+')
    a=parser.parse_args()
    a.output.mkdir(exist_ok=True,parents=True)
    render(a.press,json.loads((a.press/'recipes.json').read_text(encoding='utf-8')),a.output,a.units,a.samples_at)

