#include <metal_stdlib>
using namespace metal;
constant float3 origin=float3(-480.,-480.,-105.);
constant float3 sizeWS=float3(960.,960.,250.);
constexpr sampler linearClamp(coord::normalized,address::clamp_to_zero,filter::linear);
constexpr sampler repeatNoise(coord::normalized,address::repeat,filter::linear);
float phaseHG(float mu,float g) {
    float d=1.f+g*g-2.f*g*mu;
    return (1.f-g*g)/(d*sqrt(d));
}
float hash21(float2 p) {
    float3 v=fract(float3(p.xyx)*.1031f);
    v+=dot(v,v.yzx+33.33f);
    return fract((v.x+v.y)*v.z);
}
// Occlusion of the low sun by the tapered mass and the keel. Screen coverage uses the actual Z pass.
float masonry(float3 p,float3 sun) {
    float t=max(0.f,-dot(p.xy,sun.xy)/dot(sun.xy,sun.xy));
    float3 q=p+t*sun;
    float r=clamp(min(50.f+.98f*q.z,50.f-.37f*q.z),.01f,50.f);
    float d=length(q.xy)-r;
    return 1.f-.83f*(1.f-smoothstep(-4.f,2.7f+t*.026f,d))*smoothstep(-48.f,-27.f,q.z)*(1.f-smoothstep(99.f,112.f,q.z));
}
// The lower terraces leave a sheltered lee in the crosswind. A drier, warmer core
// breaks up the incoming inversion layer; both the shadow map and camera use this field.
float waterContent(float3 world) {
    float x=world.x-.229f*(world.z+35.f)+.071f*(world.y+37.f);
    float axis=x+2.71f*sin(world.y*.046f)+1.76f*cos(.111f*world.z)-4.53f;
    float lateral=1.f-smoothstep(5.1f,36.f,abs(axis));
    float down=1.f-smoothstep(-21.f,4.1f,world.z+.21f*x);
    float cover=smoothstep(-132.f,-78.f,world.y)*(1.f-smoothstep(-21.f,15.f,world.y));
    return 1.f-.921f*down*cover*lateral;
}
float4 contact(texture3d<float,access::sample> irradiance,float3 p) {
    float3 uv=(p-float3(-160,-160,-81))/float3(320,320,220);
    return irradiance.sample(linearClamp,uv);
}
kernel void illuminate(texture3d<float,access::sample> atlas [[texture(0)]],
                       texture3d<float,access::sample> walls [[texture(2)]],
                       texture3d<float,access::write> lit [[texture(1)]],
                       constant float4 &solar [[buffer(0)]],
                       constant uint &startZ [[buffer(1)]],
                       uint3 pos [[thread_position_in_grid]]) {
    pos.z+=startZ;
    float3 uv=(float3(pos)+.5f)/float3(768,768,200);
    float density=atlas.sample(linearClamp,uv).x*waterContent(origin+uv*sizeWS);
    if(density<.0002f){lit.write(float4(0,1,1,1),pos);return;}
    float3 sun=normalize(solar.xyz), p=origin+uv*sizeWS;
    float tau=0.f,above=0.f;
    float l=.78f;
    float t=.43f;
    for(int i=0;i<22;i++){
        float d=atlas.sample(linearClamp,uv+sun*t/sizeWS).r*waterContent(p+sun*t);
        tau+=min(l,6.4f)*max(d-.051f,0.f);
        if(i%2==0)above+=2.0f*min(l,7.f)*atlas.sample(linearClamp,uv+float3(0,0,t/sizeWS.z)).r;
        t+=l;l*=1.149f;
    }
    // A custom irradiance volume is sampled at the actual moving particle in march().
    float body=walls.get_width()>1u?1.f:masonry(p,sun);
    float direct=exp2(-tau*.361f)*body;
    float indirect=exp2(-tau*.064f)*(.55f+.45f*body);
    float sky=exp2(-above*.131f);
    lit.write(float4(density,direct,indirect,sky),pos);
}
struct Setup {
    float4 eye, right, up, look;
    float4 sun, resolution, controls, grade;
};
float3 sky(float3 d,float3 sun,float altitude) {
    float u=saturate(dot(d,sun));
    float h=clamp(d.z+altitude*.000473f,-1.f,1.f);
    float k=pow(1.f-clamp(abs(h),0.f,1.f),4.2f);
    float3 zenith=mix(float3(.032,.123,.266),float3(.026,.079,.223),saturate(altitude*.0042f));
    float3 horizon=mix(float3(.391,.606,.789),float3(1.76,1.053,.549),u*u*u);
    float3 sky=mix(zenith,horizon,k);
    if(h<0.f)sky=mix(sky,float3(.144,.26,.36),smoothstep(0.f,.41f,-h));
    sky+=float3(.855,.658,.387)*(.125f*pow(u,6.2f)+.591f*pow(u,54.f)+1.39f*pow(u,284.f));
    // The solar photosphere has an angular diameter of about 0.53 degrees.
    // A lower energy forward lobe accounts for the aureole in humid air.
    float circle=smoothstep(.9999858f,.9999928f,u);
    float rings=5.9f*pow(u,2714.f)+3.1f*pow(u,11410.f);
    sky+=float3(1.f,.872f,.629f)*(circle*653.f+rings);
    return sky;
}
float3 integrateAir(float3 radiance,float3 haze,float z0,float z1,float distance,float extinction){
    float densityRatio=exp(-.0098f*clamp((z0+z1)*.5f,-63.f,167.f));
    float column=distance*mix(1.f,densityRatio,.816f)*extinction;
    float3 trans=exp(-float3(.76,.987,1.331)*column);
    return radiance*trans+haze*(1.f-trans);
}
float erosion(texture3d<float,access::sample> tex, float3 p, float distance) {
    float4 e=tex.sample(repeatNoise,p*.069f);
    float4 f=tex.sample(repeatNoise,p*.218f+e.bgr*.247f);
    float s=dot(abs(e.xyz-.5f),float3(.73,.31,.46))+.62f*(f.x-.49f);
    if(distance<475.f)s+=.19f*(tex.sample(repeatNoise,p*.762f).y-.5f);
    return s;
}
float3 airVelocity(float3 p) {
    // Shear aloft, convective lift close to the sunny flank; eddies are advected in object space.
    float level=smoothstep(-60.f,59.f,p.z);
    float strength=.33f+.67f*smoothstep(5.f,112.f,length(p.xy));
    return float3(-.097f+.187f*level+.053f*sin(p.y*.057f+p.z*.028f),
                  -.071f+.132f*level+.027f*cos(p.x*.061f-p.z*.119f),
                  .032f*sin(p.y*.082f-p.x*.043f)+.017f*cos(p.y*.031f+p.z*.096f))*strength;
}
kernel void march(texture3d<float,access::sample> volume [[texture(0)]],
                  texture3d<float,access::sample> walls [[texture(2)]],
                  texture3d<float,access::sample> noise [[texture(1)]],
                  device const float4 *plate [[buffer(0)]],
                  device const float *depth [[buffer(1)]],
                  device float4 *dst [[buffer(2)]],
                  constant Setup &k [[buffer(3)]],
                  constant uint &row [[buffer(4)]],
                  uint2 gid [[thread_position_in_grid]]) {
    gid.y+=row;
    uint idx=gid.y*uint(k.resolution.x)+gid.x;
    float2 ndc=(2.f*(float2(gid)+.5f)-k.resolution.xy)/k.resolution.x;
    float3 ro=k.eye.xyz;
    float3 rd=normalize(k.look.xyz+(ndc.x*k.right.xyz-ndc.y*k.up.xyz)*k.eye.w);
    float3 sun=normalize(k.sun.xyz);
    float4 pixel=plate[idx];float alpha=clamp(pixel.a,0.f,1.f);
    float dz=depth[idx];
    float tObj=alpha>.001f && dz>0.f && dz<2000.f ? dz/max(.1f,dot(rd,k.look.xyz)) : max(1.f,dot(-ro+float3(0,0,38),rd));
    float mu=clamp(dot(rd,sun),-.9999999f,.9999999f);
    float altitude=ro.z;
    float3 skyLight=sky(rd,sun,altitude);
    float3 azimuth=mix(float3(.318,.514,.779),float3(1.31,.952,.671),pow(max(0.f,mu),3.6f));
    float3 shade=azimuth*.487f;
    float ext=k.controls.y;
    float3 hitPoint=ro+tObj*rd;
    float3 objectRGB=pixel.xyz*k.grade.x;
    float depthFactor=1.f;
    float3 surfaceHaze=shade;
    bool traced=walls.get_width()>1u;
    if(alpha>.001f) {
        float3 wind=float3(.183f,.037f,.012f)*(k.resolution.z-1621.f)/24.f;
        float distance=1.83f,stepCloud=2.51f,occlusion=0.f;
        // The actual cloud bank modulates the sun on the masonry. Sky fill remains after a shadow.
        for (int n=0;n<15;n++) {
            float3 pos=hitPoint+sun*distance-wind;
            float d=volume.sample(linearClamp,(pos-origin)/sizeWS).x;
            occlusion+=min(stepCloud,12.f)*max(.0f,d-.063f);
            distance+=stepCloud;
            stepCloud*=1.217f;
        }
        float low=1.f-smoothstep(-29.f,56.f,hitPoint.z);
        float shadeLevel=exp2(-occlusion*.352f);
        float diffuse=.53f+.47f*shadeLevel;
        objectRGB*=mix(float3(.87f,.962f,1.06f),float3(1.018f,.991f,.973f),shadeLevel)*diffuse;
        objectRGB+=low*alpha*float3(.004,.007,.012)*(1.f-shadeLevel);
        // A wet layer lives around the cliff base, softening the distant side of the structure.
        if(traced){
            float4 nextRock=contact(walls,hitPoint-rd*2.16f);
            float re=.351f*nextRock.b*low;
            objectRGB*=1.f-.221f*nextRock.g;
            surfaceHaze*=1.f+.66f*re-.215f*nextRock.r;
        }
        float gleam=1.f-smoothstep(11.f,32.f,length(hitPoint.xy)+abs(hitPoint.z+28.f)*.63f);
        depthFactor=1.f+.33f*low+gleam*.28f;
        if(traced) {
            // Sum the mist and the shadowed volume in front of each solid. The density hangs
            // heavily below the terraces. Sunlit side air is warmer than air in the wake.
            float thickness=.0f,open=.0f,local=.0f;
            constexpr int intervals=24;
            float stride=min(141.f,tObj)/float(intervals);
            for(int u=0;u<intervals;u++){
                float3 probe=hitPoint-rd*((float(u)+.5f)*stride);
                float4 screen=contact(walls,probe);
                float altitude=exp(-.00073441f*(probe.z+6.5f)*(probe.z+6.5f));
                float4 moist=noise.sample(repeatNoise,probe*.0051f+float3(.0,.0,k.resolution.z*.0000143f));
                float d=(.147f+altitude*.643f+screen.b*.61f)*(.731f+moist.r*.746f);
                thickness+=d;
                open+=d*(1.f-.72f*screen.r-.237f*screen.g);
                local+=d*screen.b;
            }
            float sunshine=open/max(.0001f,thickness);
            float airLength=thickness*stride;
            float tau=airLength*(.00181f+.00163f*k.grade.w)+local*stride*.0028f;
            float3 airTone=mix(float3(.067,.133,.269),azimuth*.68f,saturate(sunshine));
            airTone+=float3(.536,.344,.213)*saturate(.5f+dot(rd,sun)*.5f)*(.13f+.77f*pow(max(.0f,mu),6.8f))*sunshine;
            float3 tr=exp(-float3(.827f,.986f,1.178f)*tau);
            objectRGB=objectRGB*tr+alpha*airTone*(1.f-tr);
        }
        surfaceHaze+=float3(.057,.075,.101)*low;
    }
    float3 source=integrateAir(objectRGB,surfaceHaze*alpha,ro.z,hitPoint.z,tObj,ext*depthFactor);
    float3 objectLight=0.f;
    bool crossed=alpha<.001f;
    float gain=k.controls.x;
    float elapsed=(k.resolution.z-1621.f)/24.f;
    float3 drift=float3(.183f,.037f,.012f)*elapsed;
    float3 o=ro-drift;
    float3 lo=(origin-o)/rd;
    float3 hi=(origin+sizeWS-o)/rd;
    float3 top=max(lo,hi);float3 low=min(lo,hi);
    float tfar=min(866.f,min(top.x,min(top.y,top.z)));
    float start=max(.1f,max(low.x,max(low.y,low.z)));
    float trans=1.f;
    float3 light=0.f;
    float noisePhase=hash21(float2(gid));
    float t=start+(noisePhase-.5f)*.13f;
    float baseStep=k.controls.z;
    float phase=.78f*phaseHG(mu,.44f)+.19f*phaseHG(mu,-.338f)+.03f*phaseHG(mu,.81f);
    float3 direct=float3(1.79f,1.055f,.491f)*k.grade.y;
    float3 ambient=float3(.272f,.384f,.631f)*k.grade.z;
    float3 airMix=azimuth*.74f;
    for(uint i=0;i<1444 && t<tfar && trans>.002f;i++) {
        if(!crossed && t>=tObj){
            objectLight=light*alpha+source*trans;
            if(alpha>.9987f){dst[idx]=float4(objectLight,1.f);return;}
            crossed=true;
        }
        float3 place=ro+rd*t;
        float3 p=o+rd*t-airVelocity(place)*elapsed;
        float3 uv=(p-origin)/sizeWS;
        float4 field=volume.sample(linearClamp,uv);
        float stepLength=clamp(t*.0023f,.33f,1.33f)*baseStep;
        if(field.r<.002f) {
            t+=max(1.16f,stepLength*1.33f);
            continue;
        }
        float4 warp=noise.sample(repeatNoise,p*.023f+float3(.0011f*elapsed,-.00084f*elapsed,.00137f*elapsed));
        float3 shifted=uv+(warp.xyz-.5f)*float3(6.7,6.4,5.1)/sizeWS;
        float4 cloud=volume.sample(linearClamp,shifted);
        float3 curl=warp.yxz*float3(.077,.043,.052)*elapsed;
        float den=max(0.f,cloud.r-.011f-.423f*max(0.f,erosion(noise,p+curl,t)))*smoothstep(.003f,.162f,cloud.r);
        den=smoothstep(0.f,.461f,den)*.367f+den*.629f;
        if(den>.0003f) {
            // Cloud droplets evaporate at the edge of the lee, leaving a broken field of wisps.
            float shelter=waterContent(p);
            float sigma=den*gain*mix(1.f,shelter,k.controls.w);
            float hit=1.f-exp(-sigma*stepLength);
            float silver=1.29f+.631f*(1.f-smoothstep(.02f,.487f,den));
            float4 screen=traced?contact(walls,place):float4(0);
            float indirect=1.f-.44f*screen.r-.327f*screen.g;
            float3 sc=direct*(.36f*cloud.z*indirect+.88f*cloud.y*phase*silver*(1.f-.981f*screen.r));
            sc+=ambient*(.28f+.67f*cloud.w+.25f*cloud.z)*(1.f-.67f*screen.g);
            sc+=float3(.102,.079,.046)*cloud.z*cloud.w*indirect;
            sc+=screen.b*float3(.027,.018,.0061)*(.31f+.69f*cloud.y);
            sc=integrateAir(sc,airMix,ro.z,p.z,t,ext*.904f);
            light+=trans*hit*sc;
            trans*=1.f-hit;
        }
        t+=stepLength;
    }
    if(!crossed)objectLight=light*alpha+source*trans;
    // Distant water vapour continues beyond the finite, high-resolution voxel cache.
    float2 uvFar=rd.xy/(.06f+abs(rd.z));
    float4 speck=noise.sample(repeatNoise,float3(uvFar*.627f,.173f));
    float3 floorLight=float3(.56,.538,.521)+float3(.63,.456,.281)*speck.x;
    float bed=smoothstep(.028f,.3f,-rd.z);
    float3 beyond=mix(skyLight,floorLight,bed*.823f);
    float3 outColor=objectLight+(1.f-alpha)*(light+trans*beyond);
    dst[idx]=float4(max(0.f,outColor),1.f);
}

