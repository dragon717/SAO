"""Export the recorded orchestral events to a DAW tempo map and an editable Type 1 score.

Run after epic.py and dubbing.py. Only the sample log is used; no new performance is
synthesised. Time conversion is checked against the file after writing.
"""
from pathlib import Path
import json,struct,os,re,ast,bisect,math,csv,collections
HERE=Path(__file__).resolve().parent
F=HERE.parents[2]/'制作/场景/艾恩葛朗特'
D=F/'制作记录/音乐'
PPQ=1920

def array(file,key):
    module=ast.parse((HERE/file).read_text(encoding='utf-8'))
    return next(ast.literal_eval(node.value) for node in module.body if isinstance(node,ast.Assign)
       and isinstance(node.targets[0],ast.Name) and node.targets[0].id==key)
BARS=array('epic.py','BARS')
SHOTS=array('cinema.py','SHOTS')
BEATS=[0.,3.75]+[v[0] for v in BARS]
# Accurately reconstruct a four-beat grid around the already recorded attacks.
CLOCK=[round(v*1_000_000) for v in BEATS]
BEAT_LEN=[round((b-a)/4) for a,b in zip(CLOCK,CLOCK[1:])]
def tick(t):
    if t>=90:return (len(BEATS)-1)*PPQ*4
    j=max(0,bisect.bisect_right(BEATS,t)-1)
    return max(0,round(PPQ*(4*j+(t-BEATS[j])*4/(BEATS[j+1]-BEATS[j]))))
def varint(n):
    assert 0<=n<=0x0fffffff
    block=[n&127];n>>=7
    while n:
        block.append((n&127)|128);n>>=7
    return bytes(block[::-1])
def meta(k,v):
    if isinstance(v,str):v=v.encode('utf-8')
    return bytes([255,k])+varint(len(v))+v
def track(events):
    records=bytearray()
    last=0
    for t,priority,v in sorted(events,key=lambda a:a[:2]):
        records+=varint(t-last)+v;last=t
    records+=varint(tick(90)-last)+meta(47,b'')
    return b'MTrk'+struct.pack('>I',len(records))+bytes(records)
def note(value):
    if not isinstance(value,str):return int(round(value))
    n,o,k=re.fullmatch(r'([A-G])([#b]?)(\d)',value).groups()
    return 12*(int(k)+1)+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[n]+{'':0,'#':1,'b':-1}[o]
def drums(key):
    return next(x for a,x in [('timp',41),('bdrum',36),('tenor',47),('gong',52),
                   ('crash',49),('snare',38),('susp',57),('EthnicLargeMallet',45),('EthnicLargeSticks',43)] if key.startswith(a))
programs={
    'bass':43,'cello':42,'bigcello':42,'short':45,'cellos_sp':42,'vla_sp':41,'vln_sp':40,
    'viola':41,'violet':41,'strings':49,'forte':48,'solo':40,'tremolo':44,
    'horn':60,'bright_horn':60,'trumpet':56,'lowbrass':57,'tuba':58,'horn_sp':60,
    'trumpet_sp':56,'brass_sp':57,'flute':73,'oboe':68,'harp':46,'glock':9}
