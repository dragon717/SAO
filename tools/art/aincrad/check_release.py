"""Cross-check the files a recipient opens. This check never launches the game or rewrites a project."""
from pathlib import Path
import csv,os,json,re,hashlib,subprocess as sp,urllib.parse,zipfile
from PIL import Image
from showbook import ROOT,R,F,put,load,sha
from release import OUTPUT,AUDIO,QA,validate,M,SEQ,bounds,idx
D=F/'制作记录'
LOG=D/'表面与日照'
RAW=LOG/'原始数据'
def read_table(name):
    with (LOG/name).open('r',encoding='utf-8-sig') as f:return list(csv.reader(f))
def check():
    result={}
    print('Checking linked documents',flush=True)
    links=0
    for p in F.rglob('*.md'):
        for m in re.finditer(r'\]\(([^\n\)]*)\)',p.read_text(encoding='utf-8')):
            uri=urllib.parse.unquote(m[1])
            if uri.startswith(('http:','https:','#')):continue
            assert (p.parent/uri).exists(),(p,uri)
            links+=1
    result['checked_local_links']=links
    assert len(read_table('镜头总表.csv'))==15
    assert len(read_table('灯光.csv'))==37
    assert len(read_table('同机位读数.csv'))==94
    assert len(read_table('表面材质.csv'))==265
    cameras=read_table('逐帧机位.csv')[1:]
    assert [int(t[0]) for t in cameras]==list(range(1,2161))
    assert len(load(RAW/'Godot 纹理图层.json'))==72
    assert len(load(RAW/'纹理指纹.json'))==252
    for name,stamp in load(RAW/'Godot 资源指纹.json').items():
        assert sha(ROOT/name)==stamp,(name,stamp)
    assert (RAW/'film_look.tres').read_bytes()==(ROOT/'art/world/aincrad/film_look.tres').read_bytes()
    assert 'run/main_scene="res://scenes/Aincrad.tscn"' in (ROOT/'project.godot').read_text()
    result['game_start']='res://scenes/Aincrad.tscn'
    tests=load(QA/'回归检查.json')
    assert all(x["ok"] and not x["errors"] for x in tests)
    result['passing_test_groups']=len(tests)
    assert len(tests)==14
    evidence=load(QA/'同机位核对.json')
    for table in ('matched','game_images'):
        for key,stamp in evidence[table].items():assert sha(D/'Godot 实机'/key)==stamp
    result['godot_views']=len(evidence['matched'])+len(evidence['game_images'])
    assert result['godot_views']==110
    atlas=(D/'调校图册.html').read_text(encoding='utf-8')
    a=atlas.index('id="payload"');start=atlas.index('>',a)+1;end=atlas.index('</script>',start)
    doc=json.loads(atlas[start:end])
    assert doc['working']==False and len(doc['setup'])==14 and len(doc['frames'])==35
    assert len(doc['materials'])==264 and len(doc['audio'])==7
    assert sum(len(row['img']) for row in doc['frames'].values())==97
    assert all('film' in row['img'] for row in doc['frames'].values())
    assert all(v.startswith('data:audio/') for v in doc['audio'].values())
    result['atlas']={'unique_frames':35,'pictures':97,'audio_views':7}
    del doc,atlas
    stills=load(QA/'原帧索引.json')
    assert len(stills)==14
    for frame in stills:
        path=D/'电影原帧'/frame['filename']
        assert sha(path)==frame['sha256']==sha(R/'print'/('{:04d}.jpg'.format(frame['frame'])))
    print('Checking video, synchronized score and playback',flush=True)
    info,headers=validate(OUTPUT,2160)
    assert len(info['chapters'])==14
    integrity=load(QA/'分镜指纹.json')
    video=load(QA/'放映复验.json')
    assert sha(OUTPUT)==integrity['output_sha256']==video['sha256']
    assert sha(AUDIO)==integrity['input_sha256']
    assert video['decoded_count']==2160 and video['sound']['program_samples_per_channel']==4320000
    assert max(abs(v['offset_samples']) for v in video['sound']['time_alignment'])<=2
    assert not video['exact_gray_repeats'] and not video['isolated_level_spikes']
    chroma=load(QA/'逐帧色偏检查.json')
    assert chroma['sha256']==video['sha256'] and not chroma['over_1pct'] and chroma['decoded']==2160
    assert max(f['max_departure'] for f in chroma['shots'])<31.
    axes=(QA/'镜轴抽查.txt').read_text(encoding='utf-8').splitlines()
    assert len(axes)==14 and all('hits 0 []' in s for s in axes)
    assert set(video['uniform_frames']).issubset({179,180,181})
    assert len(list((F/'声音/分轨').glob('*.flac')))==8
    assert load(D/'音乐/MIDI校验.json')['note_events']==1623
    result['movie']={'frames':2160,'size':[3840,2160],'frame_rate':24,'seconds':90,'chapter_count':14,
         'sha256':video['sha256'],'sound':video['sound']['loudness']}
    print('Checking renderer settings and archive',flush=True)
    data=D/'原生复拍'
    recipe=load(data/'摄影预设.json')
    camera=load(RAW/'离线摄影参数.json')
    for row in recipe['floor']:
        i=row['shot'];p=camera[str(i)]['settings']
        assert p['samples']==int(row['settings'].split('--samples ')[1].split()[0])
        assert ('--shelter' in row['settings'])==bool(p.get('shelter'))
        source=load(R/f'records/production-{i}.json')
        assert source['digest']==load(idx(i))['source'],(i,'bad source digest')
    index=load(data/'原生数据索引.json')
    with zipfile.ZipFile(data/'原生数据.zip') as z:
        assert set(z.namelist())==set(index['files'])
        assert not any(x.startswith('/') or '..' in Path(x).parts for x in z.namelist())
        assert all(z.getinfo(k).file_size==v['bytes'] for k,v in index['files'].items())
    assert sha(data/'原生数据.zip')==index['sha256']
    result['source_files']=len(index['files'])
    assert '0 missing resources' in (R/'logs/lens-reopen').read_text()
    assert 'Runtime look matches project' in (R/'logs/lens-reopen').read_text()
    assert sha(F/'艾恩葛朗特·潜行.blend')==sha(R/'assemblies/cutLens.blend')
    result['blend_sha256']=sha(F/'艾恩葛朗特·潜行.blend')
    result['atlas_sha256']=sha(D/'调校图册.html')
    result['game_source_sha256']={q.relative_to(ROOT).as_posix():sha(q) for q in sorted([*(ROOT/'art/music/aincrad').glob('*.res'),*(ROOT/'scripts/world/aincrad').glob('*.gd'),*(ROOT/'shaders').glob('aincrad_*'),ROOT/'shaders/sky.gdshader',ROOT/'scripts/aincrad.gd',ROOT/'scenes/Aincrad.tscn']) if q.is_file()}
    put(QA/'交付复核.json',result)
    print('VERIFIED',result['movie'],result['checked_local_links'],'links')
if __name__=='__main__':check()
