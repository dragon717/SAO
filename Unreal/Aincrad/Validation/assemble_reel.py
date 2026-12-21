"""Cut an original trailer or a numbered spell reel from UE viewport captures."""
import argparse
from pathlib import Path
import json
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
CHECK=ROOT/"Validation"
FF=["ffmpeg","-hide_banner","-loglevel","error","-nostdin","-y"]
NAMES={"fire":("流火","IGNIS"),"frost":("霜凝","FROST"),"gale":("风压","GALE"),
       "bloom":("繁花","BLOOM"),"meteor":("炎爆","NOVA"),"vortex":("奇点","UMBRA"),
       "tornado":("龙卷","TEMPEST"),"time":("时溯","CHRONOS"),"cut":("雷闪","CLEAVE"),"water":("凝水","AQUA")}

def info(path):
    cmd=["ffprobe","-v","error","-show_entries","stream=codec_type,width,height,nb_frames,avg_frame_rate,duration",
         "-of","json",str(path)]
    return json.loads(subprocess.check_output(cmd))["streams"]

def main():
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument("edit",choices=("first_floor","spellbook"))
    args.add_argument("--source",type=Path,default=ROOT/"LocalProof"/"Reel")
    args.add_argument("--out",type=Path,required=True)
    opt=args.parse_args()
    timeline=CHECK/(opt.edit+".json")
    cuts=json.loads(timeline.read_text(encoding="utf-8"))["cuts"]
    total=sum(end-first for key,first,end in cuts)
    for name,a,b in cuts:
        stream=info(opt.source/(name+".mp4"))[0]
        assert stream["codec_type"]=="video" and stream["width"]==1920 and stream["height"]==1080,name
        assert stream["avg_frame_rate"]=="30/1" and int(stream["nb_frames"])>=b>a>=0,(name,stream)
    tmp=ROOT/"LocalProof"/"Cut"/opt.edit
    tmp.mkdir(exist_ok=True,parents=True); opt.out.parent.mkdir(exist_ok=True,parents=True)
    typebin=tmp/"film_type"
    subprocess.run(["xcrun","swiftc",CHECK/"film_type.swift","-o",typebin],check=True)
    track=tmp/"master.wav"
    subprocess.run([sys.executable,CHECK/"mix_reel.py","--timeline",timeline,"--source",opt.source,"--out",track],check=True)
    story={"fight":("01","牵引","GRASP"),"time":("02","时溯","CHRONOS"),"meteor":("03","炎爆","NOVA"),
           "storm":("04","积雨云","TEMPEST")}
    if opt.edit=="first_floor":
        for n,label,latin in story.values():subprocess.run([typebin,tmp,"spell",n,label,latin],check=True)
        subprocess.run([typebin,tmp,"title"],check=True)
        subprocess.run([typebin,tmp,"outro"],check=True)
    else:
        for i,(key,_,_) in enumerate(cuts):
            subprocess.run([typebin,tmp,"spell",f"{i+1:02d}",*NAMES[key]],check=True)
    # A single encoder consumes a continuous stream from the ordered clips.
    # Intermediate decoded images are never written to disk.
    output=tmp/"workprint.mp4"
    cmd=FF+["-f","rawvideo","-pixel_format","yuv420p","-video_size","1920x1080","-framerate","30",
            "-i","pipe:0","-i",track,"-map","0:v:0","-map","1:a:0","-c:v","libx264","-preset","medium",
            "-threads","6","-crf","16","-maxrate","32M","-bufsize","52M","-pix_fmt","yuv420p",
            "-colorspace","bt709","-color_trc","bt709","-color_primaries","bt709",
            "-c:a","aac","-b:a","256k","-movflags","+faststart","-metadata","title="+("艾恩葛朗特 · 起始之层" if opt.edit=="first_floor" else "原野术式 · 十章"),
            "-metadata","comment=UE 5.9 | Mac viewport | authored replay | 30 fps",output]
    with subprocess.Popen(cmd,stdin=subprocess.PIPE) as encoder:
        try:
            for i,(key,a,b) in enumerate(cuts):
                src=opt.source/(key+".mp4")
                overlay=None
                if opt.edit=="spellbook":overlay=tmp/f"spell{i+1:02d}.png"
                elif key in story and (i==0 or cuts[i-1][0]!=key):overlay=tmp/("spell"+story[key][0]+".png")
                elif i==0:overlay=tmp/"title.png"
                elif i==len(cuts)-1:overlay=tmp/"outro.png"
                inputs=["-threads","2","-ss",f"{a/30:.8f}","-i",src]
                nodes=["[0:v]setpts=PTS-STARTPTS[clip]"]
                base="clip"
                if overlay:
                    start=9 if i==0 and opt.edit=="first_floor" else 58 if i==len(cuts)-1 and opt.edit=="first_floor" else 4
                    fader=12 if opt.edit=="first_floor" else 7
                    label_end=min(b-a-fader-3,66) if opt.edit=="first_floor" and key in story else b-a-fader-3
                    inputs.extend(["-loop","1","-framerate","30","-i",overlay])
                    nodes.append(f"[1:v]format=rgba,fade=t=in:s={start}:n={fader}:alpha=1,fade=t=out:s={label_end}:n={fader}:alpha=1[words]")
                    nodes.append("[clip][words]overlay=0:0:shortest=1[plated]")
                    base="plated"
                grade="format=yuv420p"
                if i==0:grade+=",fade=t=in:s=0:n=9"
                if i==len(cuts)-1:grade+=f",fade=t=out:s={b-a-18}:n=17"
                nodes.append(f"[{base}]{grade}[pictures]")
                take=FF+inputs+["-filter_complex_threads","2","-filter_complex",";".join(nodes),"-map","[pictures]",
                    "-frames:v",str(b-a),"-an","-c:v","rawvideo","-threads","2","-f","rawvideo","pipe:1"]
                subprocess.run(take,stdout=encoder.stdin,check=True)
                print(f"{key:<10} {a:4d}..{b-1:<4d} {b-a} frames",flush=True)
        finally:
            encoder.stdin.close()
        if encoder.wait()!=0:raise RuntimeError("master encoder failed")
    streams=info(output)
    assert int(streams[0]["nb_frames"])==total and len(streams)==2,streams
    assert abs(float(streams[0]["duration"])-float(streams[1]["duration"]))<.02,streams
    subprocess.run(["cp","-c",output,opt.out],check=True)
    print(f"PASS {total} frames, {total/30:.2f}s, 1080p30 + stereo")
if __name__=="__main__":main()
