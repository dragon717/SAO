"""Publish the measured production record. Run on the *chosen* plate and game sets.
All external names are relative to the package. No copy of an episode or film still is embedded.
"""
from pathlib import Path
from collections import Counter,defaultdict
import argparse,ast,csv,shlex,math,hashlib,json,os,re,shutil
import numpy as np
from calibrate import CAMERAS,export as lens_export
from cue_sheet import SHOTS
ROOT=Path(__file__).resolve().parents[3]
R=Path(os.environ.get('AINCRAD_WORK',ROOT/'build/sky100')).resolve()
F=ROOT/'制作/场景/艾恩葛朗特'
CHAPTERS={'entry':'01 接入','forum':'02 起始之城镇','prairie':'03 第一层旷野','tower':'04 百层外景'}
SHADER_NAMES=['基础','石木与金属','湿石','扫描模型','双面叶片','果实和洋葱','柳编','衣料与皮肤','地表','草茎','上层楼板','水面',
    '转移水晶','水洼','窗玻璃','旗纹','织物','秤盘黄铜','灯玻璃','石榴籽','陶釉','果皮白膜','叶脉','果蒂']
TOWER_NAMES=['常规','风化表面','深窗','红色琉璃','基座悬岩','窗灯','山脊草地','林冠']
def load(p):return json.loads(p.read_text(encoding='utf-8'))
def put(p,value,indent=2):
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_text(json.dumps(value,indent=indent,ensure_ascii=False,allow_nan=False)+'\n',encoding='utf-8')
def sha(p):
    with p.open('rb') as h:return hashlib.file_digest(h,'sha256').hexdigest()
def tidy(x):
    if isinstance(x,(list,tuple,np.ndarray)):return '  '.join(tidy(k) for k in x)
    if isinstance(x,(float,np.floating)):return str(round(x,7))
    if x is None:return ''
    return str(x)
def rows(path,header,records):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(header)
        for values in records:w.writerow(tidy(v) for v in values)
def lookup(material):
    attrs=material.get('properties',{})
    if 'source' in attrs:return attrs['source']+' '+str(attrs.get('primitive',0))
    return attrs.get('scan',attrs.get('costume',''))
def parse_flags(text):
    result={}
    seq=shlex.split(text);index=0
    while index<len(seq):
        k=seq[index].removeprefix('--')
        index+=1;vals=[]
        while index<len(seq) and not seq[index].startswith('--'):
            val=seq[index]
            try:val=int(val)
            except ValueError:
                try:val=float(val)
                except ValueError:pass
            vals.append(val);index+=1
        result[k]=(vals if len(vals)>1 else vals[0] if vals else True)
    return result
def physical_distance(t,camera):
    return t.get('focus_units',camera.get('focus_distance',0))*t.get('model_m_per_unit',1.)
