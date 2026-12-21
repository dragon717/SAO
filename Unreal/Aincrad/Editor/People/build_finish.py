from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from material_graph import *
folder('/Game/Runtime/People')
for who in ['Ren','Ada','Ren_Hands','Ada_Hands']:
    base=texture(root/'Design/MetaHuman/Forge'/(who+'_Basecolor.png'),'T_'+who+'_Skin')
    nrm=texture(root/'Design/MetaHuman/Forge'/(who+'_Normal.png'),'T_'+who+'_Dermis','normal')
    start('M_'+who)
    unlit=sampler(base);detail=sampler(nrm,'NORMAL')
    albedo=mul(unlit,node('VertexColor'))
    # Match the measured sRGB midtones of face and hand maps in linear space.
    if who=='Ren_Hands':
        albedo=custom('return saturate(Skin*float3(1.83,1.10,.68));',dict(Skin=albedo))
    if who=='Ada_Hands':
        albedo=custom('return saturate(Skin*float3(.54,.184,.114));',dict(Skin=albedo))
    setout(albedo,'BASE_COLOR');setout(detail,'NORMAL')
    setout(.48,'ROUGHNESS');setout(.31,'SPECULAR')
    setout(mul(albedo,.064),'EMISSIVE_COLOR')
    done()

start('M_Cloth',True)
fiber=custom("""float weave=0.5+0.5*sin(UV.x*3100.+sin(UV.y*119.))*cos(UV.y*2540.);
float band=0.5+0.5*sin(UV.y*228.+sin(UV.x*190.))*sin(UV.x*168.);
float fade=saturate(1.-length(fwidth(UV))*195.);
return Dye*(1.+(1.-Metal)*((weave-.5)*.32*fade+(band-.5)*.15));""",
    dict(UV=node('TextureCoordinate'),Dye=node('VertexColor'),Metal=uv1(1)))
setout(fiber,'BASE_COLOR');setout(uv1(0),'ROUGHNESS');setout(uv1(1),'METALLIC')
setout(mul(fiber,.035),'EMISSIVE_COLOR');done()

import material_graph as groom_graph
start('M_Groom',True)
settings(groom_graph.mat,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.5)
groomUV=node('TextureCoordinate')
groomTint=node('VertexColor')
groomMask=custom("""
float x=UV.x;
if(x>.32 && x<.56){
    float s=(x-.375)*8.;
    float cut=.027+.012*sin(s*313.)+.015*sin(s*1287.)+.012*sin(s*4219.);
    float temple=smoothstep(.15,.235,abs(s-.5));
    return step(cut*lerp(.67,0.,temple),UV.y);
}
if(x>.09 && x<.28){
    float s=(x-.125)*8.;
    float phase=s*89.+sin(UV.y*86.+s*14.)*.52;
    float coverage=.67+.22*sin(phase*1.67)+.11*cos(phase*2.31);
    return step(abs(2.*s-1.),coverage);
}
return 1.;""",dict(UV=groomUV),1)
groomColor=custom("""
float s=(UV.x-.125)*8.;
float phase=s*89.+sin(UV.y*86.+s*14.)*.52;
float visible=saturate(1.-.19*fwidth(phase));
float strands=(sin(phase)*.26+sin(phase*1.61)*.15+cos(phase*2.13)*.09)*visible;
float broad=sin(phase*.301)*.095*saturate(1.-.05*fwidth(phase));
if(UV.x>.56 && UV.x<.79) return Tint*.82;
if(UV.x>.09 && UV.x<.28) return Tint*(.94+strands+broad);
return Tint*.94;""",dict(UV=groomUV,Tint=groomTint))
browRough=custom("return (UV.x>.56 && UV.x<.79) ? .90 : .735;",dict(UV=groomUV),1)
browSpec=custom("return (UV.x>.56 && UV.x<.79) ? .032 : .142;",dict(UV=groomUV),1)
setout(groomMask,'OPACITY_MASK')
setout(groomColor,'BASE_COLOR')
setout(browRough,'ROUGHNESS')
setout(browSpec,'SPECULAR')
setout(0.,'METALLIC')
done()

start('M_Cornea')
pigment=custom('return Iris*lerp(.89,.50,smoothstep(.2,.51,Iris.g));',dict(Iris=node('VertexColor')))
setout(pigment,'BASE_COLOR');setout(uv1(0),'ROUGHNESS');setout(.48,'SPECULAR')
setout(mul(pigment,.009),'EMISSIVE_COLOR');done()
