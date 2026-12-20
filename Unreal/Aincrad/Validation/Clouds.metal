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
