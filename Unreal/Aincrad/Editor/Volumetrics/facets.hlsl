// Draw separate surfaces in the same depth-tested translucent section.
// Never sample scene colour here. The Vision Pro lens pass owns refraction.
const float3 p=PosCm*.01;
float2 tex=p.xy+float2(.407,-.27)*p.z;
bool frozen=Shape.x<1.5;
bool thin=Shape.x>2.5;
bool vortex=Shape.x>3.5;
float t=frozen?0.:ClockSec;
float2 shift=float2(.018,-.026)*t;
float3 a=Texture2DSampleLevel(Bank,BankSampler,tex*.217+shift,0).rgb;
float3 b=Texture2DSampleLevel(Bank,BankSampler,tex.yx*.983+a.gb*.032-shift*2.,0).rgb;
float3 grain=Texture2DSampleLevel(Bank,BankSampler,tex*4.03+b.rg*.014-shift,0).rgb;
float3 n=normalize(FaceN);
if(dot(n,Eye)<0.) n=-n;
float3 slope=(a-.5)*.18+(b-.5)*.079+(grain-.5)*.029;
n=normalize(n+slope*(frozen?.62:1.5));
float3 mirror=reflect(-Eye,n);
float edge=pow(saturate(1.-dot(Eye,n)),3.6);
float light=saturate(dot(mirror,normalize(float3(-.44,-.62,.68))));
float sun=(pow(light,210.)*4.15+pow(light,24.)*.35)*(1.-.89*Weather);
float3 sky=lerp(float3(.47,.636,.77),float3(.097,.285,.546),sqrt(saturate(mirror.z)));
sky+=smoothstep(.49,.71,a.r*.73+b.r*.27)*.29;
float horizon=smoothstep(-.18,.16,mirror.z);
float3 env=lerp(float3(.021,.079,.067)+a.g*.083,sky,horizon)*(1.-.49*Weather);
float3 radiance;
float opacity;
if(vortex){
    float layer=saturate(p.z/16.7);
    float2 swirlUV=lerp(float2(p.x+p.y*.42,p.z)*.108,float2(p.x,p.y)*.034,layer*layer);
    float3 veil=Texture2DSampleLevel(Bank,BankSampler,swirlUV+float2(t*.089,-t*.071),0).rgb;
    float3 wisp=Texture2DSampleLevel(Bank,BankSampler,swirlUV*2.96+.22*veil.rb+float2(t*.24,-t*.12),0).rgb;
    float spin=saturate(.24+.34*veil.g+.7*(wisp.b-.38)+.39*(a.g-.5));
    float mass=smoothstep(.09,.86,.49*veil.r+.32*wisp.g+.19*grain.g-.17*layer*layer);
    float dust=1.-smoothstep(.1,4.3,p.z);
    float3 vapour=lerp(float3(.061,.089,.127),float3(.57,.64,.72),spin*spin);
    radiance=lerp(vapour,float3(.31,.224,.151),dust*.63)*(.94+.4*Shape.y);
    opacity=saturate((.52+.47*mass-.26*layer+.24*edge)*smoothstep(.05,.38,mass));
    return float4(radiance,opacity);
}
if(frozen){
    float cloud=smoothstep(.31,.78,.46*a.g+.3*b.g+.24*grain.r);
    float cracks=1.-smoothstep(.0,.018,abs(a.b*.42+b.r*.54+grain.g*.04-.512));
    float shelf=saturate((.58-p.z)*1.43);
    float3 deep=lerp(float3(.023,.119,.163),float3(.236,.48,.58),saturate(Ink.g+.23*cloud));
    float3 transmission=lerp(deep,float3(.64,.756,.82),cloud*.46+cracks*.32+shelf*.11);
    radiance=lerp(transmission,env,.153+.54*edge)+sky*edge*.5+sun+.23*cracks;
    opacity=clamp(.414+cloud*.20+edge*.27+cracks*.13, .22,.94);
}else{
    float3 core=lerp(float3(.031,.147,.159),float3(.346,.546,.64),horizon);
    float reflection=thin?.46:.37;
    float sparkle=smoothstep(.62,.84,b.g*.56+grain.b*.44);
    radiance=lerp(core,env,reflection+.46*edge)+sun+sparkle*edge*.66;
    if(!thin)radiance+=float3(.46,.55,.61)*edge+.29*Ink;
    if(thin){
        float depth=smoothstep(.16,.66,Shape.y);
        radiance=lerp(float3(.027,.036,.033),env,.08+.42*depth+.48*edge)+sun;
        opacity=.32+.18*depth+.25*edge+.084*sparkle;
    }else opacity=.23+.39*edge+.18*sparkle+.16*Ink.g;
}
return float4(radiance,saturate(opacity));
