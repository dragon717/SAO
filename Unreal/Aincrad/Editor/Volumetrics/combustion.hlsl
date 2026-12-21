// The box is only a raster bound. Integrate extinction and emission on a
// world-space ray in the simulated gas. XYZ are in the same metres as play.
float3 origin=float3(OriginXY,Extent.x);
float3 size=float3(Extent.y,Extent.y,Shape.x);
float3 p=(PosCm*.01-origin)/size;
float3 ray=normalize(-Eye/size);
float b=dot(p,ray);
if(Probe>2.5)return float4(abs(p),.95);
if(Probe>1.5)return float4(float3(abs(OriginXY.x*.07),abs(Extent.y/2.),abs(Shape.x/3.)),.92);
float h=b*b-dot(p,p)+1.21;
if(h<=0.)return float4(0,0,0,0);
// The local proxy is a closed box. Intersect the complete line so that
// a flipped proxy winding cannot turn an exit point into a zero-length ray.
float begin=-b-sqrt(h),end=-b+sqrt(h);
if(Probe>.5)return float4(saturate(float3(.54+dot(p,ray)*.29,.74,h)),.89);
if(end<=begin)return float4(0,0,0,0);
#if MOBILE_PROFILE
const int N=7;
#else
const int N=13;
#endif
float stepLength=(end-begin)/N;
float phase=clamp(Shape.y,0.,63.);
float frame=floor(phase),nextFrame=burst>.5?min(frame+1.,63.):fmod(frame+1.,64.);
float3 energy=0;
float left=1.;
bool dust=State.y>=7.;
float rotation=dust?State.y-8.:State.y;
float co=cos(rotation),si=sin(rotation);
[unroll] for(int k=0;k<N;k++){
    float3 r=p+ray*(begin+(k+.5)*stepLength);
    r.xy=float2(r.x*co-r.y*si,r.x*si+r.y*co);
    float support=saturate((1.2-dot(r,r))*3.6);
    float3 texel=saturate(r*.5+.5)*63.;
    float slice=floor(texel.z),upper=min(63.,slice+1.);
    float2 uv=(texel.xy+.5)/4096.;
    float2 lo=uv+float2(slice,frame)/64.,hi=uv+float2(upper,frame)/64.;
    float2 delta=float2(0,(nextFrame-frame)/64.);
    float4 a=Texture2DSampleLevel(Gas,GasSampler,lo,0);
    float4 c=Texture2DSampleLevel(Gas,GasSampler,hi,0);
#if MOBILE_PROFILE
    float4 data=lerp(a,c,frac(texel.z));
#else
    float4 a1=Texture2DSampleLevel(Gas,GasSampler,lo+delta,0);
    float4 c1=Texture2DSampleLevel(Gas,GasSampler,hi+delta,0);
    float4 data=lerp(lerp(a,c,frac(texel.z)),lerp(a1,c1,frac(texel.z)),frac(phase));
#endif
    // Negative gain designates secondary, cooling plumes with no fuel source.
    float fire=State.x<0.?0.:data.r,soot=data.g,heat=data.b*data.b;
    float absorb=.115*soot+.055*fire;
    float3 source=.31*fire*float3(1.23,.034+.5*heat,.004+.145*heat*heat);
    float3 smokeLight=lerp(float3(.055,.043,.035),float3(.194,.177,.151),data.a);
    if(dust)smokeLight=lerp(float3(.168,.124,.089),float3(.67,.524,.351),data.a);
    source+=smokeLight*soot*.115;
    float tr=exp(-absorb*support*stepLength*32.*abs(State.x));
    energy+=left*source*(1.-tr)/max(absorb,.00001);
    left*=tr;
}
float alpha=saturate(1.-left);
if(alpha<.004)return float4(0,0,0,0);
return float4(energy/max(.005,alpha),alpha);
