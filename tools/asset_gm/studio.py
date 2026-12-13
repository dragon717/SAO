"""Frame-bound direction for the SAO projection room.

A take is produced by the actual runtime, in an isolated profile. No media,
project asset or active parameter file is changed by recording or reviewing.
"""
import contextlib
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import sqlite3
import subprocess
import sys
import tempfile
import threading
import uuid
from datetime import datetime, timezone

from catalog import ROOT, DATA, godot_binary, revision, current_revision
from reels import media_asset, reels, beats, SETTINGS

BASE = ROOT / SETTINGS
PROFILE = Path(os.environ.get("SAO_GM_PROFILE", str(BASE))).resolve()
STORE = DATA / 'performances'
SOURCE = ROOT / 'tools/launch/capture.py'
MUTEX = threading.RLock()
JOBS = {}
# Labels and the scalar used for human-readable units. Only integers cross
# the request boundary. Ranges are mirrored by direction.gd at runtime.
SKY = {
    'fov': ('镜头视角',35,55,1,'°'), 'roll': ('画面倾角',-290,80,10,'°'),
    'caster_x': ('人物横向位置',275,610,10,'%'), 'caster_y': ('人物纵向位置',320,611,10,'%'),
    'sweep_ms': ('魔力 100 · 扩散',600,1030,1,'毫秒'), 'hush_ms': ('魔力 100 · 静默',460,1110,1,'毫秒'),
    'cloth': ('披风扬起幅度',45,145,1,'%')
}
ACT = {
    'fov': ('镜头视角',43,69,1,'°'), 'roll': ('画面倾角微调',-98,98,10,'°'),
    'distance': ('机位距离',79,127,1,'%'), 'width': ('弧光宽度',64,148,1,'%'),
    'light': ('落点光照',38,156,1,'%')
}
# Fixed capture entry points, never paths or command line strings from a client.
DIRECT = {('power%d'%p): ('cloud','strength',str(p),2) for p in (30,65,100)}
DIRECT.update({('sword%d'%i): ('sword%d'%i,'swords',str(i),4) for i in range(2,9)})
PLAY = {'ritual':'--sky-rite','train':'--coast','reef':'--kelp','swords':'--sword-arts',
        'meadow':'--sorcery-lab','glass':'--glass-lab','base':''}


def now():
    return datetime.now(timezone.utc).isoformat(timespec='seconds')


def load(file, fallback=None):
    return json.loads(file.read_text(encoding='utf-8')) if file.is_file() else fallback


def atomic(file, content):
    file.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=str(file.parent),delete=False) as target:
        temp=Path(target.name)
        try:
            target.write((json.dumps(content,ensure_ascii=False,indent=2)+'\n').encode('utf-8'))
            target.flush()
            os.fsync(target.fileno())
        except BaseException:
            temp.unlink()
            raise
    if file.exists():temp.chmod(file.stat().st_mode & 0o777)
    os.replace(str(temp),str(file))


@contextlib.contextmanager
def exclusive():
    STORE.mkdir(exist_ok=True,parents=True)
    db=sqlite3.connect(str(STORE/'jobs.sqlite3'),timeout=.12)
    try:
        try:db.execute('BEGIN IMMEDIATE')
        except sqlite3.OperationalError:raise ValueError("另一次试拍或保存还在进行，请稍后再试")
        journal=STORE/'commit.json'
        if journal.is_file():
            recovery=load(journal)
            if recovery.get('path')!=str(PROFILE):raise ValueError("本机有待恢复的参数记录，请使用原参数文件")
            if profile() not in (recovery['before'],recovery['after']):raise ValueError("参数文件有外部改动，保留两边记录待核对")
            atomic(PROFILE,recovery['after'])
            atomic(STORE/'index.json',recovery['index'])
            journal.unlink()
        yield
    finally:db.close()


def profile():
    return load(PROFILE) if PROFILE.exists() else load(BASE)


def spec(key):
    return SKY if key=='cloud' else ACT


