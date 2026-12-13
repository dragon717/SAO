"""Index only curated film and original files. The portable player and GM
read the same manifests. JSON assignments are data, never evaluated as code.
"""
import json
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
ROOM=ROOT/"docs/原野对照"
SHOTS="docs/原野对照/"
CAST=["forest","masked","turnip","broom","ember","grove","dust"]
FOLDERS={"actor":"角色实机","cloud":"云海归一","blade":"剑招","coast":"海岸","coat":"毛发","orbit":"环绕","study":"游历","arts":"进阶术式"}
ACTOR="art/characters/field_swordsman.glb"
SETTINGS="art/direction/cues.json"
MAIN_SCENERY="art/world/windward-scenery.scn"
BASE_WATER=["shaders/water.gdshader","scripts/world/river.gd","shaders/stream_light.gdshaderinc"]
COAT=["art/characters/forest_guest.glb","art/characters/forest-coat.scn","shaders/pelage.gdshader",
      "shaders/fur_fire.gdshader","scripts/gameplay/fur_climate.gd","shaders/fibre_weights.gdshaderinc"]
BRUSH=["scripts/gameplay/blade_dance.gd","scripts/gameplay/avatar.gd","shaders/sigil/brush.gdshader",
       "shaders/sigil/imbue.gdshader",ACTOR,SETTINGS]
FIRE=["shaders/flame.gdshader","shaders/combustion.gdshaderinc","scripts/gameplay/spell_emission.gd","art/sound/hearth.wav"]


def manifest(name,variable):
    file=ROOM/name
    if not file.exists(): return []
    text=file.read_text(encoding="utf8").strip()
    lhs,sep,data=text.partition("=")
    if sep!="=" or lhs.strip()!="window."+variable:raise ValueError("分镜文件格式不正确")
    return json.loads(data.strip().rstrip(';'))


def valid_source(folder,relative):
    file=folder/relative
    if file.is_file() and not file.is_symlink() and folder.resolve() in file.resolve().parents:
        return file
    return None


def roles(movie):
    tag=movie["id"]
    group=movie["group"]
    if group=="cloud":
        return ["scripts/gameplay/sky_rite.gd","scripts/world/cloud_stage.gd","shaders/sky_rite/globe.gdshader",
                "shaders/sky_rite/mantle.gdshader","art/world/archipelago.png",ACTOR,SETTINGS,
                "scripts/world/tide_dragon.gd","art/sound/ink.wav","art/sound/cloudbreak.wav","art/sound/pearls.wav"]
    if group=="blade":
        if tag=="sword9":return ["scripts/meadow.gd","shaders/small_magic/seal.gdshader","scripts/world/structures.gd","art/sound/edge.wav","art/sound/fault.wav"]
        if tag=="sword1":return [ACTOR,"scripts/gameplay/avatar.gd","shaders/sigil/brush.gdshader","art/sound/sweep.wav"]
        extra={"sword5":["shaders/sigil/rift.gdshader","art/sound/fault.wav"]+FIRE,
               "sword6":FIRE,"sword7":BASE_WATER+["art/sound/plunge.wav"],"sword8":BASE_WATER+["art/sound/rime.wav"]}
        return BRUSH+extra.get(tag,["art/sound/sweep.wav","art/sound/edge.wav"])
    if tag=="train":return ["scripts/world/coast/coast.gd","scripts/world/coast/route.gd","scripts/world/coast/local_train.gd",
           "shaders/coast/sea.gdshader","shaders/coast/linen.gdshader","art/sound/wheels.wav","art/sound/joint.wav","art/sound/glass.wav"]
    if tag=="reef":return ["scripts/world/coast/understory.gd","scripts/world/coast/ribbon_bed.gd","shaders/coast/kelp.gdshader",
                           "shaders/coast/canopy_water.gdshader","art/sound/undertow.wav"]
    if tag=="meadow":return BASE_WATER+["shaders/liquid_field.gdshaderinc","shaders/liquid_canvas.gdshader",
                           "scripts/ui/glass_layer.gd","art/music/ford.mp3","art/music/brook.wav"]
    if group=="coat": return COAT
    if group=="orbit":
        i=int(tag[5:])
        if i<3:return [MAIN_SCENERY,"scripts/world/landscape.gd","shaders/meadow.gdshader","art/world/elm.png","art/world/wind-fir.png"]+BASE_WATER
        if i<5:return [ACTOR,"scripts/gameplay/humanoid.gd","shaders/face.gdshader","shaders/wardrobe.gdshader","art/characters/face_shadow.png"]
        if i==5:return COAT
        return ["art/characters/"+CAST[i-5]+"_guest.glb","scripts/world/visitors.gd","shaders/guests.gdshader"]
    return movie.get("assets",[])