def settings_log(args,document,folder,indices):
    shots={};cameras=[];table=[];live={};data={}
    sample_ranges={}
    for part in dict.fromkeys((args.streets,args.pasture)):
        for s in load(R/'press'/part/'recipes.json'):
            idx=s['shot']
            assert s['set']==CAMERAS[idx][0],(idx,s,CAMERAS[idx])
            shots[idx]=parse_flags(s['settings'])
            if 'high_sample_range' in s:sample_ranges[idx]=s['high_sample_range']
    sky=parse_flags((R/'press'/args.exterior/'args.txt').read_text(encoding='utf-8'))
    for i in (12,13,14):shots[i]=sky
    for x in load(args.authored/'entry_lens.json'):
        pos=np.array(x['matrix_world'])
        f=x['frame']
        cameras.append({'shot':x['shot'],'frame':f,'timeline_s':(f-1)/24,
             'model_m_per_unit':1.,'world_s':None,
             'blender_world':[pos[:3,3].tolist(),pos[:3,0].tolist(),pos[:3,1].tolist(),(-pos[:3,2]).tolist()],
             'focal_mm':x['focal_length_mm'],'focus_units':x['focus_distance'],
             'fstop':x['fstop'],'effective_fstop':x['fstop'],
             'shutter_s':x['shutter']/24,'scene_ev':x['exposure'],'print_ev':x['exposure']})
    source_file=folder/'原始数据/坐标换算.json'
    lens_export(CAMERAS,Path(__file__).with_name('views.json'),source_file)
    clock=load(source_file)
    assert len(clock)==1980
    for i,(lo,hi,stage,title) in enumerate(SHOTS,1):
        owner='entry' if i<=2 else stage
        ref=document[owner]
        unit={'name':title,'shot':i,'from':round(lo*24)+1,'to':round(hi*24),'range_s':[lo,hi],
              'stage':owner,'renderer':'Blender EEVEE' if i<=2 else 'Metal · floor' if i<12 else 'Metal · exterior',
              'frame_rate':24,'width':3840,'height':2160,'color':'AgX · Medium High Contrast / sRGB',
              'settings':dict(shots.get(i,{}))}
        if i in sample_ranges:
            unit['high_sample_range']=dict(zip(('first_frame','last_frame','samples','pose_steps','clean'),sample_ranges[i]))
        if i<=2:
            unit['settings']['shutter_source']='逐帧机位.csv'
            unit['settings']['saved_scene_eevee_samples']=ref['eevee']['taa_render_samples']
        else:
            preset=unit['settings']
            src=R/'optical'/CAMERAS[i][0]
            if i<12:
                meta=load(src/'scene.json')
                assert meta['start']==unit['from'] and meta['end']==unit['to']
                keys='sun radius sunlight sky rotation skylight soil maps materials lights triangles instances vertices'
                data[i]={k:meta[k] for k in keys.split()}
                # The camera renderer fills paint.tag.z just before loading a set.
                from follow import building_layers,MASONRY
                roles=building_layers(data[i]['materials'],i)
                if roles:
                    data[i]['paint_tag_z']=MASONRY
                    for index,group in roles.items():
                        data[i]['materials'][index]['params'][4][2]=group
                powers=np.load(src/'animation.npz')['lights'][1:-1]
                if meta['lights']:
                    # Actual energy and size, including animated market bounces.
                    data[i]['lamp_series']=[{'name':name,'matrix_at_first':powers[0,k].tolist(),
                          'energy_by_frame':powers[:,k,0,3].round(5).astype(float).tolist()} for k,name in enumerate(meta['lights'])]
                unit['key_to_sun']=meta['sun']
                unit['sky_gain']=meta['skylight']*preset.get('sky',.92)
                unit['density']=preset.get('density',.00116 if i>=8 else .00119)
                unit['shutter_fraction']=preset.get('shutter',meta['shutter'])
            else:
                if 'exterior' not in data:
                    geo=load(src/'geometry.json');light=load(src/'lights.json')
                    data['exterior']={k:v for k,v in geo.items() if k!='groups'}
                    data['exterior']['sun']=light['sun']
                    data['exterior']['clouds']=light['clouds']
                unit['key_to_sun']=data['exterior']['sun']
                unit['sky_gain']=preset.get('sky',.734)
                unit['density']=preset['control'][1]
                unit['shutter_fraction']=ref['scene']['motion_blur_shutter']
            for k in (t for t in clock if t['shot']==i):
                mm=18./math.tan(math.radians(k['hfov_deg'])*.5)
                radius=k['aperture_radius_authored']
                stop=mm*.0005/radius if radius>0 else 0.
                k.update(focal_mm=mm,fstop=stop,effective_fstop=stop/preset.get('fstop',1.),
                         shutter_s=unit['shutter_fraction']/24.,scene_ev=k['exposure_scene_ev'],
                         print_ev=k['exposure_scene_ev']+preset.get('exposure',.0))
                cameras.append(k)
        frames=[x for x in cameras if x['shot']==i]
        assert len(frames)==unit['to']-unit['from']+1
        for c in ('focal_mm','effective_fstop','scene_ev','print_ev','shutter_s'):
            unit[c]=[round(min(t[c] for t in frames),7),round(max(t[c] for t in frames),7)]
        live[i]=unit
        table.append([i,title,unit['from'],unit['to'],lo,hi,unit['renderer'],unit['focal_mm'],unit['effective_fstop'],
            [round(v*1000,4) for v in unit['shutter_s']],unit['print_ev'],unit.get('sky_gain'),unit.get('density'),
            unit['settings'].get('samples',''),unit['settings'].get('steps',''),unit['settings'].get('maps',''),
            unit['settings'].get('clean',''),unit['settings'].get('glare',''),sample_ranges.get(i)])
    assert [f['frame'] for f in cameras]==list(range(1,2161))
    put(folder/'原始数据/离线摄影参数.json',live)
    put(folder/'原始数据/离线着色与灯具.json',data)
    rows(folder/'镜头总表.csv',['镜号','场面','首帧','末帧','开始秒','结束秒（不含）','后端','焦距范围 mm','有效光圈范围 f',
        '曝光时长范围 ms','合成曝光 EV 范围','天空倍率','消光系数（每场景单位）','每像素采样','形变时片','纹理边长','去噪混合','镜内散射','高采样例外（首帧 末帧 样本 时片 去噪）'],table)
    rows(folder/'逐帧机位.csv',['帧','镜号','时间秒','米／场景单位','焦距 mm','原始光圈 f','有效光圈 f','焦平面场景单位','曝光时长 ms','原始 EV','输出 EV',
       'Blender 位置','Blender 右向','Blender 上向','Blender 视线','Godot 位置','Godot 右向','Godot 上向','Godot 背向','水平视场角°','垂直视场角°','实机时钟秒'],
       ([t['frame'],t['shot'],t['timeline_s'],t['model_m_per_unit'],t['focal_mm'],t['fstop'],t['effective_fstop'],t['focus_units'],
         1000*t['shutter_s'],t['scene_ev'],t['print_ev'],*t['blender_world'],
         *[t.get(k) for k in ('game_position','game_right','game_up','game_back','hfov_deg','vfov_deg','world_s')]] for t in cameras))
    materials=defaultdict(list)
    for i,node in data.items():
        owner='tower' if i=='exterior' else ('forum' if int(i)<8 else 'prairie')
        for m in node['materials']:
            if owner=='tower':tag=TOWER_NAMES[m['style']]
            else:tag=SHADER_NAMES[int(m['params'][3][0])]
            materials[(owner,m['name'])].append(tag)
    return cameras,live,materials

