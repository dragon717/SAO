"""Read the locked camera, both game renderers and the photographic input.
Publish measurements, without claiming frame equality between different shaders.
"""
from pathlib import Path
import json,csv,math,os,hashlib
import numpy as np
from PIL import Image
from showbook import R,F,ROOT,put,sha,load,rows
from calibrate import CAMERAS
folder=F/'制作记录/表面与日照'
raw=folder/'原始数据'
shots=F/'制作记录/Godot 实机'
def measurements(p):
    with Image.open(p) as im:
        size=im.size
        im.draft('RGB',(640,360))
        rgb=np.asarray(im.convert('RGB').resize((640,360),Image.Resampling.LANCZOS)).astype('f')/255.
    light=rgb@np.array([.2126,.7152,.0722],dtype='f')
    vals=[*rgb.mean(axis=(0,1)),light.mean(),*np.percentile(light,[5,50,95])]
    return size,[float(round(y,6)) for y in vals]
def publish():
    records=[];poses=[]
    for frame in load(raw/'坐标换算.json'):poses.append(frame)
    by_index={f['frame']:f for f in poses}
    sources={name:load(raw/f'Godot {name} 读数.json') for name in ('Forward+','Mobile')}
    grouped={k:{x['frame']:x for x in v['frames']} for k,v in sources.items()}
    names=['电影','Forward+','Mobile']
    metrics=['R 均值','G 均值','B 均值','亮度均值','P05','P50','P95']
    head=['镜号','帧','秒','后端','宽','高',*metrics,'与电影的亮度均值差','机位偏移（场景单位）','方向分量最大偏差',
        '垂直视场误差(°)','主光强度','环境光强度','雾密度','曝光倍率','AgX 白点','AgX 对比度','屏幕空间遮蔽','平面反射','阴影距离','绘制调用','三角面等图元']
    evidence={'matched':{},'renderer':{},'game_images':{}}
    for n in grouped:
        for p in sorted((shots/n).glob('*.png')):
            evidence['game_images'][p.relative_to(shots).as_posix()]=sha(p)
    for k,(_,indices) in CAMERAS.items():
        for i in indices:
            q=by_index[i]
            f=R/'print'/f'{i:04d}.jpg'
            size,values=measurements(f)
            assert size==(3840,2160)
            row=[k,i,q['timeline_s']]
            records.append([*row,'电影',*size,*values,0.,*['']*(len(head)-14)])
            assert len(records[-1])==len(head)
            for renderer in grouped:
                r=grouped[renderer][i]
                result=shots/'同机位'/renderer/f'{i:04d}.png'
                size2,read=measurements(result)
                assert size2==(1280,720)
                error=np.linalg.norm(np.array(q['game_position'])-r['position'])
                angles=max(float(np.max(np.abs(np.array(q['game_'+v])-r[v]))) for v in ('right','up','back'))
                fov=abs(q['vfov_deg']-r['vfov_deg'])
                assert error<.002 and angles<.00003 and fov<.0003
                evidence['matched'][result.relative_to(shots).as_posix()]=sha(result)
                bucket=evidence['renderer'].setdefault(renderer,{'max_position_units':0.,'max_basis_component':0.,'max_vfov_deg':0.,'count':0})
                for name,score in [('max_position_units',error),('max_basis_component',angles),('max_vfov_deg',fov)]:
                    bucket[name]=max(bucket[name],float(score))
                bucket['count']+=1
                records.append([*row,renderer,*size2,*read,read[3]-values[3],error,angles,fov,
                  *[r[t] for t in ('key_energy','ambient','density','exposure','agx_white','agx_contrast','ssao','planar_reflection','shadow_max_m','calls','primitives')]])
                assert len(records[-1])==len(head)
    assert len(records)==93
    assert len(evidence['game_images'])==48 and len(evidence['matched'])==62
    rows(folder/'同机位读数.csv',head,records)
    evidence['description']='画面读数在 640 × 360 缩图上计算。R、G、B 为显示编码值，亮度为 0.2126 R + 0.7152 G + 0.0722 B，范围为 0 至 1。用于定位实机明暗落差，不代表物理照度。'
    put(F/'制作记录/验收/同机位核对.json',evidence)
    print(evidence['renderer'])
if __name__=='__main__':publish()
