"""UE commandlet. Dielectric surface shared by the two stereo views."""
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'People'))
from material_graph import *
import material_graph as graph_data
folder('/Game/Runtime/Magic')
bank=ed.load_asset('/Game/Runtime/T_WaterNoise')
if not bank: raise RuntimeError("Run Editor/Water/build.py first")
start('M_Facet',True)
settings(graph_data.mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
pins=dict(PosCm=node('WorldPosition'),Eye=node('CameraVectorWS'),FaceN=node('PixelNormalWS'),
          Ink=node('VertexColor'),ClockSec=node('ScalarParameter',parameter_name='ClockSec',default_value=0.),
          Shape=node('TextureCoordinate',coordinate_index=2),
          Weather=node('ScalarParameter',parameter_name='Weather',default_value=0.),
          Bank=node('TextureObject',texture=bank,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS))
rgba=custom((here/'facets.hlsl').read_text(),pins,4)
setout(wire(rgba,node('ComponentMask',r=True,g=True,b=True,a=False)),'EMISSIVE_COLOR')
opacity=wire(rgba,node('ComponentMask',r=False,g=False,b=False,a=True))
setout(mul(opacity,node('DepthFade',fade_distance_default=3.2)),'OPACITY')
done()