def values(key, requested):
    fields=spec(key)
    if not isinstance(requested,dict) or requested.keys()!=fields.keys():
        raise ValueError("这份参数与所选演出不一致")
    for name,(title,lo,hi,_,_) in fields.items():
        if type(requested[name])!=int or not lo<=requested[name]<=hi:
            raise ValueError("请检查范围 · "+title)
    return requested.copy()


def production_key(tag):
    if tag not in DIRECT: raise ValueError("该片段仅支持审片和逐帧批注")
    return DIRECT[tag][0]


def clip(tag):
    row=reels().get(tag)
    if not row:raise ValueError("没有找到此片段")
    return row


def token_dir(token):
    if not isinstance(token,str) or not re.fullmatch('[0-9a-f]{32}',token):raise ValueError("试拍编号无效")
    return STORE/token


def receipt(token,tag=None):
    folder=token_dir(token)
    row=load(folder/'receipt.json')
    if not row or row['token']!=token or (tag and tag!=row['clip']): raise ValueError("当前版本缺少可回看的实机记录")
    if not (folder/'take.mp4').is_file() or revision(folder/'take.mp4')!=row['file']:
        raise ValueError("录像已更改或移动，请重新采集")
    return row


def versions():
    return load(STORE/'index.json',{'takes':{},'previous':{},'applied':{}})


def evidence(row):
    files=[ROOT/row['path'],ROOT/'project.godot',SOURCE]
    # Includes transitive resources, even if they are not exposed as
    # shortcuts in the inspector. Editing a shader invalidates an old trial.
    if row['id'] in DIRECT:
        mode=DIRECT[row['id']][1]
        files.append(ROOT/('tests/cloudbreak.gd' if mode=='strength' else 'tests/sword_movie.gd'))
        for name in ('art','scripts','scenes','shaders'):
            files.extend(sorted(x for x in (ROOT/name).rglob('*') if x.is_file() and x!=BASE and
                                x.suffix not in ('.uid','.import') and x.name!='.DS_Store'))
    result=hashlib.sha256()
    for path in files:
        result.update((str(path.relative_to(ROOT))+' '+revision(path)+'\n').encode('utf-8'))
    return result.hexdigest()[:16]


def marks(row,commands=None):
    points=beats(row)
    if row['id'].startswith('power') and row['id']!='powers' and commands:
        ratio={30:.297,65:.6485,100:1.}[int(row['id'][5:])]
        for item in points:
            if item['name']=='抽声':item['frame']=round((2.3072-commands['hush_ms']*.001*ratio)*row['fps'])
    return points


def info(tag):
    row=clip(tag)
    data={'id':tag,'asset':media_asset(tag),'marks':beats(row),'roles':row['roles'],
          'seconds':row['seconds'],'start':row['start'],'fps':row['fps'],'takes':[]}
    if tag not in DIRECT:return data
    key=production_key(tag)
    current=values(key,profile()[key])
    idx=versions()
    takes=[]
    for token in idx['takes'].get(tag,[]):
        try:takes.append(receipt(token,tag))
        except ValueError:continue
    fingerprint=evidence(row)
    active=next((t for t in takes if t['values']==current and t['build']==fingerprint),None)
    data.update(profile=key,base=current,fields=spec(key),takes=takes,previous=idx['previous'].get(key),
                active=active and active['token'],build=fingerprint,captureReady=sys.platform=='darwin' and
                bool(godot_binary() and tool('ffmpeg') and tool('ffprobe')))
    return data


def tool(name):
    found=shutil.which(name)
    if found:return found
    for p in ['/opt/homebrew/bin','/usr/local/bin']:
        if (Path(p)/name).is_file():return str(Path(p)/name)
    return None


def inspect_media(path,row):
    cmd=[tool('ffprobe'),'-v','error','-of','json','-show_entries',
         'stream=codec_type,width,height,nb_frames,duration,sample_rate,r_frame_rate',str(path)]
    meta=json.loads(subprocess.check_output(cmd,timeout=26))
    picture=next(s for s in meta['streams'] if s['codec_type']=='video')
    sound=next(s for s in meta['streams'] if s['codec_type']=='audio')
    num,den=map(int,picture['r_frame_rate'].split('/'))
    frames=round(row['seconds']*row['fps'])
    if abs(num/den-row['fps'])>.001 or int(picture['nb_frames'])!=frames or abs(float(sound['duration'])-row['seconds'])>.04:
        raise ValueError("声画帧数校验没有通过，未登记这次试拍")
    return {'frames':frames,'fps':row['fps'],'width':picture['width'],'height':picture['height'],'audio':int(sound['sample_rate'])}


