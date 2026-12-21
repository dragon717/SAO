// The transmissive layer resamples the actual resolved 3D view each frame.
struct Lenslet {float4 rect,shape;};
struct GlassScene {float4 time,appearance; Lenslet bubbles[28];};
inline float bevel(float2 p,Lenslet s){
    float r=s.shape.x;
    float2 v=abs(p-s.rect.xy)-(s.rect.zw-r);
    return length(max(v,0.f))+min(0.f,max(v.x,v.y))-r;
}
inline float compound(float2 p,constant GlassScene& ui,thread int& nearest){
    float d=8000.f;
    for(int k=0;k<int(ui.time.y);k++){
        float b=bevel(p,ui.bubbles[k]);
        if(b<d)nearest=k;
        float h=max(19.5f-abs(d-b),0.f);
        d=min(d,b)-h*h/78.f;
    }
    return d;
}
kernel void glassFilm(texture2d<half,access::sample> current [[texture(0)]],
                   texture2d<half,access::sample> ink [[texture(1)]],
                   texture2d<half,access::write> output [[texture(2)]],
                   constant GlassScene& ui [[buffer(0)]],uint2 id [[thread_position_in_grid]]){
    if(id.x>=output.get_width() || id.y>=output.get_height())return;
    constexpr sampler clampUV(coord::normalized,address::clamp_to_edge,filter::linear);
    float2 uv=(float2(id)+.5f)/float2(output.get_width(),output.get_height());
    float2 dim=float2(1600,900),p=uv*dim;
    float3 base=float3(current.sample(clampUV,uv).rgb);
    float dimmer=1-.241*ui.time.z;
    float3 color=base*dimmer;
    int k=0;
    float sd=compound(p,ui,k);
    if(sd<52 && ui.time.y>0){
        Lenslet cell=ui.bubbles[k];
        float opacity=cell.shape.y,focus=cell.shape.z,down=cell.shape.w;
        int k2=0;
        float shadowD=compound(p-float2(0,8.6),ui,k2);
        color*=1.f-.28f*opacity*exp(-max(0.f,shadowD)*.087f);
        if(sd<1.1f && opacity>.003f){
            float2 o=float2(.64f,0);
            float2 n=float2(compound(p+o,ui,k2)-compound(p-o,ui,k2),compound(p+o.yx,ui,k2)-compound(p-o.yx,ui,k2));
            n=normalize(n+1.e-6f);
            float depth=saturate(-sd/max(7.1f,cell.shape.x*.457f));
            float bulge=pow(1.-depth,1.7);
            float2 local=(p-cell.rect.xy)/max(float2(1),cell.rect.zw);
            float2 sampleAt=uv-(n*bulge*(20.14f-8.f*down)+local*4.81f)/dim;
            float3 blurred=0;
            for(int i=0;i<26;i++){
                float a=i*2.399963f;
                float dist=sqrt(float(i)/26.f)*(10.7f-7.1f*bulge);
                float2 q=sampleAt+float2(sin(a),cos(a))*dist/dim;
                blurred+=float3(current.sample(clampUV,q).rgb);
            }
            blurred/=26.f;
            float2 offset=n*(.76f+bulge*2.71f)/dim;
            blurred.r=mix(blurred.r,float(current.sample(clampUV,sampleAt+offset).r),.58f*bulge);
            blurred.b=mix(blurred.b,float(current.sample(clampUV,sampleAt-offset).b),.58f*bulge);
            float luminance=dot(blurred,float3(.28f,.61f,.11f));
            float3 neutral=mix(blurred,float3(luminance),.71f);
            float3 tone=neutral;
            int mode=int(ui.appearance.x+.5);
            if(mode==1)tone=mix(neutral,blurred,ui.appearance.z*.88f);
            if(mode==2){
                float3 rgb=saturate(abs(fract(ui.appearance.y+float3(0.0f,2.f/3.f,1.f/3.f))*6.f-3.f)-1.f);
                tone=mix(neutral,rgb*(.5f+.24f*luminance),ui.appearance.z);
            }
            float contrast=.187f+.282f*smoothstep(.27f,.83f,luminance);
            float3 body=mix(tone,float3(.042f,.046f,.052f),contrast-.139f*bulge+.08f*down);
            body+=float3(.089f,.091f,.094f)*saturate(.4f-local.y*.58f)*(.59f+.36f*focus);
            body+=float3(.211f,.211f,.211f)*bulge;
            float key=dot(n,normalize(float2(-.63,-.87)));
            float band=exp(-abs(sd+1.13)*1.42);
            float lip=exp(-abs(sd+3.76)*.61);
            float crest=exp(-abs(sd+6.93)*.29f);
            float glint=.54f+.46f*cos(local.x*4.07f+ui.time.x*.84f+local.y*2.);
            body+=float3(.92,1.,1.)*(band*(.37+.65*abs(key))+lip*glint*.217+crest*saturate(key)*.16);
            body+=float3(.98,.985,1.)*focus*(.025+.42*exp(-abs(sd+1.68f)*.4f));
            color=mix(color,body,opacity*(1-smoothstep(-.87f,.56f,sd)));
        }
    }
    float4 text=float4(ink.sample(clampUV,uv));
    color=color*(1-text.a)+text.rgb;
    output.write(half4(half3(saturate(color)),1),id);
}
