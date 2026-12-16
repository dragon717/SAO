"""Preserve all camera-evaluated inputs needed by the native renderer.
This compact archive excludes timed frames, test outputs, compiled code and all raw reference material.
"""
from pathlib import Path
from collections import defaultdict
import json,os,hashlib,zipfile,shutil,time
from showbook import R,F,load,put,sha
from calibrate import CAMERAS
D=F/'制作记录/原生复拍'
A=Path(__file__).resolve().parent
def catalogue():
    members=defaultdict(set);paths={}
    def add(key,i,source=None):
        from_file=R/key if source is None else source
        assert from_file.is_file(),key
        assert Path(key).parts[0] in ['sources','optical','library']
        assert '..' not in Path(key).parts
        assert from_file==paths.get(key,from_file)
        members[key].add(i)
        paths[key]=from_file
    for shot in range(3,15):
        loc=CAMERAS[shot][0]
        base=R/'optical'/loc
        for f in sorted(base.iterdir()):
            if f.is_file() and f.suffix in ('.npz','.bin','.json'):
                add(f.relative_to(R).as_posix(),shot)
        if shot<12:
            data=load(base/'scene.json')
            for m in data['maps']:
                for k,f in m.items():
                    if k!='key' and f:add(f,shot)
        else:
            data=load(base/'geometry.json')
            for name in data['images']:
                for key in ('Diffuse.jpg','Rough.jpg','Displacement.jpg','nor_gl.jpg'):
                    f=f'sources/{name}/{key}'
                    if (R/f).exists():add(f,shot)
            for key in ('water.u8','billow.u8'):
                add('library/'+key,shot,R/'press/high-G'/key)
        add('sources/'+data['sky']+'/sky.hdr',shot)
    return paths,members
def cache():
    paths,members=catalogue()
    D.mkdir(parents=True,exist_ok=True)
    print(len(paths),sum(p.stat().st_size for p in paths.values()),'input bytes',flush=True)
    tmp=R/'assemblies/optical.tmp.zip'
    rows={}
    with zipfile.ZipFile(tmp,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=1,allowZip64=True) as z:
        for i,(key,p) in enumerate(sorted(paths.items())):
            binary=p.suffix in ('.jpg','.jpeg','.png','.hdr','.npz')
            rows[key]={'shots':sorted(members[key]),'bytes':p.stat().st_size,'sha256':sha(p)}
            z.write(p,key,compress_type=zipfile.ZIP_STORED if binary else zipfile.ZIP_DEFLATED)
            if not i%32:print(i,key,flush=True)
    with zipfile.ZipFile(tmp) as z:assert z.testzip() is None
    put(D/'原生数据索引.json',{'sha256':sha(tmp),'files':rows})
    tmp.replace(D/'原生数据.zip')
    print('ARCHIVE OK',len(paths),(D/'原生数据.zip').stat().st_size,flush=True)
def sources(recipe):
    D.mkdir(parents=True,exist_ok=True)
    pipeline=D/'native';pipeline.mkdir(exist_ok=True)
    for name in ['walk.m','walk.metal','follow.py','emulsion.py','exposure.m','exposure.metal','aerial.m','aerial.metal','transport.py','photography.py']:
        shutil.copyfile(A/name,pipeline/name)
    profile=load(R/'press'/recipe/'recipes.json')
    for row in profile:
        if 'high_sample_range' in row:
            original='streets-P' if row['shot']==5 else 'pasture-L'
            row['high_settings']=next(k['settings'] for k in load(R/'press'/original/'recipes.json') if k['shot']==row['shot'])
    put(D/'摄影预设.json',{'floor':profile,'outer':(R/'press/high-G/args.txt').read_text().strip()})
    shutil.copyfile(A/'retake.py',D/'retake.py')
if __name__=='__main__':
    import argparse
    ap=argparse.ArgumentParser()
    ap.add_argument('--sources')
    ap.add_argument('--archive',action='store_true')
    a=ap.parse_args()
    if a.archive:cache()
    if a.sources:sources(a.sources)
