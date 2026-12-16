"""CC0 source audio used for location texture. File links are read from the credited original pages."""
import re,json,sys,os,hashlib,subprocess,html
from pathlib import Path
from urllib.parse import urljoin,urlsplit,unquote
from concurrent.futures import ThreadPoolExecutor

base=Path(os.environ.get('AINCRAD_WORK','build/sky100'))/'sources'/'location'
base.mkdir(parents=True,exist_ok=True)
catalog={
 'ambient-bird-sounds':('isaiah658',['birds-isaiah658.ogg']),
 'sea-and-river-wave-sounds':('RandomMind',['VistulaShort.mp3']),
 'different-steps-on-wood-stone-leaves-gravel-and-mud':('TinyWorlds',['DifferentSteps.zip']),
 'clock-wind-sounds':('Brian MacIntosh',['multiwind1.wav','singlewind1.wav','singlewind3.wav','tickloop-amp.wav']),
 'mild-wind-background-noise':('Bashar3A',['wind background noise 2.wav']),
 'murmur':('sample.cloud',['murmur.mp3']),
}
def download(url,dest):
    if dest.exists() and dest.stat().st_size>1024:return
    part=dest.with_suffix(dest.suffix+'.part')
    subprocess.run(['curl','-fLsS','-g','--retry','2','-A','AincradFilm/1.0','--max-time','650','--connect-timeout','14','-o',str(part),url],check=True)
    assert part.stat().st_size>1024
    if dest.suffix!='.html':
        assert part.read_bytes()[:2] not in (b'<!',b'<h',b'<H')
    part.replace(dest)
def sound(entry):
    name,(creator,keys)=entry
    url='https://opengameart.org/content/'+name
    try:
        if name=='murmur':
            url='https://sample.cloud/sounds/ast_01M8Z6Z6SBFK087JT9N091N89G'
            links=['https://files.sample.cloud/p/a/ast_01M8Z6Z6SBFK087JT9N091N89G/r1/preview.mp3']
        else:
            page=base/(name+'.html')
            download(url,page)
            data=page.read_text()
            assert re.search(r'class=[\x27"]license-name[\x27"]>CC0<',data)
            links=[urljoin(url,html.unescape(x)) for x in re.findall(r'href=["\x27]([^"\x27]+?\.(?:ogg|mp3|zip|wav))["\x27]',data,flags=re.I)]
            links=[s for s in links if s.startswith("https://opengameart.org/sites/default/files/")]
        result=[]
        for k in keys:
            source=links[0] if name=='murmur' else next((link for link in links if re.sub(r'_\d+(?=\.[a-zA-Z0-9]+$)','',unquote(urlsplit(link).path)).endswith(k)),None)
            if not source:raise ValueError((k,links))
            dest=base/k.replace(' ','_')
            download(source,dest)
            result.append(dict(file=dest.name,author=creator,source=url,link=source,license='CC0 1.0',sha256=hashlib.sha256(dest.read_bytes()).hexdigest()))
            print('LOCATION',dest.name,dest.stat().st_size,flush=True)
        (base/(name+'.json')).write_text(json.dumps(result,indent=2))
    except Exception as e:
        print('Source unavailable:',name,str(e),flush=True)
if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(sound,catalog.items()))
