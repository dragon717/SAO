"""Publish the original 4K hero frame for each chapter, without a title overlay."""
from pathlib import Path
from showbook import F,R,sha,put
from cue_sheet import SHOTS
from PIL import Image
import argparse,os,shutil
ALBUM=F/'制作记录/电影原帧'
def publish(partial=False):
    ALBUM.mkdir(parents=True,exist_ok=True)
    stamps=[]
    for j,(f,cut) in enumerate(zip([55,151,308,440,631,776,992,1102,1177,1380,1525,1719,1856,2057],SHOTS),1):
        assert cut[0]*24<f<=cut[1]*24
        label=cut[3].split(' · ')[1].split(' / ')[0]
        src=R/'print'/f'{f:04d}.jpg';dest=ALBUM/f'{j:02d} {label} · {f:04d}.jpg'
        if partial and not src.is_file():continue
        with Image.open(src) as im:
            assert im.size==(3840,2160);im.verify()
        if not dest.exists() or sha(dest)!=sha(src):
            temp=dest.with_suffix('.copy.jpg')
            shutil.copyfile(src,temp);temp.replace(dest)
        stamps.append(dict(frame=f,filename=dest.name,t=(f-1)/24,sha256=sha(dest)))
    if not partial:put(F/'制作记录/验收/原帧索引.json',stamps)
    print(len(stamps),'4K source frames published')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--partial',action='store_true')
    publish(parser.parse_args().partial)
