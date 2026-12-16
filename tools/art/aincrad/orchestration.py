"""The second orchestration expands the first ensemble with bowed ostinati, bass drum and brass.
CC0 natural dynamics and round robins are selected from the publisher's pinned Git tree.
"""
import re,json
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from chamber import ROOT,choose,fetch
families={
 'cellos_sp':('Strings/Cello Section/spic','C1 E1 G1 B1 D2 F2 A2 C3 E3 G3',[2],2),
 'vln_sp':('Strings/Violin Section/Spic','A2 B2 D3 F#3 A3 C4 E4 G4 B4 D5',[2],2),
 'vla_sp':('Strings/Viola Section/spic','C2 E2 G2 B2 D3 F3 A3 C4 E4',[2],2),
 'tuba':('Brass/Tuba/sus','F0 A#0 D#1 F1 A#1',[2,3],1),
 'lowbrass':('Brass/Tenor Trombone/sus','C#1 F1 A#1 D2 F2 C3 D#3',[2,3],1),
 'brass_sp':('Brass/Tenor Trombone/stac','F1 A#1 D2 F2 C3',[3],2),
 'horn_sp':('Brass/F Horn/stac','G1 D2 F2 A2 C3',[3],2),
 'trumpet':('Brass/Trumpet/sus','A2 C3 D#3 G3 A#3 D4 F4 A4',[3],1),
 'trumpet_sp':('Brass/Trumpet/stac','C3 F3 G3 A#3 D4 F4',[3],2),
 'solo':('Strings/Solo Violin/Arco Vib','A3 C4 E4 G4 A4 C5 E5',[1,3],1),
 'bigcello':('Strings/Cello Section/susvib','B1 A2 E3 G3 B3 D4',[3],1),
 'violet':('Strings/Viola Section/susvib','D2 G2 D3 A3 C4 E4 G4',[2],1),
 'forte':('Strings/Violin Section/susVib','G2 B2 F#3 E4 B4 D5',[2],1),
 'bright_horn':('Brass/F Horn/sus','C1 D#1 G1 A#1 C3',[3],1),
}
hits={
 'drums/bass':'bdrum_fff_1 bdrum_f_1 bdrum_muted_ff_1 bdrum_roll_short_1 bdrum_roll_short_2',
 'drums/other/ethnic/giant/mallet':'EthnicLargeMallet_hit_ff_1 EthnicLargeMallet_hit_ff_2 EthnicLargeMallet_hit_mf_1',
 'drums/other/ethnic/giant/sticks':'EthnicLargeSticks_hit_f_1 EthnicLargeSticks_hit_f_2 EthnicLargeSticks_hit_mp_1',
 'drums/snare/drum3_marching':'snare3_f_1 snare3_f_2 snare3_mp_1 snare3_p_1 snare3_p_2 snare3_rimshot_f_1',
 'drums/tenor/tenor_lower':'tenor_f_1 tenor_f_2 tenor_mf_1',
 'varMetal/Cymbals/clash':'crash_hit_ff_loose',
 'varMetal/Cymbals/susp':'susp_hit_softmall_roll2_cresc susp_hit_hardmall_mf susp_hit_softmall_mp',
 'varMetal/Gong':'gong_hit_f gong_hit_mp gong_smack_light1'
}
def orchestration():
    first=json.loads((ROOT/'takes.json').read_text()) if (ROOT/'takes.json').exists() else choose()
    data={e['path']:e for e in json.loads((ROOT/'catalogue.json').read_text())['tree'] if e['type']=='blob'}
    selected=[]
    def add(family,path,note='',level=1,take=1):
        stem=family if not note else family+'_'+note.replace('#','s')+'_'+str(level)+'_'+str(take)
        if path not in data:
            print('Skipped',path,flush=True);return
        selected.append(dict(local=stem+'.wav',source=path,family=family,pitch=note,layer=level,hash=data[path]['sha'],bytes=data[path]['size']))
    for folder,items in hits.items():
        for name in items.split():
            add(name,'VSCO 1 Percussion/'+folder+'/'+name+'.wav')
    for k,(folder,notes,layers,takes) in families.items():
        choices=[source for source in data if str(Path(source).parent)==folder and source.endswith('.wav')]
        for note in notes.split():
            for layer in layers:
                flag=('p' if layer==1 else 'f') if k=='solo' else 'v'+str(layer)
                expr=r'_'+re.escape(note)+'_'+flag+r'(_|\.)'
                paths=sorted(q for q in choices if re.search(expr,Path(q).name))
                for i,path in enumerate(paths[:takes]):
                    add(k,path,note,layer,i+1)
    print('Additional recordings',len(selected),round(sum(el['bytes'] for el in selected)/1.e6,1),'MB',flush=True)
    (ROOT/'takes_epic.json').write_text(json.dumps(first+selected,indent=2))
    with ThreadPoolExecutor(max_workers=5) as pool:
        print('Verified',sum(pool.map(fetch,selected)),'of',len(selected))
if __name__=='__main__':orchestration()
