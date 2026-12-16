"""Single-file, offline comparison viewer for the measured camera and material log."""
from pathlib import Path
import argparse,base64,json,io,math,os,re,subprocess as sp
import numpy as np
from PIL import Image
from showbook import R,F,load,ROOT,CHAPTERS
from calibrate import CAMERAS

HERE=Path(__file__).resolve().parent
def b64(buf):return base64.b64encode(buf).decode('ascii')
def photograph(path,n=1280,quality=88):
    with Image.open(path) as im:
        im=im.convert('RGB')
        im.thumbnail((n,n),Image.Resampling.LANCZOS)
        out=io.BytesIO()
        im.save(out,'JPEG',quality=quality,optimize=True,subsampling=0)
        return 'data:image/jpeg;base64,'+b64(out.getvalue())
def listening_room():
    """Render listening copies from the game gain tables, with a common reference level."""
    from hashlib import sha256
    code=(ROOT/'scripts/world/aincrad/orchestra.gd').read_text(encoding='utf-8')
    audio=R/'sound/ascent/game'
    sample={};folder=R/'sound/atlas';folder.mkdir(parents=True,exist_ok=True)
    def listen(key,sources,graph='anull'):
        serial=sha256((key+graph+str([(q.name,q.stat().st_mtime_ns) for q in sources])).encode('utf-8')).hexdigest()[:16]
        dest=folder/(serial+'.mp3')
        if not dest.exists():
            cmd=['ffmpeg','-nostdin','-v','error','-y']
            for q in sources:cmd+=['-i',str(q)]
            cmd+=['-filter_complex',graph,'-t','90','-threads','1','-ar','48000','-c:a','libmp3lame','-b:a','192k',str(dest)]
            sp.run(cmd,check=True)
        sample[key]='data:audio/mpeg;base64,'+b64(dest.read_bytes())
    for k,name in [('mix','电影混音'),('score','管弦乐'),('world','环境与拟音')]:
        listen(k,[F/'声音'/('潜行·'+name+'.wav')])
    for key in ('TOWN','GRASS','GATE','CLOUD'):
        series=re.search('const '+key+r':=Vector3\(([^\)]+)\)',code).group(1).split(',')
        assert len(series)==3
        # Keep the loudest stem at or below unity. The proportional gains
        # are those of the installed script before player trim and bus gain.
        chain=';'.join(f'[{i}:a]volume={float(x)}dB[ch{i}]' for i,x in enumerate(series))
        chain+=';[ch0][ch1][ch2]amix=inputs=3:normalize=0:duration=shortest'
        listen(key,[audio/(n+'.mp3') for n in ('hymn','stride','summit')],chain)
    return sample
def patches(root):
    entries=load(root/'材质对应表.json')
    swatches={}
    for entry in entries:
        tex=None
        candidates=[s for s in entry.get('maps',[]) if any(p in Path(s).stem.lower() for p in ['diffuse','albedo','_diff_','_basecolor_'])]
        if not candidates:
            candidates=[s for s in entry.get('maps',[]) if s.startswith('library/') and Path(s).stem.endswith('0')]
        if candidates:
            key=candidates[0]
            if key not in swatches:swatches[key]=photograph(R/key,240,78)
            tex=key
        entry['photo']=tex
    return entries,swatches
def mapdata(survey):
    anchors=load(survey)
    for post in anchors['posts']:
        if post['base'][2]>=320 and post['base'][2]<400 and post['destination'][2]<2000:
            anchors['landmarks'].setdefault(post['title'],post['destination'])
    anchors['landmarks']['灯翎栖木']=anchors['day_roost']
    anchors['landmarks']['玩家出生点']=anchors['first_load']
    terrain=np.fromfile(R/'game/floor.f32',dtype='<f4').reshape(641,641)
    anchors['z']=b64(np.rint(terrain*100.).astype('<i2').tobytes())
    anchors['gate']=b64(np.array(anchors.pop('gate_height_mm'),dtype='<i2').tobytes())
    homes=load(R/'game/forum.json')
    country=load(R/'game/prairie.json')
    anchors['buildings']=[[round(v,3) for v in m[1:]] for m in homes['shapes'] if m[0]=='box']
    anchors['field']=[[m[0]=='box']+[round(v,3) for v in m[1:]] for m in country['shapes']]
    anchors['trees']=[[round(row[9],2),round(row[11],2)] for piece in country['pieces'] if piece['tag'] in ('trees','canopy') for row in piece['instances']]
    roots=np.fromfile(R/'game/woodlots.f32',dtype='<f4').reshape(-1,8)
    anchors['roots']=b64(np.rint(roots[:,[0,2]]*3.).astype('<i2').tobytes())
    return anchors
