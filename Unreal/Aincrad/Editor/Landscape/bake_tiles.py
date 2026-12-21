"""Pack the project's CC0 PBR maps into GPU pages with a wrapped gutter."""
from pathlib import Path
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parent
maps=root.parents[1]/'Art/Surfaces'
order=['cobblestone_floor_08','sandstone_blocks_05','rusty_metal_02','rock_pitted_mossy',
       'aerial_grass_rock','medieval_wall_02','weathered_brown_planks','gravelly_sand']
for suffix,output in [('base','Stone'),('arm','Surface'),('normal','Relief')]:
    atlas=Image.new('RGB',(4096,2048))
    for i,key in enumerate(order):
        src=Image.open(maps/(key+'_'+suffix+'.jpg')).convert('RGB')
        pixels=np.array(src.resize((992,992),Image.Resampling.LANCZOS))
        if suffix=='normal':pixels[:,:,1]=255-pixels[:,:,1]  # GL -> Unreal
        pixels=np.pad(pixels,((16,16),(16,16),(0,0)),mode='wrap')
        atlas.paste(Image.fromarray(pixels),((i%4)*1024,(i//4)*1024))
    atlas.save(root/('T_'+output+'.png'),compress_level=2)
