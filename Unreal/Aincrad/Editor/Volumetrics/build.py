from pathlib import Path
import sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'People'))
from material_graph import *
import material_graph as surface
folder('/Game/Runtime/Magic')
for asset,src,impulse in [('M_Ember','T_Gas',0),('M_Eruption','T_Expansion',1)]:
    name=here/(src+'.png')
    assert name.stat().st_size>10000
    start(asset)
    settings(surface.mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    grid=texture(name,src,'mask')
    settings(grid,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,never_stream=True,
             address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,
             filter=u.TextureFilter.TF_BILINEAR, max_texture_size=4096)
    save(grid)
    pins=dict(PosCm=node('WorldPosition'),Eye=node('CameraVectorWS'),
        OriginXY=node('TextureCoordinate',coordinate_index=0),Extent=node('TextureCoordinate',coordinate_index=1),
        Shape=node('TextureCoordinate',coordinate_index=2),State=node('TextureCoordinate',coordinate_index=3),
        Probe=node('ScalarParameter',parameter_name='GasProbe',default_value=0.),
        Gas=node('TextureObject',texture=grid,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS),burst=float(impulse))
    rgba=custom((here/'combustion.hlsl').read_text(),pins,4)
    setout(wire(rgba,node('ComponentMask',r=True,g=True,b=True,a=False)),'EMISSIVE_COLOR')
    opacity=wire(rgba,node('ComponentMask',r=False,g=False,b=False,a=True))
    setout(mul(opacity,node('DepthFade',fade_distance_default=15.)),'OPACITY')
    done()
