"""Write the delivery's traceable audio asset register and 24-bit premix stems."""
from pathlib import Path
import hashlib,json,os,subprocess as sp
from urllib.parse import quote
from chamber import revision,repo,sha

ROOT=Path(__file__).resolve().parents[3]
R=Path(os.environ.get('AINCRAD_WORK',ROOT/'build/sky100')).resolve()
F=ROOT/'制作/场景/艾恩葛朗特'
DOC=F/'制作记录/音乐'
MUSIC=F/'声音'
S=R/'sound/ascent'
STAGE=R/'sources/orchestra'

def write(name,data):
    (DOC/name).write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def audio(path):
    process=sp.Popen(['ffmpeg','-v','error','-threads','1','-i',str(path),'-f','s24le','-'],stdout=sp.PIPE)
    total=0;h=hashlib.sha256()
    for packet in iter(lambda:process.stdout.read(512*1024),b''):
        h.update(packet);total+=len(packet)
    assert process.wait()==0 and total==4320000*2*3
    return h.hexdigest()
def stems():
    directory=MUSIC/'分轨'
    directory.mkdir(exist_ok=True,parents=True)
    groups=['low','motion','bows','brass','solo','skins','metal','foundation']
    names=['低音提琴与大提琴','行进短弓','弦乐长线与颤弓','铜管','木管独奏与竖琴钟琴','鼓组','锣与镲','低频衬底']
    manifest={}
    for track,k in enumerate(groups):
        path=S/(k+'.wav')
        dest=directory/(f'{track+1:02d} '+names[track]+'.flac')
        if not dest.is_file() or path.stat().st_mtime>dest.stat().st_mtime:
            sp.run(['ffmpeg','-v','error','-y','-i',str(path),'-c:a','flac','-compression_level','8','-sample_fmt','s32','-bits_per_raw_sample','24','-threads','1',str(dest)],check=True)
        checksum=audio(dest)
        assert audio(path)==checksum
        manifest[k]={'name':dest.name,'channels':2,'sample_rate_hz':48000,'duration_s':90,
                      'packed24_sha256':checksum,'bytes':dest.stat().st_size}
    write('分轨校验.json',manifest)
def sources():
    played=json.loads((DOC/'乐谱事件.json').read_bytes())['takes']
    items=[]
    for item in json.loads((STAGE/'takes_epic.json').read_bytes()):
        name=item['local']
        if name not in played:continue
        used=STAGE/name
        assert sha(used.read_bytes())==item['hash']
        items.append(dict(sample=name,ensemble=item['family'],events=played[name],
                          git_object=item['hash'],sha256=digest(used),
                          url=f"https://github.com/{repo}/blob/{revision}/"+quote(item['source'])))
    assert len(items)==len(played) and sum(x['events'] for x in items)==1623
    atmo=[]
    for path in sorted((R/'sources/location').glob('*.json')):
        for v in json.loads(path.read_bytes()):
            if v['file'] not in ('singlewind1.wav','singlewind3.wav','multiwind1.wav','birds-isaiah658.ogg',
                                     'murmur.mp3','wind_background_noise_2.wav','DifferentSteps.zip','VistulaShort.mp3'):continue
            x={k:v[k] for k in ('file','source','author','license','sha256')}
            assert digest(path.parent/v['file'])==x['sha256']
            atmo.append(x)
    assert len(atmo)==8,len(atmo)
    write('声音来源.json',{'orchestra':{'catalogue':'VSCO 2 Community Edition','license':'CC0 1.0',
                'project':'https://versilian-studios.com/vsco-community/','revision':revision,'audio':items},
                'locations':atmo,'master_sha256':digest(MUSIC/'潜行·电影混音.wav')})
    print('Credited',len(items),'instrument recordings and',len(atmo),'field sources')
if __name__=='__main__':
    sources()
    stems()

