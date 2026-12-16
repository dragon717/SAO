"""Generate links from the final dependency list, without indexing unused test downloads."""
from collections import defaultdict
from pathlib import Path
import json,hashlib
from showbook import F,R,load,CHAPTERS,sha,put
folder=F/'制作记录/表面与日照/原始数据'
source=load(folder/'纹理指纹.json');game=load(folder/'Godot 纹理图层.json')
assets=defaultdict(lambda:{'stages':set(),'images':set(),'runtime':set()})
def find(path):
    if path.startswith('sources/'):
        return 'Poly Haven',path.split('/')[1]
    if path.startswith('library/') and path.endswith(('.jpeg','.jpg','.png')) and (R/'sources/extras'/(Path(path).stem[:-1]+'.glb')).is_file():
        return 'Mint',Path(path).stem[:-1]
    return None
for name,rec in source.items():
    key=find(name)
    if not key:continue
    assets[key]['stages'].update(rec['stages'])
    assets[key]['images'].add(name)
for n,m in enumerate(game):
    for path in m.values():
        if not isinstance(path,str):continue
        key=find(path)
        if key:assets[key]['runtime'].add(n)
def link(key,name):
    page='https://polyhaven.com/a/' if key=='Poly Haven' else 'https://mint.gg/free-3d-models/'
    return page+name
doc=['# 《潜行》视觉素材出处','','以下清单由成片工程的打包纹理和实机贴图数组生成。每行对应一个来源，点击名称可回到供方页面。素材许可仅涉及该行的基础文件。故事设定、片名和原项目来客另有各自来源。','','- [Poly Haven 的许可说明](https://polyhaven.com/license)涵盖这里使用的扫描材质、自然物体、日用器具和天光。原始文件按供方清单校验。','- Mint 的中世纪服饰与人物原型来自各自标注 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 的下载页。入镜后重排动作、改染织物、调整队列及行走速度。','- 水晶使用的 square.exr 在本项目的转移门广场内采集。云体、街道构图、塔身、摄影机和灯光由项目生成。角色与地理参考另见[取景依据](../../../../docs/浮游城/考据与取景.md)。','- 可逐项核对[纹理指纹](表面与日照/原始数据/纹理指纹.json)、[外部素材索引](表面与日照/原始数据/素材索引.json)和[乐器采样记录](音乐/声音来源.json)。']
out=[]
for supplier in ['Mint','Poly Haven']:
    keys=sorted(k for k in assets if k[0]==supplier)
    doc.extend(['',f'## {supplier}　{len(keys)} 项','','| 原始素材 | 出现场景 | Blender 纹理数 | Godot 层号 |','| --- | --- | ---: | --- |'])
    for k in keys:
        item=assets[k];url=link(*k)
        stages='、'.join(CHAPTERS[g].split(' ')[1] for g in CHAPTERS if g in item['stages']) or '仅游戏'
        runtime='、'.join(map(str,sorted(item['runtime']))) or '—'
        doc.append(f'| [{k[1]}]({url}) | {stages} | {len(item["images"])} | {runtime} |')
        path=R/'sources/extras'/(k[1]+'.glb') if supplier=='Mint' else R/'sources'/k[1]/'files.json'
        row={'provider':supplier,'id':k[1],'page':url,'images':sorted(item['images']),'layers':sorted(item['runtime'])}
        if path.is_file():row['manifest_or_glb_sha256']=sha(path)
        out.append(row)
put(folder/'素材索引.json',out)
(F/'制作记录/视觉素材出处.md').write_text('\n'.join(doc)+'\n',encoding='utf-8')
print(len(out),'assets',sum(len(s['images']) for s in out),'images referenced')

