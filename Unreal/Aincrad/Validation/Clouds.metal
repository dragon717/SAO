// Low frequency shapes are anchored in world metres. Clouds never replace
// the geometry: integrate only the segment in front of the true depth.
float hash3(uint3 q){
    uint n = q.x*1597334677u ^ q.y*3812015801u ^ q.z*2798796415u;
    n = (n^(n>>16))*2246822519u;
    n = (n^(n>>13))*3266489917u;
    return float(n^(n>>16))*(1.f/4294967296.f);
}
float value3(float3 arg,uint period){
    float3 p=arg*float(period);
    uint3 cell=uint3(floor(p));
    float3 t=fract(p);t=t*t*(3-2*t);
    float pair[2];
    for(uint z=0;z<=1;z++){
        uint3 base=cell+uint3(0,0,z);
        float a=mix(hash3(base%period),hash3((base+uint3(1,0,0))%period),t.x);
        float b=mix(hash3((base+uint3(0,1,0))%period),hash3((base+uint3(1,1,0))%period),t.x);
        pair[z]=mix(a,b,t.y);
    }
    return mix(pair[0],pair[1],t.z);
}
kernel void cloudField(texture3d<half,access::write> density [[texture(0)]],uint3 id [[thread_position_in_grid]]){
    float3 p=float3(id)/float(density.get_width());
    float n=.51f*value3(p,4)+.27f*value3(p,8)+.13f*value3(p,16)+.067f*value3(p,32)+.023f*value3(p,64);
    density.write(half4(n),id);
}
struct Bank {float3 center,extent;};
constant Bank banks[]={
    {{-15040,7430,-1060},{5370,3520,2380}}, {{13200,10350,-1990},{5700,5200,3500}},
    {{680,18300,-3160},{6260,3760,2650}}, {{-9520,3050,3180},{4960,4170,2590}},
    {{10660,1570,4430},{4900,5100,2520}}, {{11300,-8460,10130},{5630,3770,2920}},
    {{-13600,3400,9350},{5810,4850,3900}}, {{-15900,-1030,-5630},{7340,7600,3440}},
    {{2600,5220,-8010},{8880,4880,1560}}, {{-7320,-8350,2520},{4020,1900,530}},
    {{-4420,-6000,-2230},{3680,1340,768}}, {{5328,-5680,-1810},{2920,1510,610}},
    {{5386,-10100,-5980},{6130,4150,1630}}
};
float densityAt(texture3d<half> noise, float3 p, float3 local){
    constexpr sampler tile(coord::normalized,address::repeat,filter::linear);
    float amount=1.f-dot(local,local);
    if(amount<=0.f) return 0;
    float3 q=p*.000121f;
    float rough=float(noise.sample(tile,q).x);
    float detail=float(noise.sample(tile,q*4.32f).x);
    return smoothstep(.03f,.41f,amount)*saturate((amount*.64f+rough*1.79f+detail*.53f-1.49f)*3.68f);
}
float3 banksAlongRay(texture3d<half> noise, float3 o,float3 d,float limit,float3 sun,float upper,float3 dest,float jitter){
    if(limit<450) return dest;
    float lightAngle=saturate(dot(sun,d));
    float forward=pow(lightAngle,9.f);
    float3 light=mix(float3(1.54f,1.5f,1.42f),float3(1.7f,1.3f,.87f),upper);
    float3 color=0;
    float trans=1;
    for(int j=0;j<13;j++){
        Bank b=banks[j];
        float3 x=(o-b.center)/b.extent,v=d/b.extent;
        float a=dot(v,v),mid=-dot(x,v)/a;
        float3 closest=x+mid*v;
        float r=1-dot(closest,closest);
        if(r<=0)continue;
        float dt=sqrt(r/a);
        float lo=max(0.f,mid-dt),hi=min(limit,mid+dt);
        if(hi<=lo) continue;
        float stepSize=(hi-lo)/40;
        float3 dir=sun/b.extent;
        for(int k=0;k<40 && trans>.028f;k++){
            float t=lo+(float(k)+.25f+.5f*jitter)*stepSize;
            float3 p=o+d*t;
            float3 local=x+v*t;
            float f=densityAt(noise,p,local);
            if(f<.002f)continue;
            float beam=densityAt(noise,p+sun*241,local+dir*241);
            float penumbra=densityAt(noise,p+sun*805,local+dir*805);
            float visibility=exp(-1.63f*beam-2.56f*penumbra);
            float gradient=saturate(.50f+.56f*local.z);
            float3 scatterColor=mix(float3(.124,.194,.303),float3(.428,.56,.692),gradient);
            scatterColor+=light*(.71f+.34f*forward)*visibility;
            float fading=1-exp(-.000017f*t);
            scatterColor=mix(scatterColor,float3(.45,.63,.81),fading);
            float opacity=1-exp((j==10||j==11?-.000592f:-.00326f)*f*stepSize);
            color+=trans*opacity*scatterColor;
            trans*=1-opacity;
        }
        if(trans<=.028f)break;
    }
    return color+dest*trans;
}

