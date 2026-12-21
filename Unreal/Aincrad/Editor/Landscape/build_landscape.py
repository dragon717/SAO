from pathlib import Path
import sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'People'))
from material_graph import *
folder('/Game/Runtime/Landscape')
def tex(name,kind):
    return texture(here/('T_'+name+'.png'),'T_'+name,kind)
def page(name,kind):
    return node('TextureObject',texture=tex(name,kind),
        sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+('COLOR' if kind=='color' else 'MASKS')))
start('M_Land',True)
coord=node('TextureCoordinate',coordinate_index=0)
idx=uv1(0)
base=node('VertexColor')
def read_page(name,kind):
    return custom("""
float j=clamp(round(Value)-1.,0.,7.);
float2 cell=float2(fmod(j,4.),floor(j*.25));
float2 p=(cell+(frac(UV)*.96875+.015625))*float2(.25,.5);
float lod=clamp(log2(max(1.,max(length(ddx(UV)),length(ddy(UV)))*992.)),0.,5.);
return Texture2DSampleLevel(Bank,BankSampler,p,lod).rgb;
""",dict(Bank=page(name,kind),UV=coord,Value=idx))
tiles=read_page('Stone','color');relief=read_page('Relief','mask');arm=read_page('Surface','mask')
tint=custom("""
if(K<.5)return Ink;
float3 tint=lerp(1.,clamp(Ink*2.32,.42,1.52),.55);
if(abs(K-5.)<.25)tint=float3(.53,1.02,.73);
if(abs(K-7.)<.25)tint=float3(1.07,.915,.82);
float3 albedo=texel*tint*(.66+.46*ARM.x);
float blend=abs(K-3.)<.25?.53:abs(K-2.)<.25?.82:.91;
return lerp(Ink,albedo,blend);
""",dict(K=idx,Ink=base,texel=tiles,ARM=arm))
setout(tint,'BASE_COLOR')
setout(custom('return normalize(lerp(float3(0,0,1),detail*2.-1.,Key<.5?0.:.72));',dict(detail=relief,Key=idx)),'NORMAL')
setout(custom('return K<.5?saturate(R):clamp(A.g*.76+.14,.29,.94);',dict(K=idx,R=uv1(1),A=arm),1),'ROUGHNESS')
setout(custom('return abs(K-3.)<.3?.62:0.;',dict(K=idx),1),'METALLIC')
setout(mul(base,mul((base,'A'),3.46)),'EMISSIVE_COLOR')
done()
start('M_Grove',True)
settings(__import__('material_graph').mat,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.35)
leaves=tex('Grove','color')
try:
    settings(leaves,do_scale_mips_for_alpha_coverage=True,alpha_coverage_thresholds=u.Vector4(0,0,0,.35))
    save(leaves)
except Exception as err:u.log_warning('Grove alpha coverage '+str(err))
leaf=sampler(leaves)
pig=mul(leaf,node('VertexColor'))
setout(pig,'BASE_COLOR');setout((leaf,'A'),'OPACITY_MASK');setout(.86,'ROUGHNESS')
setout(mul(pig,.116),'EMISSIVE_COLOR');setout(.17,'SPECULAR')
done()