def record(body,progress):
    tag=body.get('clip')
    key,mode,subject,lead=DIRECT[tag]
    row=clip(tag)
    stored=profile()
    base=values(key,stored[key])
    kind=body['kind']
    if base!=body.get('base'):raise ValueError("参数刚刚被修改，请刷新再试拍")
    choice=values(key,body['values'])
    if kind=='current' and choice!=base:raise ValueError("当前参数已变化")
    if not tool('ffmpeg') or not tool('ffprobe'):raise ValueError("未找到本机的 ffmpeg 和 ffprobe")
    if not godot_binary() or sys.platform!='darwin':raise ValueError("实际试拍需要 Mac 项目引擎，现有录像可直接审看")
    if shutil.disk_usage(STORE).free < 650*1024*1024:raise ValueError("本机空间不足以生成临时逐帧文件")
    code=evidence(row)
    token=uuid.uuid4().hex
    folder=token_dir(token)
    with tempfile.TemporaryDirectory(prefix='render-',dir=str(STORE)) as tmp:
        base_dir=Path(tmp)
        path=base_dir/'settings.json'
        atomic(path,dict(stored,**{key:choice}))
        env=dict(os.environ,SAO_GM_TRIAL_FILE=str(path),PYTHONDONTWRITEBYTECODE='1',GODOT_BIN=godot_binary())
        cmd=[sys.executable,'-B',str(SOURCE),mode,'--out',tmp,'--subjects',subject,'--movie']
        progress('Godot 正在后台录制')
        out=subprocess.run(cmd,cwd=str(ROOT),env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=360)
        if out.returncode:
            details=out.stdout.decode('utf-8','replace')
            print(details[-2400:],flush=True)
            raise ValueError("引擎试拍未通过检查，原版保留。详情见 GM 启动窗口")
        progress('正在编码并校验声画')
        final=base_dir/'kept'
        final.mkdir()
        film=final/'take.mp4'
        cmd=[tool('ffmpeg'),'-v','error','-nostdin','-y','-ss','%.7f'%(lead/row['fps']),'-i',str(base_dir/(mode+'.avi')),
             '-t',str(row['seconds']),'-pix_fmt','yuv420p','-preset','fast','-crf','18','-c:v','libx264','-threads','4',
             '-g','20','-c:a','aac','-b:a','192k','-movflags','+faststart',str(film)]
        subprocess.run(cmd,check=True,timeout=120)
        stats=inspect_media(film,row)
        if evidence(row)!=code or profile()[key]!=base:raise ValueError("录制期间工程或参数发生了变化，请重新试拍")
        details={'clip':tag,'token':token,'profile':key,'kind':kind,'build':code,'at':now(),
                 'base':base,'values':choice,'file':revision(film),'marks':marks(row,choice),'media':stats}
        atomic(final/'receipt.json',details)
        (final/'engine.log').write_bytes(out.stdout)
        final.rename(folder)
    idx=versions()
    idx['takes'].setdefault(tag,[]).insert(0,token)
    atomic(STORE/'index.json',idx)
    return details


def render(body):
    tag=body.get("clip")
    key=production_key(tag)
    if body.get('kind') not in ('current','draft'):raise ValueError("请指定试拍类型")
    values(key,body.get('values'))
    if body.get('base')!=profile()[key]:raise ValueError("页面已过期，重新载入后再试拍")
    ident=uuid.uuid4().hex
    with MUTEX:
        if any(j['status']=='running' for j in JOBS.values()):raise ValueError("已有一段演出正在试拍")
        for old in list(JOBS)[:-16]:JOBS.pop(old)
        JOBS[ident]=dict(id=ident,clip=tag,status='running',message='准备启动引擎')
    def work():
        def step(label):
            with MUTEX:JOBS[ident]['message']=label
        try:
            with exclusive():result=record(body,step)
            with MUTEX:JOBS[ident].update(status='complete',message='声画校验通过',take=result)
        except Exception as err:
            print("GM",str(err),flush=True)
            with MUTEX:JOBS[ident].update(status='failed',message=str(err) if isinstance(err,ValueError) else '录制未完成，请查看 GM 窗口')
    threading.Thread(target=work,daemon=True).start()
    return {'id':ident}