// Storm coordinates are local metres relative to the caster's world-space
// ground target. The base rises toward the wall of the open central shaft.
float2 coilTurn(float2 p,float a){
    float cs=cos(a),sn=sin(a);
    return float2(cs*p.x-sn*p.y,sn*p.x+cs*p.y);
}
float4 stormBank(texture3d<half> fieldMap,float3 p,float time,float cloud){
    constexpr sampler tile(coord::normalized,address::repeat,filter::linear);
    float radius=length(p.xy);
    float root=sqrt(radius+1.1f);
    float rot=-.175f*time+.823f*root-.016f*p.z;
    float2 turned=coilTurn(p.xy,rot);
    float3 coord=float3(turned*.020f,(p.z+time*.47f)*.028f);
    float wide=float(fieldMap.sample(tile,coord).x);
    float lobes=float(fieldMap.sample(tile,coord*2.79f+float3(.03f*time,.0f,.35f)).x);
    float fringe=float(fieldMap.sample(tile,coord*7.11f+float3(.21f,.6f,.012f*time)).x);
    float swirl=sin(atan2(turned.y,turned.x)*4.f+root*2.25f+.42f*p.z+wide*5.f);
    float band=sin(root*6.91f-time*.8f+wide*3.8f+swirl*1.14f);
    float edge=1.f-smoothstep(83.f,141.f,radius);
    float hole=1.f-smoothstep(1.1f+1.8f*cloud,10.5f+swirl*1.41f,radius);
    float cone=hole*(15.4f-6.7f*smoothstep(21.f,31.f,time));
    float torn=sin(turned.x*.74f+turned.y*.41f+12.8f*fringe+3.73f*lobes);
    float shape=(wide-.5f)*18.f+(lobes-.5f)*10.4f+(fringe-.5f)*5.2f+swirl*2.21f+band*1.37f+torn*.65f;
    float base=21.0f+cone+shape+radius*.052f;
    float body=smoothstep(-.45f,1.25f,p.z-base)*(1.f-smoothstep(36.f,44.f,p.z));
    float veil=smoothstep(.20f,.78f,wide*.5f+lobes*.28f+fringe*.22f+cloud*.33f+swirl*.14f-.08f);
    float opening=1.f-hole*(1.f-smoothstep(18.f,30.f,time))*.97f;
    float density=body*edge*opening*mix(veil,1.f,.36f*cloud);
    float rim=smoothstep(-2.1f,2.7f,base-p.z+1.5f);
    return float4(density,wide,rim,hole);
}
float3 stormThrough(texture3d<half> fieldMap,float3 origin,float3 ray,float limit,
                    float3 light,float4 state,float3 base,float dither){
    const float cloud=state.x,time=state.z;
    if(cloud<.0001f||ray.z<=.055f)return base;
    float enter=max(0.f,(12.f-origin.z)/ray.z),exit=min(min(limit,167.f),(45.f-origin.z)/ray.z);
    if(enter>=exit)return base;
    const int steps=26;
    float stepSize=(exit-enter)/float(steps);
    float transmission=1;
    float3 integrated=0;
    float forward=pow(max(dot(light,ray),0.f),7.f);
    float3 dusk=mix(float3(.326,.383,.49),float3(.017,.027,.055),cloud);
    float3 bright=mix(float3(1.19,1.21,1.23),float3(.179,.253,.362),cloud);
    for(int i=0;i<steps&&transmission>.012f;i++){
        float distance=enter+(float(i)+.38f+.24f*dither)*stepSize;
        float3 p=origin+ray*distance;
        float4 bank=stormBank(fieldMap,p,time,cloud);
        if(bank.x<.003f)continue;
        float shadow=stormBank(fieldMap,p+light*4.7f,time,cloud).x;
        float sunlight=saturate(.64f-.8f*shadow+.5f*bank.z+.28f*bank.w+.52f*(bank.y-.5f));
        float3 scatter=mix(dusk,bright,sunlight)*(.72f+.46f*bank.y);
        scatter+=float3(.86f,.78f,.6f)*forward*(1.f-cloud)*sunlight*.63f;
        float flashFall=exp(-.0033f*dot(p.xy,p.xy));
        scatter+=float3(.38,.6,1.08)*state.w*flashFall*(.38f+bank.y*1.44f);
        scatter*=mix(1.f,.58f+.78f*smoothstep(.30f,.66f,bank.y),cloud);
        float opacity=1.f-exp(-bank.x*cloud*.48f*stepSize);
        integrated+=transmission*opacity*scatter;
        transmission*=1.f-opacity;
    }
    return integrated+base*transmission;
}
