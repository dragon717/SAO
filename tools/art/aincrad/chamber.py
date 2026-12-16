"""Small CC0 palette for the original score. Verify the original Git object ID for each PCM recording."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os,sys,hashlib,json,re,subprocess
from urllib.parse import quote

ROOT=Path(os.environ.get('AINCRAD_WORK','build/sky100'))/'sources'/'orchestra'
revision='440300901dfe9275fd84e0b7763af1f8443ae62e'
repo='sgossner/VSCO-2-CE'
# The VSCO source labels use C3 = middle C. Verify nominal pitch from the actual audio.
instruments={
 'bass':('Strings/Solo Contrabass/SusNV','G0:1 C1:1 E1:1 A1:1 D1:3'),
 'cello':('Strings/Cello Section/susvib','C1:1 E1:1 G1:1 B1:1 D2:1 F2:1 A2:1 C3:1 F2:3 G1:3 D2:3 C3:3'),
 'viola':('Strings/Viola Section/susvib','C2:1 E2:1 G2:1 B2:1 D3:1 F3:1 A3:1 C4:1 E4:1'),
 'strings':('Strings/Violin Section/susVib','G2:1 B2:1 D3:1 F#3:1 A3:1 C4:1 E4:1 G4:1 B4:1 D5:1 D3:2 A3:2 C4:2 G4:2'),
 'tremolo':('Strings/Violin Section/Trem','G2:1 D3:1 A3:1 C4:1'),
 'short':('Strings/Cello Section/pizzT','C1:2 G1:2 D2:1 A2:1 C3:1 G3:1'),
 'harp':('Strings/Harp','G1 D2 F2 A2 C3 E3 G3 B3 D4 F4 A4 C5 E5 G5'),
 'horn':('Brass/F Horn/sus','C1:2 G1:2 D2:1 F2:2 A2:2 C3:1 D2:3 F2:3 A2:3'),
 'flute':('Woodwinds/Flute/susvib','C3 E3 A3 C4 E4 A4'),
 'oboe':('Woodwinds/Oboe/Sus','A#2:1 D3:1 F3:1 A#3:1 D4:1'),
 'glock':('Percussion/Glock','G4 C5 G5'),
}
found=[('timp1','Percussion/Timpani/Timpani1_Hit_v1_rr1_Sum.wav'),
       ('timp3','Percussion/Timpani/Timpani3_Hit_v4_rr1_Sum.wav'),
       ('timp5','Percussion/Timpani/Timpani5_Hit_v4_rr2_Sum.wav'),
       ('roll','Percussion/Timpani/Rolls/Timpani3_Roll_v5_rr1_Sum.wav'),
       ('bronze','VSCO 1 Percussion/varMetal/Cymbals/clash/crash_hit_pp_loose.wav'),
       ('chime','Miscellania Raw/Misc 2/NepaleseBells/fx1_short_r01_main.wav')]
def sha(blob):return hashlib.sha1(b'blob '+str(len(blob)).encode()+b'\0'+blob).hexdigest()
def fetch(entry):
    path=ROOT/entry['local']
    if path.exists() and sha(path.read_bytes())==entry['hash']:return True
    url='https://raw.githubusercontent.com/'+repo+'/'+revision+'/'+quote(entry['source'],safe='/')
    for attempt in range(3):
        tmp=path.with_suffix('.part')
        if subprocess.run(['curl','-fsSL','--max-time','214','--connect-timeout','12','-o',str(tmp),url]).returncode:continue
        if tmp.stat().st_size==entry['bytes'] and sha(tmp.read_bytes())==entry['hash']:
            tmp.replace(path)
            print('Instrument',path.name,flush=True)
            return True
    print('Not available',path.name,flush=True);return False
def choose():
    ROOT.mkdir(exist_ok=True,parents=True)
    file=ROOT/'catalogue.json'
    if not file.exists():
        subprocess.run(['curl','-fsSL','--compressed','https://api.github.com/repos/'+repo+'/git/trees/'+revision+'?recursive=1','-o',str(file)],check=True)
    cat=json.loads(file.read_text())
    assert cat['sha']==revision and not cat['truncated']
    data={e['path']:e for e in cat['tree'] if e['type']=='blob' and e['path'].lower().endswith('.wav')}
    def record(key,source,pitch='',velocity=1):
        destination=key+('_'+pitch.replace('#','s')+'_'+str(velocity) if pitch else '')+'.wav'
        return dict(local=destination,source=source,family=key,pitch=pitch,layer=velocity,hash=data[source]['sha'],bytes=data[source]['size'])
    selected=[]
    for key,source in found:
        if source in data:selected.append(record(key,source))
    for key,(folder,pitches) in instruments.items():
        for choice in pitches.split():
            pitch,_,velocity=choice.partition(':')
            pattern=r'_'+re.escape(pitch)+(f'_v{velocity}' if velocity else r'(?:_|\.)')
            names=[k for k in data if str(Path(k).parent)==folder and re.search(pattern,Path(k).name)]
            if not names:
                print('No take for',key,choice);continue
            selected.append(record(key,names[0],pitch,int(velocity or 1)))
    (ROOT/'takes.json').write_text(json.dumps(selected,indent=2,ensure_ascii=False))
    print('VSCO · chosen',len(selected),'takes',round(sum(r['bytes'] for r in selected)*1e-6,1),'MB',flush=True)
    return selected
if __name__=='__main__':
    sel=choose()
    if '--catalogue' not in sys.argv:
        with ThreadPoolExecutor(max_workers=4) as pool:print('Recorded',sum(pool.map(fetch,sel)),'of',len(sel))

