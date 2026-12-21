"""Mix UE event logs against the project's existing, unmodified 48 kHz banks.
Use the same 30 Hz edit decisions as the picture. No synthesized fallback.
"""
from __future__ import annotations

import argparse
import csv
import json
from functools import lru_cache
from pathlib import Path
import math
import subprocess
import numpy as np
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d, uniform_filter1d

ROOT = Path(__file__).resolve().parents[1]
RATE, FPS, TICK = 48_000, 30, 1600
BANK = ROOT / "Art" / "Audio"
SCORE = ROOT / "Art" / "Score"
LEGACY = ROOT / "Art" / "LegacySound"

@lru_cache(maxsize=96)
def read_wav(path: Path):
    rate, wave = wavfile.read(path)
    if rate != RATE or wave.dtype != np.int16:
        a = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path), "-ar", str(RATE),
                                     "-ac", "2", "-f", "f32le", "-"])
        return np.frombuffer(a, dtype="<f4").reshape((-1, 2))
    values = wave.astype("float32") / 32768.
    return np.stack([values, values],axis=1) if values.ndim == 1 else values

def cue(name):
    return read_wav((LEGACY if name.startswith("Legacy_") else BANK) / (name + ".wav"))

def regions(source, shot, timeline):
    if timeline:
        rows = json.loads(timeline.read_text(encoding="utf-8"))["cuts"]
    else:
        frames = int(subprocess.check_output(["ffprobe", "-v", "error", "-select_streams","v:0",
                            "-show_entries","stream=nb_frames","-of","csv=p=0",str(source/(shot+".mp4"))]))
        rows = [[shot,0,frames]]
    assert all(isinstance(x,int) and isinstance(y,int) and y>x>=0 for _,x,y in rows)
    return rows

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,default=ROOT/"LocalProof"/"Reel")
    choice=parser.add_mutually_exclusive_group(required=True)
    choice.add_argument("--timeline",type=Path)
    choice.add_argument("--shot")
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    rows=regions(args.source,args.shot,args.timeline)
    length=sum(y-x for _,x,y in rows)*TICK
    mix=np.zeros((length,2),dtype=np.float32)
    events=[]
    def place(frame, wave, gain, pan=0., stop=length, fade=.017, track="env"):
        at=round(frame*TICK)
        a=max(0,-at); z=min(len(wave),length-at,stop-at)
        if z<=a:return
        # Equal power pan in listener coordinates. Leave the original stereo
        # field intact for atmospheres and the already-scored clock movement.
        pan=np.clip(pan,-1.,1.)
        block=wave[a:z]*(np.array([math.sqrt(1.-pan),math.sqrt(1.+pan)],dtype="float32")*gain)
        n=min((z-a)//2,round(fade*RATE))
        if n:
            block[-n:] *= np.linspace(1.,0.,n,dtype=np.float32)[:,None]
            k=n if a or fade>=.05 else min(n,80)
            block[:k] *= np.linspace(0.,1.,k,dtype=np.float32)[:,None]
        mix[at+a:at+z]+=block
        events.append((round((at+a)/TICK,3),round((at+a)/RATE,4),track,round(gain,3),round(float(pan),3)))
    bed=read_wav(SCORE/"clock-air.wav")
    if args.timeline:
        music=read_wav(SCORE/"clock-music.wav")
        place(0,music,.97 if args.timeline.stem=="spellbook" else 1.09,fade=.66,track="clock-music")
    for at in range(0,length,len(bed)-RATE):
        place(at/TICK,bed,.62 if args.shot=="storm" else .81,fade=1.18 if len(bed)<length else .26,track="clock-air")
    pos=0
    for key,start,end in rows:
        offset=pos-start
        stop=min(length,(pos+end-start+8)*TICK)
        def sound(frame,name,gain,pan=0.):
            if start<=frame<end:place(frame+offset,cue(name),gain,pan,stop,track=key+"/"+name)
        before={}
        if key=="storm":
            # Quiet the birds as cloud rolls in. Leave room for the first leader.
            if args.shot:
                seconds=np.arange(start*TICK,end*TICK,dtype=np.float32)/RATE
                darkness=np.clip((seconds-8.)/15.,0.,1.)*np.clip((58.-seconds)/6.,0.,1.)
                mix[pos*TICK:(pos+end-start)*TICK]*=(1.-.94*darkness)[:,None]
            for f in range(345,1600,87):
                if f+94<start or f>=end:continue
                volume=.058*min(1.,(f-250.)/390.)
                place(f+offset,cue("wind"),volume*.56,.49*math.sin(f*.33),stop,.32,"storm/wind")
            for f in [552,664,805,939,986]:
                if start<=f<end:place(f+offset,cue("thunder")[int(.29*RATE):],.084,-.13,stop,.21,"storm/cloud")
            # A rain cue cues weather creation. The drops reach the ground
            # much later. Follow the same window as Weather::rain().
            rain=cue("rain")
            for frame in range(1008,1661,78):
                if frame+90<start or frame>=end:continue
                wet=max(0.,min(1.,(frame-979)/56.,(1684-frame)/126.))
                at=frame+offset
                a=max(0,(pos-at)*TICK)
                if a>=len(rain):continue
                place(max(pos,at),rain[a:],.29*wet,.04*math.sin(frame),stop,.4,"storm/rain")
        with (args.source/(key+"-events.csv")).open(encoding="utf-8") as src:
            for ev in csv.DictReader(src):
                f=int(ev["frame"]); name=ev["cue"]; identity=int(ev["id"])
                if not start<=f<end or name=="rain":continue
                if name in {"stone","timber","split","foot","alert","hurt","grip","thunder","flower","ice","ignition","wind"}:
                    if f-before.get(name,-20)<(11 if name in {"flower","ice","ignition","wind"} else 4 if name=="stone" else 3):continue
                    before[name]=f
                if key=="fight" and name=="unlock" and f<145:continue
                d=float(ev["distance"])
                pan=.8*float(ev["pan"])
                gain=float(ev["level"])/math.sqrt(1.+.021*d*d)
                if name=="rumble":
                    which="rumble" if identity not in (1,2) else f"rumble_{identity}"
                    sound(f,which,min(.82,gain*1.56),pan)
                    sound(f+3,"Legacy_collapse" if identity!=2 else "Legacy_fault",.38,pan)
                elif name=="thunder":
                    if identity%3==1:
                        sound(f,"rumble_2",.38,pan)
                        sound(f,"splash",.31,pan)
                    else:sound(f,name,.36 if identity%2 else .48,pan)
                    place(f+offset+5+identity%3,cue("thunder")[int(.35*RATE):],.18,pan*.52,stop,.21,"storm/tail")
                elif name in {"ice","flower"}:sound(f,name,.195 if name=="ice" else .21,pan)
                elif name=="wind" and key in {"vortex","tornado"}:
                    sound(f,name,.084 if identity==6 else .09,pan)
                elif name=="rewind":
                    sound(f,name,.69,pan)
                    place(f+offset-5,cue("Legacy_collapse")[::-1],.29,-.12,stop,.09,"time/reverse")
                elif name=="hit" and identity==-11:
                    sound(f-4,"swipe_light",.12,.35)
                    sound(f,"hit",.79,pan);sound(f,"foot",.32,pan)
                elif name=="grip" and identity==-12:
                    sound(f,"grip",.49,-.44);sound(f,"Legacy_lift",.35,-.29)
                    sound(f+9,"wind",.18,-.13)
                elif name=="arc":
                    sound(f-3,"swipe",.37,.32);sound(f,"arc",.73,pan)
                    sound(f+1,"Legacy_edge",.53,-.26)
                elif name=="charge":sound(f,name,.47,.29)
                elif name=="wind" and identity==-13:sound(f,"Legacy_lift",.66,pan)
                elif name=="victory":
                    sound(f+9,"Legacy_pearls",.31,pan);sound(f+27,"unlock",.27,pan)
                elif name=="swipe" and identity==-8:continue
                else:sound(f,name,min(.64,gain*(.48 if name in {"stone","timber"} else .74)),pan)
        # Body animation and props have no gameplay triggers. Use their
        # designed contact phase for the existing foley.
        if key=="bristle":
            sound(12,"foot",.25,-.13);sound(37,"foot",.21,.17)
        if key=="saber":
            sound(12,"swipe",.36,.16);sound(20,"foot",.32,-.13)
        if key=="roll":
            sound(37,"swipe_light",.21,-.2);sound(43,"foot",.5,.1);sound(50,"foot",.48,.19)
        if key=="forge":
            for j in (1,2,3,4):
                phase=round((j-.62)*FPS/.69)
                sound(phase,"stone",.32,-.16);sound(phase,"grip",.18,-.16)
        if key=="wrist":sound(16,"grip",.19,.16)
        if key=="market":sound(49,"touch",.071,.02)
        if key=="clock":sound(13,"Legacy_pearls",.12,.4)
        if key=="ascent":
            sound(20,"Legacy_pearls",.17,.05);sound(129,"restore",.19,-.16)
        pos+=end-start
    # Keep a 6 ms headroom window. Use the same envelope on both channels.
    peak=np.max(np.abs(mix),axis=1)
    gain=np.minimum(1.28,.85/np.maximum(.002,maximum_filter1d(peak,1921)))
    gain=uniform_filter1d(gain,577)
    mix*=gain[:,None]
    fade=min(round(.19*RATE),length//3)
    mix[-fade:]*=np.linspace(1.,0.,fade,dtype="float32")[:,None]
    assert np.isfinite(mix).all() and .003<np.sqrt(np.mean(mix*mix))<.31
    assert np.max(np.abs(mix))<.951
    args.out.parent.mkdir(parents=True,exist_ok=True)
    wavfile.write(args.out,RATE,np.rint(mix*32767).astype("<i2"))
    with args.out.with_suffix(".csv").open("w",encoding="utf-8",newline="") as f:
        writer=csv.writer(f);writer.writerow(["frame","seconds","cue","gain","pan"]);writer.writerows(sorted(events))
    print(f"PASS {len(events)} layers, {pos} frames, {length/RATE:.3f}s, stereo 48 kHz, peak {np.max(np.abs(mix)):.3f}")

if __name__=="__main__":
    main()
