from pathlib import Path
import sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'People'))
from material_graph import *
import material_graph as m
folder('/Game/Runtime/Landscape')
start('M_Day',True)
settings(m.mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,is_sky=True)
bank=ed.load_asset('/Game/Runtime/T_StormBank')
if not bank:raise RuntimeError('Generate the weather bank first')
mix=custom((here/'daylight.hlsl').read_text(),
    dict(Eye=node('CameraVectorWS'),Bank=node('TextureObject',texture=bank,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS),
         LocalEye=node('VectorParameter',parameter_name='LocalEye'),
         Weather=node('VectorParameter',parameter_name='Weather'),
         PhaseSec=node('ScalarParameter',parameter_name='PhaseSec',default_value=0),
         TimeSec=node('ScalarParameter',parameter_name='TimeSec',default_value=0)))
setout(mix,'EMISSIVE_COLOR')
done()
