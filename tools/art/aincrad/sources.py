"""Local CC0 cache for the film. The finished .blend embeds the maps it uses.
Run from repository root using Python 3.13. Only explicit catalog IDs are fetched.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from hashlib import md5
import json, subprocess,sys,os
root=Path(os.environ.get("AINCRAD_WORK","build/sky100"))/"sources"
root.mkdir(exist_ok=True,parents=True)
textures="""cobblestone_floor_08 medieval_blocks_02 medieval_blocks_03 medieval_wood rough_plaster_brick_04 roof_slates_02 clay_roof_tiles_02 monastery_stone_floor rusty_metal_02 weathered_brown_planks mossy_stone_wall old_stone_wall_02 grass_path_3 aerial_grass_rock grass_ground stony_dirt_path rock_pitted_mossy gravel_road jolcham_oak_bark_01 mossy_rock white_plaster_rough_01 dark_planks sandstone_blocks_05 medieval_wall_02 patterned_cobblestone_02 rough_linen poly_wool_herringbone forest_ground_04 leaf_scattered_gravel aerial_mud_1 aerial_ground_rock aerial_rocks_01 leafy_grass forest_leaves_02""".split()
hdris="qwantani_late_afternoon_puresky kloofendal_38d_partly_cloudy_puresky qwantani_dawn_puresky".split()
models="""wicker_basket_01 wine_barrel_01 wooden_crate_01 ceramic_vase_02 food_apple_01 jug_01 large_castle_door wooden_lantern_01 wooden_bucket_02 wooden_stool_01 wooden_ladder_02 fern_02 grass_medium_01 shrub_02 rock_moss_set_01 island_tree_01 tree_small_02 jacaranda_tree celandine_01 fir_sapling_medium pine_sapling_medium fir_tree_01 boulder_01 namaqualand_cliff_01 flower_gazania dandelion_01 wooden_barrels_01 wooden_crate_02 food_pomegranate_01 yellow_onion spinning_wheel_01 wooden_bowl_01 pocket_watch rock_face_02 rock_moss_set_02 dead_tree_trunk_02 namaqualand_stones_01 moss_01 tree_stump_01 island_tree_02 pine_roots pine_sapling_small tree_stump_02""".split()
def parts(url,path,size,digest):
    """Resume large scans in independent ranges. Mirror bytes are always checksum-verified."""
    folder=path.parent/(path.name+'.blocks')
    folder.mkdir(exist_ok=True)
    step=4*1024*1024
    def part(offset):
        dest=folder/str(offset)
        length=min(size-offset,step)
        if dest.exists() and dest.stat().st_size==length:return dest
        for i in range(4):
            c=subprocess.run(['curl','-fsSL','-A','Windward-Aincrad/1.0 (independent Blender study)','--max-time','240','--connect-timeout','15','-r',f'{offset}-{offset+length-1}','-o',str(dest),url])
            if c.returncode==0 and dest.stat().st_size==length:return dest
        raise ValueError(str(dest))
    import shutil,hashlib
    with ThreadPoolExecutor(max_workers=3) as pool:
        items=list(pool.map(part,range(0,size,step)))
    tmp=folder/'joined'
    with tmp.open('wb') as out:
        for p in items:
            with p.open('rb') as f:shutil.copyfileobj(f,out)
    with tmp.open('rb') as stream:
        if hashlib.file_digest(stream,'md5').hexdigest()!=digest:raise ValueError(str(path))
    tmp.replace(path)
    for p in items:p.unlink()
    folder.rmdir()
def download(url,path,digest=None,size=0):
    path.parent.mkdir(parents=True,exist_ok=True)
    def valid(f):
        if not f.exists():return False
        if digest:
            with f.open('rb') as stream:
                import hashlib
                return hashlib.file_digest(stream,'md5').hexdigest()==digest
        try:return bool(json.loads(f.read_bytes()))
        except ValueError:return False
    if valid(path):return
    if size>26000000:
        parts(url,path,size,digest)
        return
    tmp=path.with_suffix(path.suffix+'.part')
    for _ in range(3):
        c=subprocess.run(['curl','-fsSL','--compressed','-A','Windward-Aincrad/1.0 (independent Blender study)','--max-time','480','--connect-timeout','15','-o',str(tmp),url])
        if c.returncode==0 and valid(tmp):
            tmp.replace(path)
            return
    raise ValueError(str(path))
def fetch(key):
    try:
        folder=root/key
        index=folder/'files.json'
        download('https://api.polyhaven.com/files/'+key,index)
        j=json.loads(index.read_bytes())
        def get(meta,rel=''):
            dest=folder/(rel or meta['url'].split('/')[-1])
            assert dest.resolve().is_relative_to(folder.resolve()) and meta['url'].startswith('https://dl.polyhaven.org/')
            download(meta['url'],dest,meta['md5'],meta['size'])
            return dest
        if key in textures:
            for kind in ('Diffuse','nor_gl','Rough','Displacement'):
                if kind not in j:continue
                meta=j[kind]['2k']['jpg']
                get(meta,kind+'.jpg')
        elif key in hdris:
            get(j['hdri']['4k']['hdr'],'sky.hdr')
        else:
            info=j['gltf']['1k']['gltf']
            size=info['size']+sum(x['size'] for x in info['include'].values())
            print(key,round(size/1e6,1),'MB',flush=True)
            if size>125000000:return
            get(info)
            for sub,meta in info['include'].items():get(meta,sub)
            for name in j:
                if 'alpha' in name.lower() and '1k' in j[name]:
                    get(j[name]['1k']['png'],'cutout.png')
        print('Ready',key,flush=True)
    except Exception as exc:
        print('Missing',key,repr(exc),flush=True)
if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=6) as pool:
        list(pool.map(fetch,sys.argv[1:] or textures+hdris+models))