def lighting(doc,folder):
    out=[]
    for stage,info in doc.items():
        for l in info['lights']:
            position=l['position']
            x,y,z=position
            g=None if stage=='entry' or l['type']=='SUN' else [x,z,334.-y] if stage!='tower' else [x,z+23.,3300.-y]
            out.append([CHAPTERS[stage],l['name'],l['type'],info['snapshot_frame'],l['power'],l['power_unit'],l['color_linear'],position,
                        l.get('godot_to_sun'),g,l.get('angle_deg'),l.get('altitude_deg'),l.get('size',l.get('shadow_soft_size')),
                        l.get('size_y'),l.get('use_shadow'),sum(len(fc['points']) for fc in l['data_keys'])])
    rows(folder/'灯光.csv',['场景','名称','类型','快照帧','能量','Blender 单位','线性 RGB','Blender 位置','Godot 指向太阳的单位向量','Godot 位置',
                        '太阳角直径°','仰角°','宽或柔影半径','高','投影','灯具参数关键帧数'],out)
    return len(out)
def maps(doc,folder,layers,renderers):
    table=[];mappings=[];filenames={}
    for stage,info in doc.items():
        for image in info['images'].values():
            key=image['path']
            if key not in filenames:filenames[key]=dict(**image,stages=[])
            if stage not in filenames[key]['stages']:filenames[key]['stages'].append(stage)
        for m in info['materials']:
            p=m['properties']
            tag=lookup(m);layer=layers.get(tag)
            nodes=m['network'].get('nodes',[])
            textures=sorted({info['images'][n['image']]['path'] for n in nodes if n.get('image') in info['images']})
            props={'stage':stage,'name':m['name'],'slots':m['slot_count'],'source':tag or None,'layer':layer,
                   'albedo':p.get('base',m['display_rgba'][:3]),'roughness':p.get('rough'),'metallic':p.get('metallic'),
                   'normal':p.get('normal_strength'),'size':p.get('tiling'),'glow':p.get('glow'),
                   'types':sorted(set(renderers[stage,m['name']])),'maps':textures}
            mappings.append(props)
            table.append([CHAPTERS[stage],m['name'],m['slot_count'],tag,layer,props['types'],props['albedo'],
                p.get('metallic'),p.get('rough'),p.get('normal_strength'),p.get('tiling'),p.get('turn'),p.get('glow'),len(nodes),len(textures)])
    rows(folder/'表面材质.csv',['场景','材质名','使用槽数','源素材键','Godot 贴图层','离线着色类型','线性 RGB 系数或显示色','金属度',
        '粗糙度或贴图倍率','法线强度','水平垂直铺设尺度','UV 旋转 rad','发光系数','节点数','文件纹理数'],table)
    put(folder/'原始数据/材质对应表.json',mappings)
    put(folder/'原始数据/纹理指纹.json',filenames)
    return mappings
def snapshot(root,folder):
    stages={k:load(root/(k+'.json')) for k in CHAPTERS}
    for k,tag in CHAPTERS.items():put(folder/'原始数据'/('Blender '+tag+'.json'),stages[k],1)
    return stages
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--authored',type=Path,default=R/'records/stages-N')
    p.add_argument('--streets',default='UHD');p.add_argument('--pasture',default='UHD')
    p.add_argument('--exterior',default='high-G')
    p.add_argument('--dest',type=Path,default=R/'records/book')
    p.add_argument('--pc',default='crest-match-pc');p.add_argument('--mobile',default='crest-match-mobile')
    args=p.parse_args();folder=args.dest
    doc=snapshot(args.authored,folder)
    game=load(R/'game/layers.json')
    layers={m['key']:i for i,m in enumerate(game)}
    raw=folder/'原始数据'
    put(raw/'Godot 纹理图层.json',game)
    for name,group in [('Forward+',args.pc),('Mobile',args.mobile)]:
        sample=load(R/'game'/group/'observed.json')
        assert sample['texture_indices']==layers and len(sample['frames'])==sum(len(v) for _,v in CAMERAS.values())
        put(raw/f'Godot {name} 读数.json',sample)
    cams,shots,actual=settings_log(args,doc,folder,layers)
    patches=maps(doc,folder,layers,actual)
    lamps=lighting(doc,folder)
    shutil.copyfile(ROOT/'art/world/aincrad/film_look.tres',raw/'film_look.tres')
    ledger={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'art/world/aincrad').iterdir()) if p.is_file()}
    put(raw/'Godot 资源指纹.json',ledger)
    print(len(patches),'stage material entries,',lamps,'light fixtures,',len(shots),'setups,',len(cams),'measured camera frames,',len(layers),'runtime layers')

