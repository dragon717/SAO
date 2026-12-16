"""Conform a native 24p frame sequence. Each shot is an independent random access unit.
Video is encoded once. Music stays continuous across chapter boundaries.
From the root, run python3.13 -B tools/art/aincrad/release.py --assemble
"""
from pathlib import Path
from fractions import Fraction
import argparse,hashlib,os,subprocess as sp,shlex,json,time
from PIL import Image
from cue_sheet import SHOTS,F
R=Path(os.environ.get('AINCRAD_WORK',F.parents[2]/'build/sky100')).resolve()
M=R/'masters'/'cut24'
M.mkdir(exist_ok=True,parents=True)
PRESS=R/'print'
QA=F/'制作记录/验收'
OUTPUT=F/'艾恩葛朗特·潜行.mp4'
AUDIO=F/'声音/潜行·电影混音.wav'
SEQ=list(range(1,1+len(SHOTS)))
OPTION=shlex.split('-vf "scale=in_range=full:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=p010le" -c:v hevc_videotoolbox -profile:v main10 -tag:v hvc1 -b:v 64M -maxrate 110M -g 48 -allow_sw 0 -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 -pix_fmt p010le -movflags +faststart+write_colr')
OPTION+=['-video_track_timescale','24000','-bsf:v','hevc_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0']
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def save(p,obj):
    p.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
def run(*args):
    sp.run(['ffmpeg','-nostdin','-loglevel','error','-xerror','-y',*map(str,args)],check=True)
def probe(p):
    return json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-show_chapters','-show_format',
            '-show_data_hash','sha256','-of','json',p]))
def validate(p,n):
    m=probe(p)
    v=next(s for s in m['streams'] if s['codec_type']=='video')
    for key,val in {'width':3840,'height':2160,'profile':'Main 10','codec_tag_string':'hvc1','pix_fmt':'yuv420p10le',
        'color_transfer':'bt709','color_primaries':'bt709','color_space':'bt709','color_range':'tv',
        'r_frame_rate':'24/1','avg_frame_rate':'24/1','start_pts':0,'nb_frames':str(n)}.items():
        assert v[key]==val,(key,val,v[key])
    assert Fraction(v['time_base'])*v['duration_ts']==Fraction(n,24)
    packets=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_packets','-show_entries',
            'packet=pts,duration,flags','-of','json',p]))['packets']
    assert len(packets)==n and 'K' in packets[0]['flags']
    per=1/Fraction(v['time_base'])/24
    assert sorted(row['pts'] for row in packets)==[i*per for i in range(n)]
    assert all(row['duration']==per for row in packets)
    return m,v['extradata_hash']
def bounds(i):
    a,b,*_=SHOTS[i-1]
    return round(24*a)+1,round(24*b)
def idx(i):return M/f'picture-{i:02d}.json'
def reel(i):return M/f'picture-{i:02d}.mp4'
def frames(i):
    a,b=bounds(i)
    return [PRESS/f'{j:04d}.jpg' for j in range(a,b+1)]
def fingerprint(paths):
    return [[x.name,x.stat().st_size,x.stat().st_mtime_ns] for x in paths]
def part(i,force=False):
    a,b=bounds(i);start=time.monotonic();paths=frames(i)
    test=fingerprint(paths)
    if not force and reel(i).is_file() and idx(i).is_file():
        recorded=json.loads(idx(i).read_text())
        if test==recorded['input'] and recorded['sha256']==sha(reel(i)):
            print('REUSE',i,flush=True);return recorded
    print('ENCODE',i,a,b,flush=True)
    digest=hashlib.sha256()
    for p in paths:
        with Image.open(p) as im:
            assert im.size==(3840,2160) and im.format=='JPEG',p
            im.verify()
        digest.update(p.read_bytes())
    tmp=M/f'develop-{i:02d}.mp4'
    run('-framerate',24,'-threads',3,'-start_number',a,'-i',PRESS/'%04d.jpg','-an','-frames:v',b-a+1,
        *OPTION,tmp)
    info,header=validate(tmp,b-a+1)
    assert fingerprint(paths)==test
    tmp.replace(reel(i))
    out=dict(shot=i,first=a,last=b,header=header,source=digest.hexdigest(),sha256=sha(reel(i)),input=test)
    save(idx(i),out)
    print('CONFORMED',i,b-a+1,header,round(time.monotonic()-start,2),'seconds',flush=True)
    return out
def assemble(selected,full):
    items=[part(i) for i in selected]
    assert len(set(x['header'] for x in items))==1,'incompatible codec parameters'
    name='release' if full else 'test'
    playlist=M/(name+'.ffconcat')
    playlist.write_text('ffconcat version 1.0\n'+''.join("file '"+reel(i).name+"'\n" for i in selected),encoding='utf-8')
    meta=M/(name+'.ffmeta');chapters=[';FFMETADATA1','title=艾恩葛朗特 · 潜行']
    total=0
    for i in selected:
        a,b=bounds(i);start=total;total+=b-a+1
        chapters+=['[CHAPTER]','TIMEBASE=1/24',f'START={start}',f'END={total}','title='+SHOTS[i-1][3].split(' /')[0]]
    meta.write_text('\n'.join(chapters)+'\n',encoding='utf-8')
    tgt=M/(name+'.mp4')
    run('-f','concat','-safe',1,'-i',playlist,'-i',AUDIO,'-f','ffmetadata','-i',meta,
         '-map','0:v:0','-map','1:a:0','-map_metadata',2,'-map_chapters',2,'-t',total/24.,
         '-c:v','copy','-tag:v','hvc1','-video_track_timescale',24000,'-c:a','aac','-b:a','320k','-ar',48000,
         '-movflags','+faststart+write_colr',tgt)
    info,_=validate(tgt,total)
    a=next(s for s in info['streams'] if s['codec_type']=='audio')
    assert a['codec_name']=='aac' and a['channels']==2 and a['sample_rate']=='48000' and a['start_pts']==0
    assert Fraction(a['duration_ts'])*Fraction(a['time_base'])==Fraction(total,24)
    assert len(info['chapters'])==len(selected)
    at=0
    for i,item in zip(selected,info['chapters']):
        assert abs(float(item['start_time'])-at/24)<.001
        lo,hi=bounds(i);at+=hi-lo+1
    if full:
        assert total==2160 and selected==SEQ
        QA.mkdir(parents=True,exist_ok=True)
        info['format']['filename']=OUTPUT.name
        save(QA/'封装与章节.json',info)
        save(QA/'分镜指纹.json',dict(input_sha256=sha(AUDIO),output_sha256=sha(tgt),
            shots=[{k:v for k,v in x.items() if k!='input'} for x in items],video_args=OPTION))
        tgt.replace(OUTPUT)
    print('ASSEMBLED',total,OUTPUT if full else tgt,flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--parts',type=int,nargs='+')
    p.add_argument('--force',action='store_true')
    p.add_argument('--assemble',action='store_true')
    p.add_argument('--test-join',action='store_true')
    args=p.parse_args()
    if args.parts:
        for i in args.parts:part(i,args.force)
    if args.test_join:assemble(args.parts or SEQ,False)
    if args.assemble:assemble(SEQ,True)
    assert args.parts or args.assemble or args.test_join