def job(ident):
    with MUTEX:return JOBS[ident].copy()


def apply(body):
    tag=body['clip']
    key=production_key(tag)
    with exclusive():
        take=receipt(body['token'],tag)
        before=profile()
        parameters=values(key,body.get('values'))
        if take['kind']!='draft' or parameters!=take['values']:
            raise ValueError("只可保存已看过且参数一致的试拍")
        if take['build']!=evidence(clip(tag)) or before[key]!=take['base'] or before[key]!=body.get('base'):
            raise ValueError("工作区或当前版本已变化，请按最新版重拍")
        if before[key]==parameters:raise ValueError("本版参数没有改动")
        after=dict(before,**{key:parameters})
        records=versions()
        records['previous'][key]=before[key]
        records['applied'][key]=take['token']
        journal=STORE/'commit.json'
        atomic(journal,dict(path=str(PROFILE),before=before,after=after,index=records))
        atomic(PROFILE,after)
        atomic(STORE/'index.json',records)
        journal.unlink()
        return dict(profile=key,values=parameters,previous=before[key],token=take['token'])


def annotate(body,assets):
    shot=body.get('shot')
    if not isinstance(shot,dict): raise ValueError("缺少镜头记录")
    row=clip(shot['clip'])
    movie=assets[media_asset(row['id'])]
    if body['asset'] not in [movie['id']]+movie.get('related',[]):raise ValueError("关联资源已变化")
    if current_revision(movie)!=shot.get('revision'):raise ValueError("录像版本已更新，请刷新后重新定位")
    frame=shot['frame']
    if type(frame)!=int or not 0<=frame<math.ceil(row['fps']*row['seconds']):raise ValueError("帧号超出片段范围")
    token=shot.get('token') or ''
    take=receipt(token,row['id']) if token else None
    pos=shot.get('pin')
    if pos is not None:
        if not isinstance(pos,list) or len(pos)!=2 or any(type(n) not in (float,int) or not math.isfinite(n) or not 0<=n<=1 for n in pos):
            raise ValueError("标记需要在画面内")
    cut=shot.get('cut')
    if cut is not None and (type(cut)!=int or not 0<=cut<=100):raise ValueError("对照位置越界")
    markers=take['marks'] if take else beats(row)
    beat=next((m['name'] for m in reversed(markers) if m['frame']<=frame),'准备')
    return dict(clip=row['id'],token=token,version=take['file'] if take else movie['revision'],
                title=row['name'],frame=frame,fps=row['fps'],sourceTime=row['start']+frame/row['fps'],
                beat=beat,pin=pos,cut=cut,parameters=take['values'] if take else {},role='试拍' if take and take['kind']=='draft' else '实录')

def launch(name):
    """Only an explicit GM button can open a game. Keep live sessions intact."""
    if name=='original':
        if not (ROOT/'参考/beyond-the-blue/index.html').is_file():raise ValueError("没有找到本机的原作目录")
        args=[sys.executable,'-B',str(ROOT/'tools/launch/blue_reference.py')]
    else:
        if name not in PLAY:raise ValueError("未知体验入口")
        binary=godot_binary()
        if not binary:raise ValueError("先用平面游戏入口准备项目引擎")
        args=[binary,'--path',str(ROOT),'--']
        if PLAY[name]:args.append(PLAY[name])
    # A distinct, user-requested preview. Do not terminate a game on 46172.
    with (DATA/'preview-launch.log').open('ab') as log:
        subprocess.Popen(args,cwd=str(ROOT),stdin=subprocess.DEVNULL,stdout=log,stderr=log,
                         start_new_session=True)
    return {'launched':name}