def load_frames(root,finished):
    cine=load(root/'坐标换算.json')
    data={c['frame']:c for c in cine}
    for f in (55,89,121,151):
        e=load(root/'Blender 01 接入.json')
        data[f]={'frame':f,'shot':1 if f<109 else 2,'game_position':None,'model_m_per_unit':1}
    allframes=[55,89,121,151]+[f for _,lst in CAMERAS.values() for f in lst]
    live={}
    games={}
    for mode,alias in ((args.pc,'pc'),(args.mobile,'mobile')):
        live[alias]=R/'game'/mode
        games[alias]={x['frame']:x for x in load(live[alias]/'observed.json')['frames']}
    setup=load(root/'离线摄影参数.json')
    checked={}
    for f in allframes:
        row=data[f]
        photos={};light={}
        src=args.prints/(f'{f:04d}.jpg')
        if not src.exists() and not finished:
            suffix='high-G' if f>=1621 else 'streets-P' if 181<=f<=996 else 'final-frames'
            src=R/suffix/(f'{f:04d}.jpg')
        if src.is_file():photos['film']=photograph(src,1536,92)
        elif finished:raise FileNotFoundError(src)
        if f>=181:
            for k in ('pc','mobile'):
                sampler=live[k]/f'{f:04d}.png'
                photos[k]=photograph(sampler,1280,91)
                lamp=games[k][f]
                for key,read in [('game_position','position'),('game_right','right'),('game_up','up'),('game_back','back')]:
                    if abs(np.array(lamp[read])-row[key]).max()>(.002 if read=='position' else .00003):raise RuntimeError((k,f,key))
                if abs(lamp['vfov_deg']-row['vfov_deg'])>.0003:raise RuntimeError((k,f,'FOV'))
                light[k]={p:v for p,v in lamp.items() if p not in ('right','up','back','position','practical_lights')}
        checked[f]={**row,'img':photos,'live':light}
    for key,item in setup.items():
        item['frames']=[f for f in checked if checked[f]['shot']==int(key)]
        assert item['frames']
    return setup,checked
def emit(a):
    folder=a.book/'原始数据'
    profiles=load(folder/'Godot Forward+ 读数.json')
    entries,swatches=patches(folder)
    lookup,items=load_frames(folder,not a.working)
    score=json.loads((F/'制作记录/音乐/乐谱事件.json').read_bytes())
    concert=np.zeros((5,360),np.float32)
    for t,f,p,length,db,pan,sample in score['cues']:
        idx=0 if f in ['bass','cello','bigcello','strings','forte','viola','violet','solo','tremolo','vla_sp','vln_sp','cellos_sp','short'] else 1 if f in ['flute','harp','glock','oboe'] else 2 if f in ['horn','bright_horn','lowbrass','brass_sp','trumpet','horn_sp','trumpet_sp','tuba'] else 3 if f.startswith(('gong','susp','crash')) else 4
        start=max(0,round(t*4));stop=min(360,max(start+1,round((t+length)*4)))
        if start>=stop:continue
        concert[idx,start:stop]+=np.linspace(1.,.31,stop-start)*10**(db/20.)
    instruments=(255*np.minimum(1,concert/np.maximum(.000003,np.max(concert,1))[:,None])**.655).astype('u1')
    survey=mapdata(a.survey)
    survey['tracks']={j:[] for j in range(3,12)}
    for cam in load(folder/'坐标换算.json'):
        if 3<=cam['shot']<=11:
            camPos=cam['game_position']
            survey['tracks'][cam['shot']].append([round(camPos[0],4),round(camPos[2],4)])
    record={'working':a.working,'setup':lookup,'frames':items,'weights':instruments.tolist(),
        'audio':listening_room(),'engine':profiles['godot'],
        'engine_values':profiles['resource_values'],'materials':entries,'swatches':swatches,
        'land':survey,'chapters':CHAPTERS}
    markup=(HERE/'atlas.html').read_text(encoding='utf-8')
    source=json.dumps(record,ensure_ascii=False,separators=(',',':')).replace('</','<\\/')
    assert markup.count('%%RECORD%%')==1
    a.output.parent.mkdir(exist_ok=True,parents=True)
    a.output.write_text(markup.replace('%%RECORD%%',source),encoding='utf-8')
    print(a.output,round(a.output.stat().st_size/1048576,1),'MiB •',len(lookup),'sequences,',len(items),'registered frames,',sum('film' in f['img'] for f in items.values()),'offline frames')
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--working',action='store_true')
    ap.add_argument('--book',type=Path,default=R/'records/book')
    ap.add_argument('--survey',type=Path,default=R/'records/ground_N.json')
    ap.add_argument('--prints',type=Path,default=R/'records/movie')
    ap.add_argument('--pc',default='crest-match-pc')
    ap.add_argument('--mobile',default='crest-match-mobile')
    ap.add_argument('--output',type=Path,default=R/'site/index.html')
    args=ap.parse_args()
    emit(args)