channels=[i for i in range(16) if i!=9]
def export():
    log=json.loads((D/'乐谱事件.json').read_text(encoding='utf-8'))
    events=log['cues']
    conductor=[(0,0,meta(3,'01 | Ascent | 24 fps')),(0,1,meta(88,bytes([4,2,24,8]))),
      (0,1,meta(89,bytes([2,1]))),(tick(73.5),1,meta(89,bytes([2,0])))]
    for j,us in enumerate(BEAT_LEN):conductor.append((4*PPQ*j,2,meta(81,us.to_bytes(3,'big'))))
    for a,b,k,label in SHOTS:
        conductor.append((tick(a),3,meta(6,f'{a:06.3f} | '+label.split('/ ')[1])))
    for a,title in [(7.265,'Entry breath'),(72.983,'Hold'),(73.5,'Tutti D'),(86.25,'Home D'),(89.984,'Release')]:
        conductor.append((tick(a),4,meta(6,title)))
    tracks=[track(conductor)]
    split=collections.defaultdict(list)
    for t,key,p,dur,gain,pan,sample in events:
        program=programs.get(key)
        if program is not None:
            pos=list(programs).index(key)
            port=pos//15;ch=channels[pos%15];midi=note(p)
            title=key
        else:
            port=0;ch=9;midi=drums(key)
            title='percussion'
        assert 0<=midi<=127
        vel=min(126,max(4,round(12+(gain+51.)*2.91)))
        split[(title,port,ch,program)].append((tick(t),tick(t+dur),midi,vel,pan))
    sequence=[]
    for (title,port,ch,program),part in split.items():
        track_name=f'{len(tracks)+1:02d} | {title}'
        e=[(0,0,meta(3,track_name)),(0,1,meta(33,bytes([port])))]
        if program is not None:e.append((0,2,bytes([192+ch,program])))
        pan=round((sum(x[-1] for x in part)/len(part)+1)*63.5)
        e.append((0,3,bytes([176+ch,10,pan])))
        recent={}
        for start,end,midi,velocity,_ in reversed(part):
            if start>=tick(90):continue
            end=min(end,recent.get(midi,tick(90)))
            end=max(start+1,end)
            e.extend([(start,6,bytes([144+ch,midi,velocity])),(end,5,bytes([128+ch,midi,0]))])
            recent[midi]=start
            sequence.append((start,port,ch,midi,velocity))
        tracks.append(track(e))
    dest=D/'潜行·管弦乐编排.mid'
    dest.write_bytes(b'MThd'+struct.pack('>IHHH',6,1,len(tracks),PPQ)+b''.join(tracks))
    with (D/'节拍与画面.csv').open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.writer(out)
        w.writerow(['编辑小节','首拍秒数','最接近的画面帧','末端秒数（不含）','每分钟四分音符','和声配器音高（低至高）','镜头'])
        for j,us in enumerate(BEAT_LEN):
            t=BEATS[j]
            title=next(label for a,b,_,label in SHOTS if a<=t<b)
            w.writerow([j+1,t,round(t*24)+1,BEATS[j+1],round(60e6/us,5),BARS[j-2][1] if j>=2 else '自由进入',title])
    validate(dest,sequence,events[:])
def validate(path,expected,events):
    # Reparse the byte stream; require matched notes and a 90-second conductor.
    fp=path.open('rb')
    def size():return int.from_bytes(fp.read(4),'big')
    def vl():
        v=0
        while True:
            b=fp.read(1)[0]
            v=(v<<7)+(b&127)
            if b<128:return v
    assert fp.read(4)==b'MThd' and size()==6
    mode,n,ppq=struct.unpack('>HHH',fp.read(6));assert mode==1 and ppq==PPQ
    attacks=[];tempi=[];stops=[]
    for j in range(n):
        assert fp.read(4)==b'MTrk'
        length=size();finish=fp.tell()+length;clock=0;port=0
        playing=collections.Counter()
        while fp.tell()<finish:
            clock+=vl()
            status=fp.read(1)[0]
            if status==255:
                tag=fp.read(1)[0];body=fp.read(vl())
                if tag==33:port=body[0]
                if tag==81:tempi.append((clock,int.from_bytes(body,'big')))
                if tag==47:stops.append(clock)
            elif (status&240)==192:fp.read(1)
            else:
                note_id,velocity=fp.read(2)
                if (status&240)==144:
                    attacks.append((clock,port,status&15,note_id,velocity))
                    playing[note_id]+=1
                if (status&240)==128:playing[note_id]-=1
        assert fp.tell()==finish and not any(playing.values())
    assert not fp.read(1)
    assert len(stops)==n and len(set(stops))==1
    assert sorted(attacks)==sorted(expected) and len(attacks)==len(events)
    def seconds(at):
        return sum(us*max(0,min(at-t,4*PPQ)) for t,us in tempi)/PPQ/1e6
    delta=max(abs(seconds(k[0])-ev[0]) for k,ev in zip(sorted(attacks),sorted(events)))
    assert delta<.00033 and abs(seconds(stops[0])-90)<.00004
    report={'type':mode,'tracks':n,'ppq':PPQ,'tempo_entries':len(tempi),'note_events':len(attacks),
            'duration_seconds':seconds(stops[0]),'max_error_ms':round(delta*1000,5)}
    (D/'MIDI校验.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(report)
if __name__=='__main__':export()