def reels():
    rows={}
    for item in manifest("reels.js","REELS"):
        file=valid_source(ROOM,item['file'])
        if not file or file.suffix not in ('.mp4','.webm'):continue
        rows[item['id']]=dict(item,path=file.relative_to(ROOT).as_posix(),roles=roles(item))
    for i,item in enumerate(manifest('原片.js','TAKES')):
        name=item['name']
        if Path(name).name!=name or Path(name).suffix.lower() not in ('.mp4','.webm'):continue
        file=valid_source(ROOT/'参考',name)
        if not file:continue
        base=dict(path=file.relative_to(ROOT).as_posix(),group="source",fps=item['fps'],original=True,roles=[],poster='')
        key='source%d'%i
        rows[key]=dict(base,id=key,name=item['title'],start=0,seconds=item['duration'],cat='原片')
        for j,(cat,t0,t1,name,comment) in enumerate(item['src']):
            clip=key+'-'+str(j)
            rows[clip]=dict(base,id=clip,name=name,cat=cat,start=t0,seconds=t1-t0,detail=comment)
    return rows


def beats(row):
    tag=row["id"]
    if row.get("segments"):
        marks=row["segments"]
    elif tag.startswith("power"):
        marks=[("蓄势",0),("落笔",.8),("抽声",2.304-{"power30":.29,"power65":.63}.get(tag,.977)),("清云",2.31),("水珠",3.6),("成龙",5.44)]
    elif tag in ("ritual","early"):marks=[("聚露",.83),("乘风",2.84),("穿云",4.93),("云顶",7.43),("落笔",10.64),("清云",12.17),("成龙",15.82),("落雨",19.14)]
    elif tag=="swords":marks=[(name,i*4) for i,name in enumerate(("挥剑","流金回旋","穿星","天幕坠光","赤月震地","绯弧","月潮","霜华","雷闪"))]
    elif tag.startswith("sword"):
        n=int(tag[5:])-1
        t=[.65,.98,1.31,1.73,1.50,1.34,.95,1.83,1.35][n]
        marks=[("起势",.41),("出招",t),("收势",min(3.61,t+1.42))]
        if n==4:marks.insert(2,("地裂回响",2.21))
    elif row.get('orbit'):marks=[('%d°'%a,a/60) for a in range(0,360,60)]
    elif tag=="train":marks=[("站台",0),("入座",1.85),("车头",5.41),("过桥",10.06),("夕照",19.6),("车窗",24.1)]
    elif tag=="coat":marks=[("抚摸",0),("燃毛",6.8),("结冰",12.8),("风碎",18.86),("恢复",22.8)]
    elif tag=="meadow":marks=[(k,j*6) for j,k in enumerate(('河流','来客','送春','玻璃','回溯'))]
    else:marks=[("起点",0),("中段",row["seconds"]*.5)]
    return [{"name":n,"frame":round(t*row['fps'])} for n,t in marks]


def media_asset(tag):
    return 'reel/'+tag


def bind_catalog(add_file,rows):
    records=reels()
    for key in sorted({k for row in records.values() for k in row['roles'] if k.endswith('.gd')}):
        file=valid_source(ROOT/'scripts',key[8:])
        if file:add_file(file,key,'script',source='Godot 运行时')
    for tag,row in records.items():
        original=row.get('original',False)
        key=media_asset(tag)
        links=[k for k in row['roles'] if k in rows]
        extra=dict(name=row['name'],screening=tag,related=links,clip_start=row["start"],
                   duration=row['seconds'],fps=row['fps'],family=row.get('cat') or FOLDERS[row['group']],
                   source='本机参考目录' if original else 'Godot 原野实录',
                   license='本地取材，不随游戏发布' if original else '内部验收，不随游戏发布',
                   path=row['path'],uses=links)
        if row.get('poster'):
            name=row['poster']
            pic=SHOTS+'fig/'+name+('' if name.endswith('.jpg') else '.png')
            if pic in rows:extra['poster']=pic
        add_file(ROOT/row['path'],key,'source' if original else 'film','参考原片' if original else '实机演出',**extra)
        for k in links: rows[k].setdefault("reels",[]).append(tag)
