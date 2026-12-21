#include <metal_stdlib>
using namespace metal;

#include "Clouds.metal"

struct Vertex {float4 p, n;};
struct Lens {
    float4 eye, right, up, front;
    float4 sun, focus, lightX, lightY;
    float4 params, size, slice, storm, stormEye, stormHit, wind, cloudAnchor;
};
struct Silhouette {
    float4 position [[position]];
    float clip [[clip_distance]];
};
struct Surface {
    float4 position [[position]];
    float4 normal;
    float3 world;
    float clip [[clip_distance]];
};

float frontAt(float2 rel,float t){
    float phase=.41f*rel.x+.26f*rel.y+2.35f*t+.31f*sin(rel.y*.58f+t*.83f);
    float crest=.5f+.5f*cos(phase);
    return crest*crest*crest*(.78f+.22f*cos(phase*2.1f+rel.x*.21f));
}
float3 gustVertex(float3 p,int kind,constant Lens& u){
    if(u.storm.x<=.001f)return p;
    bool grass=kind>=55&&kind<=59;
    bool crown=kind==14||kind==26||kind==68;
    if(!grass&&!crown)return p;
    float3 q=p-u.stormEye.xyz;
    float reach=1.f-smoothstep(17.f,32.f,length(q.xy));
    float strength=reach*smoothstep(.03f,.91f,u.storm.x);
    float crest=frontAt(q.xy,u.storm.z);
    float2 d=normalize(float2(-2.3f,-1.5f)+.17f*u.wind.xy);
    float curl=sin(q.x*1.64f+q.y*.89f+u.storm.z*4.3f);
    if(grass||q.z<.81f){
        float blade=saturate(q.z/.28f);
        float bend=clamp((.19f+.69f*crest+.09f*curl)*strength,.0f,.93f);
        p.xy+=d*blade*max(.0f,q.z)*bend;
        p.z-=max(q.z,0.f)*blade*(1.f-sqrt(1.f-bend*bend));
    }else{
        float trunk=smoothstep(.48f,12.f,q.z);
        float wave=.29f+.19f*sin(u.storm.z*1.86f+q.x*.33f)+.62f*crest;
        p.xy+=d*strength*trunk*(wave+.055f*curl);
        p.z-=strength*trunk*wave*.19f;
    }
    return p;
}
float3 lightSpace(float3 p, constant Lens& u) {
    float3 d=(p-u.focus.xyz)/u.sun.w;
    return float3(dot(d,u.lightX.xyz),dot(d,u.lightY.xyz),.50f-dot(d,u.sun.xyz)*.25f);
}
vertex Silhouette shadow(uint i [[vertex_id]],constant Lens& u [[buffer(0)]],
                         const device Vertex* verts [[buffer(1)]],constant float4& shift [[buffer(2)]]){
    float3 p=gustVertex(verts[i].p.xyz+shift.xyz,int(verts[i].n.w),u);
    return {float4(lightSpace(p,u),1),u.focus.w-p.x};
}
vertex Surface surface(uint i [[vertex_id]],constant Lens& u [[buffer(0)]],
                       const device Vertex* verts [[buffer(1)]],constant float4& shift [[buffer(2)]]) {
    Vertex v=verts[i];
    float3 p=gustVertex(v.p.xyz+shift.xyz,int(v.n.w),u);
    float3 d=p-u.eye.xyz;
    float z=dot(d,u.front.xyz);
    float4 pos=float4(dot(d,u.right.xyz)/u.right.w,dot(d,u.up.xyz)/u.up.w,u.eye.w,z);
    if(u.slice.x>0.f) pos.zw=float2(1-z/u.slice.x,1);
    return {pos,v.n,p,shift.w>0.f ? p.z-(shift.w-.01f):u.focus.w-p.x};
}
fragment half4 normals(Surface in [[stage_in]]) {
    return half4(in.normal);
}
float3 ray(float2 uv,constant Lens& u) {
    return u.front.xyz+u.right.xyz*(uv.x*2-1)*u.right.w+u.up.xyz*(1-uv.y*2)*u.up.w;
}
float3 relativePosition(float2 uv,float z,constant Lens& u){
    float3 r=ray(uv,u);
    return u.slice.x>0.f ? r+u.front.xyz*((1-z)*u.slice.x-1) : r*(u.eye.w/z);
}
float scatter(float2 uv){
    return fract(52.982f * fract(dot(uv,float2(.06711056f,.00583715f))));
}
kernel void ambient(depth2d<float,access::read> zmap [[texture(0)]],
                    texture2d<half,access::read> normalMap [[texture(1)]],
                    texture2d<half,access::write> output [[texture(2)]],
                    constant Lens& u [[buffer(0)]],uint2 id [[thread_position_in_grid]]){
    if(any(id>=uint2(u.size.xy)))return;
    float z=zmap.read(id);
    if(z==0){ output.write(half4(1),id); return; }
    float depth=u.eye.w/z;
    float2 uv=(float2(id)+.5f)/u.size.xy;
    float3 pos=relativePosition(uv,z,u);
    float3 normal=float3(normalMap.read(id).xyz);
    float px=2*u.right.w*(u.slice.x>0.f?1.f:depth)/u.size.x;
    float radius=min(135.f,clamp(.78f+depth*.069f,.76f,170.f)/px);
    if(u.slice.x>0) radius=28.f;
    float init=scatter(float2(id))*6.283185f;
    float2 dir=float2(cos(init),sin(init));
    float sum=0;
    int count=int(u.size.w);
    for(int i=0;i<count;i++){
        float t=(float(i)+.66f)/float(count);
        float2 dp=dir*(2.f+radius*t*t);
        dir=float2(dir.x*(-.73736888f)-dir.y*.6754903f,dir.x*.6754903f-dir.y*.73736888f);
        int2 q=int2(round(float2(id)+dp));
        if(any(q<0)||any(q>=int2(u.size.xy)))continue;
        float z2=zmap.read(uint2(q));
        if(z2==0)continue;
        float3 v=relativePosition((float2(q)+.5f)/u.size.xy,z2,u)-pos;
        float mag=length(v);
        float decay=1-smoothstep(.06f*radius*px,1.27f*radius*px,mag);
        sum+=max(0.f,dot(normal,v)/max(.0001f,mag)-.075f)*decay;
    }
    output.write(half4(clamp(1.f-sum*(2.94f/count),.24f,1.f)),id);
}

float random2(float2 p) {
    float3 t=fract(p.xyx*float3(.1031f,.1030f,.0973f));
    t+=dot(t,t.yzx+33.33f);
    return fract((t.x+t.y)*t.z);
}
float field(float2 v){
    float2 c=floor(v),f=fract(v);
    f=f*f*(3-2*f);
    float2 pair=mix(float2(random2(c),random2(c+float2(0,1))),
                    float2(random2(c+float2(1,0)),random2(c+1)),f.x);
    return mix(pair.x,pair.y,f.y);
}
float fbm(float2 p){
    float n=0, weight=.525f;
    for(int i=0;i<6;i++){
        n+=field(p)*weight;
        p=float2(p.x*1.62f-p.y*1.28f,p.y*1.62f+p.x*1.28f)+.707f;
        weight*=.49f;
    }
    return n;
}
float3 horizon(constant Lens& u){
    return mix(float3(.499,.630,.796),float3(1.0,.725,.454),u.params.x);
}
float3 sky(float3 d,constant Lens& u){
    float upper=u.params.x,macro=u.params.y;
    float3 farSky=mix(float3(.051,.170,.34),float3(.176,.281,.458),upper);
    float3 cloudLight=mix(float3(1.23,1.27,1.31),float3(1.36,1.08,.81),upper);
    float3 base=mix(horizon(u),farSky,smoothstep(-.08f,.55f,d.z+.231f*macro));
    float sun=max(0.f,dot(d,u.sun.xyz));
    base+=float3(1,.84,.65)*(.061f*pow(sun,5.f)+.40f*pow(sun,75.f));
    float2 ground=d.xy/max(.048f,abs(d.z)+.077f);
    float2 q=ground*.78f+u.eye.xy*.00024f+float2(5,-7)+u.lightX.w*float2(-.00176f,.00038f);
    float n=fbm(q);
    float density=smoothstep(.49f,.72f,n);
    float volume=smoothstep(.01f,.24f,fbm(q+u.sun.xy*.14f)-n+.061f);
    float3 cloudColor=mix(cloudLight,float3(.26,.39,.57),volume*.92f);
    float factor=smoothstep(.0f,.12f,d.z);
    base=mix(base,cloudColor,density*factor*.87f);
    if(d.z<.03f){
        float t=smoothstep(.015f,.28f,-d.z);
        float2 p=d.xy/max(.035f,-d.z)*.74f+u.eye.xy*.00014f;
        float m=fbm(p+float2(2.15f,1.94f));
        float ridge=fbm(p*2.34f+float2(2,5));
        float3 below=mix(float3(.08,.15,.25),float3(.81,.888,.958),smoothstep(.18f,.78f,m*.78f+ridge*.22f));
        base=mix(base,below,t*(.83f+.16f*macro));
    }
    return base;
}
float visibility(float3 pos,float3 normal,float ndl,depth2d<float> shadowMap,constant Lens& u){
    float texel=u.sun.w*2.f/shadowMap.get_width();
    float3 q=lightSpace(pos+normal*texel*(1.18f-.38f*ndl),u);
    float2 uv=q.xy*float2(.5,-.5)+.5;
    if(any(uv<.003f)||any(uv>.997f)||q.z<0||q.z>1)return 1;
    constexpr sampler samp(coord::normalized, address::clamp_to_edge, filter::linear, compare_func::less_equal);
    float depth=q.z-(.17f+.13f*(1-ndl))/shadowMap.get_width();
    // Translate the receiver's tangent plane to each shadow tap. A single
    // centre depth creates a regular interference pattern on grazing floors.
    float2 gradient=.5f*float2(dot(normal,u.lightX.xyz),-dot(normal,u.lightY.xyz))/max(ndl,.05f);
    float shade=0;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
    {
        float2 delta=float2(i,j)*(1.31f/shadowMap.get_width());
        shade+=shadowMap.sample_compare(samp,uv+delta,depth+dot(gradient,delta));
    }
    return shade/9.f;
}
#include "Stone.metal"
fragment half4 reflected(Surface in [[stage_in]],constant Lens& u [[buffer(0)]],
                         texture2d_array<float> library [[texture(0)]],
                         depth2d<float> shadowMap [[texture(1)]]){
    float3 p=in.world;
    float3 d=normalize(p-u.eye.xyz),n=normalize(in.normal.xyz);
    if(dot(n,d)>0)n=-n;
    int kind=int(floor(in.normal.w));float tone=fract(in.normal.w);
    if(kind==19)return half4(0);
    float px=2*u.right.w*distance(p,u.eye.xyz)/u.size.x;
    Coat c=paint(library,p,n,d,tone,kind,px,u);
    float nl=saturate(dot(n,u.sun.xyz));
    float vis=nl>0?visibility(p,n,nl,shadowMap,u):0;
    float3 base=c.color*(float3(.207,.251,.345)+float3(1.68,1.37,1.19)*vis*nl+c.glow);
    return half4(half3(base),1);
}
float3 display(float3 c){
    // A continuous shoulder keeps recesses and lit chamfers distinct.
    c=max(c,float3(.0f));
    return clamp((c*(2.20f*c+.16f))/(c*(2.16f*c+.81f)+.113f),0.f,1.f);
}
kernel void expose(depth2d<float,access::read> zmap [[texture(0)]],
                   texture2d<half,access::read> normalMap [[texture(1)]],
                   texture2d<half,access::read> aoMap [[texture(2)]],
                   depth2d<float> shadowMap [[texture(3)]],
                   texture2d<half,access::write> dst [[texture(4)]],
                   texture3d<half> clouds [[texture(5)]],
                   texture2d_array<float> library [[texture(6)]],
                   texture2d<float> mirror [[texture(7)]],
                   constant Lens& u [[buffer(0)]],uint2 id [[thread_position_in_grid]]){
    if(any(id>=uint2(u.size.xy)))return;
    float2 uv=(float2(id)+.5f)/u.size.xy;
    float3 r=ray(uv,u),d=normalize(r);
    float z=zmap.read(id);
    float3 col;
    if(u.slice.x>0.f) d=u.front.xyz;
    if(z<=0.f) col=u.slice.x>0.f?float3(.54,.645,.731):(u.slice.w>.5f?aerialSky(d,u):sky(d,u));
    else{
        float depth=u.slice.x>0.f?(1-z)*u.slice.x:u.eye.w/z;
        float3 pos=u.eye.xyz+relativePosition(uv,z,u);
        float4 surfaceData=float4(normalMap.read(id));
        int kind=int(floor(surfaceData.w));
        surfaceData.w=fract(surfaceData.w);
        float3 n=normalize(surfaceData.xyz);
        if(dot(n,d)>0) n=-n;
        float ao=0,weights=0;
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            uint2 q=uint2(clamp(int2(id)+int2(i,j),int2(0),int2(u.size.xy)-1));
            float zi=zmap.read(q);
            float w=1/(1+140*abs(zi-z)/z);
            ao+=float(aoMap.read(q).x)*w;
            weights+=w;
        }
        ao=ao/weights;
        float ndl=saturate(dot(u.sun.xyz,n));
        float vis=ndl>0?visibility(pos,n,ndl,shadowMap,u):0.f;
        float3 bounce=mix(float3(.28,.265,.253),float3(.48,.58,.72),n.z*.5f+.5f);
        float3 light=mix(float3(1.28,1.18,.99),float3(1.54,1.19,.81),u.params.x);
        bounce*=.47f+.14f*n.y;
        bounce+=float3(.058,.066,.077)*saturate(dot(n,float3(.66,-.59,.45)));
        float vignetteShadow=pow(max(ao,.05f),1.51f);
        col=surfaceData.w*(bounce*vignetteShadow+light*ndl*vis*(ao*.45f+.55f));
        if(u.slice.w>.5f){
            float px=2*u.right.w*depth/u.size.x;
            col=lightScene(pos,d,n,surfaceData.w,kind,ao,vis,px,uv,u,library,mirror);
        }
        if(u.params.z>0) col+=float3(.080,.087,.103)*surfaceData.w;
        float fog=1-exp(-max(0.f,depth-u.params.w)*u.front.w);
        col=mix(col,horizon(u)*.83f,fog);
        // The upper plate still writes depth and masks the higher levels.
        // Diffuse sky on its underside gives way to the actual stone at
        // structural joints and at the edge of the tower opening.
        if(u.slice.x==0 && u.params.y<.35f && n.z<-.99f &&
           (abs(pos.z-100.f)<.065f || abs(pos.z-208.6f)<.065f)){
            float rim=abs(length(pos.xy)-(pos.z>140?floor(4964.f):4982.f));
            float edge=1.f-smoothstep(0.f,4.6f,rim);
            float3 vault=u.slice.w>.5f?aerialSky(d,u):sky(d,u);
            float3 rock=float3(.245,.29,.385)*(.86f+.23f*fbm(pos.xy*.0039f));
            float structure=pow(max(cos(atan2(pos.y,pos.x)*246.f),0.f),83.f);
            float radial=pow(max(cos(length(pos.xy)*.06283f),0.f),88.f);
            float cavity=smoothstep(130.f,161.f,length(pos.xy-float2(0,4836)));
            float entry=smoothstep(3.f,21.f,length(float2(pos.x,max(0.f,abs(pos.y-4919.75f)-11.25f))));
            float underRoof=1.f-smoothstep(5.f,81.f,100.f-u.eye.z);
            float interior=1.f-smoothstep(4861.f,5031.f,length(u.eye.xy));
            float zone=mix(.16f,1.f,interior)*(1.f-.62f*underRoof*(1-u.params.x));
            float envelope=(.739f+.163f*smoothstep(.07f,.48f,d.z))*cavity*entry*zone;
            rock*=.57f+.43f*interior;
            if(u.slice.w>.5f && cavity<.5f){
                Coat slab=paint(library,pos,n,d,.63f,22,2*u.right.w*depth/u.size.x,u);
                float3 vaultStone=slab.color*(.34f+.31f*ao)*float3(.68,.72,.8);
                col=mix(vaultStone,vault,envelope);
            }else col=mix(mix(col,rock,.46),vault,envelope);
            float nearRim=(1.f-smoothstep(36.f,172.f,rim));
            col*=1.f-(.086f*structure+.077f*radial)*(1.f-smoothstep(75.f,430.f,depth));
            col=mix(col,rock*(.49+.13*radial+.16*structure),nearRim*.74f*(1.f-smoothstep(185.f,857.f,depth)));
            col=mix(col,rock,.105f*edge);
        }
        // At a grazing angle the separate sky dome and fog must converge
        // before sub-pixel edges reach the far shore.
        if(u.slice.x==0 && u.params.y<.16f && depth>719.f && length(u.eye.xy)<4960.f){
            float3 skyColor=u.slice.w>.5f?aerialSky(d,u):sky(d,u);
            float feather=smoothstep(720.f,2570.f,depth);
            float height=smoothstep(31.f,91.f,pos.z);
            col=mix(col,skyColor,feather*(.17f+.68f*height));
        }
        if(u.slice.w>.5f && pos.y< -4610 && pos.z<16.){
            if(abs(pos.x)<26.f && abs(pos.y+4667.f)<33.f){
                float3 hallLamp=float3(sign(pos.x)*8.69f,-4667+clamp(round((pos.y+4667)/8.f),-2.f,2.f)*8.f,3.16f)-pos;
                col+=float3(1.23,.57,.21)*surfaceData.w*(.12f+.88f*saturate(dot(n,normalize(hallLamp))))/(1.f+.23f*dot(hallLamp,hallLamp));
                float3 orb=float3(0,-4661,14.48)-pos;
                col+=float3(.09,.67,1.57)*surfaceData.w/(1.f+.22f*dot(orb,orb));
            }
            float3 centre=float3(0,-4800,0);
            float a=atan2(pos.y+4800,pos.x);
            float k=round(24*a/6.2831853f-.25f);
            float angle=(k+.25f)*6.2831853f/24;
            float3 glow=centre+float3(41.68*cos(angle),41.68*sin(angle),4.12f)-pos;
            float rim=abs(cos(angle))>.15f && abs(sin(angle))>.035f?1.f:0.f;
            float3 nearLight=float3(3.145f,-4844.15f,2.48f)-pos;
            float3 copper=float3(1.68,.76,.275);
            col+=copper*rim*surfaceData.w*(.15f+.85f*saturate(dot(n,normalize(glow))))/(1.f+.65f*dot(glow,glow));
            col+=copper*surfaceData.w*(.12f+.88f*saturate(dot(n,normalize(nearLight))))/(1.f+6.14f*dot(nearLight,nearLight));
        }
        if(abs(pos.x)<15 && pos.y>4698 && pos.y<4934 && pos.z<110 && u.slice.x==0){
            // Bounce from the paired lamps on the stair galleries.
            float k=clamp(round((pos.y-4699.f)/10.57f),0.f,19.f);
            float y=4699.f+k*10.57f;
            float dy=clamp(y-4705.f,0.f,226.f);
            float level=floor(dy/38.5f)*18.1f+min(fmod(dy,38.5f)*(.181f/.335f),18.1f);
            float3 l=float3(sign(pos.x)*4.68f,y,level+2.69f)-pos;
            float value=(.26f+.74f*saturate(dot(n,normalize(l))))/(1.f+.28f*dot(l,l));
            if(k!=4&&k!=8&&k!=11&&k!=15&&k!=18&&k<=16)
                col+=surfaceData.w*float3(.94,.82,.68)*value*1.85f;
            if(abs(pos.x)<4.65)col+=surfaceData.w*float3(.086,.094,.11)*(1-fog)*ao;
        }
    }
    if(u.slice.x>0 && z>0 && (1-z)*u.slice.x-u.slice.x*.5f>u.slice.y)col=float3(.54,.645,.731);
    if(u.slice.x==0){
        float limit=z==0?54000.f:length(r)*u.eye.w/z;
        col=banksAlongRay(clouds,u.eye.xyz,d,limit,u.sun.xyz,u.params.x,col,scatter(float2(id)));
    }
    if(u.storm.x<=.0001f&&z>0.f){
        float tag=float(normalMap.read(id).w);
        if(int(tag)==86)col=float3(.46f,.83f,1.52f)*(.43f+2.25f*fract(tag));
        if(int(tag)==85)col=float3(.15f,.39f,.93f)*fract(tag);
    }
    if(u.storm.x>.0001f){
        float depth=z==0.f?1000.f:length(r)*u.eye.w/z;
        int kind=int(normalMap.read(id).w);
        float tone=fract(float(normalMap.read(id).w));
        float3 pos=u.eye.xyz+d*depth;
        float storm=u.storm.x;
        float nearFade=smoothstep(1.f,8.f,depth);
        float2 offset=pos.xy-u.stormEye.xy;
        float band=frontAt(offset,u.storm.z);
        float mist=exp(-abs(pos.z-u.stormEye.z)*.81f)*smoothstep(2.f,13.f,depth);
        float haze=1.f-exp(-max(0.f,depth-4.f)*(.007f*storm+.022f*u.storm.y));
        haze=1.f-(1.f-haze)*(1.f-.32f*mist*band*u.storm.y);
        float3 fogLight=mix(float3(.44,.52,.62),float3(.124,.158,.209),storm);
        float3 overcast=col*mix(float3(1),float3(.21f,.272f,.36f),storm);
        float3 lit=mix(overcast,fogLight,haze);
        if(kind>=55&&kind<=59)lit*=1.f-.37f*band*storm;
        if(kind==15&&tone>.33f){
            float breaker=smoothstep(.66f,.97f,band)*smoothstep(.33f,.72f,field(offset*2.6f+float2(u.storm.z*2.f,u.storm.z*.7f)));
            lit+=float3(.21f,.31f,.36f)*breaker*u.storm.y;
        }
        float3 fromStrike=pos-u.stormHit.xyz;
        float contact=exp(-.24f*dot(fromStrike,fromStrike))*u.stormHit.w;
        float3 localMaterial=normalize(max(col,float3(.03f)));
        lit+=mix(float3(.084,.129,.175),localMaterial*.78f,.67f)*contact;
        lit+=col*contact*.39f;
        if(kind==84)lit=float3(.47f,.62f,.8f)*(.115f+.45f*tone);
        if(kind==85)lit=float3(.19f,.43f,.97f)*tone;
        if(kind==86)lit=float3(.69f,.9f,1.36f)*(.53f+2.26f*tone);
        if(kind==15&&tone>.33)lit+=float3(.018,.042,.068)*u.storm.y;
        if(kind==15&&tone<=.33)lit=mix(lit,lit*float3(.64f,.67f,.69f),u.storm.y);
        col=stormThrough(clouds,u.eye.xyz-u.cloudAnchor.xyz,d,depth,u.sun.xyz,u.storm,lit,scatter(float2(id)));
        if(u.stormHit.w>.001f&&kind!=86){
            float halo=0;
            for(int k=0;k<12;k++){
                float a=float(k)*2.39996f;
                int2 offset=int2(round(float2(sin(a),cos(a))*(1.f+.084f*k*k)));
                uint2 pixel=uint2(clamp(int2(id)+offset,int2(0),int2(u.size.xy)-1));
                if(int(normalMap.read(pixel).w)==86)halo+=.031f;
            }
            col+=float3(.38,.62,1.17)*halo*u.stormHit.w*nearFade;
        }
    }
    float moment=u.slice.z;
    if(moment>=0.f && moment<8.f){
        float distance=z>0.f?length(r)*u.eye.w/z:900.f;
        float3 hitPos=u.eye.xyz+d*distance;
        float wire=0;
        float3 centre=float3(normalMap.read(id).xyz);
        for(int i=0;i<8;i++){
            float a=float(i)*.78539816f;
            int2 k=int2(round(float2(cos(a),sin(a))*max(1.f,u.size.y/1030.f)));
            uint2 q=uint2(clamp(int2(id)+k,int2(0),int2(u.size.xy)-1));
            float other=zmap.read(q);
            float3 pn=float3(normalMap.read(q).xyz);
            if(z+other==0)continue;
            float vertical=abs(centre.z);
            float mismatch=abs(z-other)/max(1.e-10f,max(z,other));
            float ridge=smoothstep(.084f,.255f,length(pn-centre));
            float depthStep=smoothstep(.022f,.102f,mismatch);
            wire=max(wire,max(ridge,depthStep*(vertical>.98f?.14f:1.f)));
        }
        if(hitPos.z<.01f && distance<48 && centre.z>.98){
            float circle=length(hitPos.xy-float2(0,-4800));
            float mark=abs(fract(circle/4.16f)-.5f);
            wire=max(wire,(1-smoothstep(.005f,.016f,mark))*.27f*(1.f-smoothstep(8.f,33.f,distance)));
        }
        float reveal=clamp(moment-4.95f,0.f,3.f);
        float radius=3.68f*(exp(2.05f*reveal)-1.f);
        float proximity=(radius-distance)/max(1.1f,.10f*radius);
        float shade=smoothstep(-1.f,1.f,proximity);
        if(z<=0.f || (abs(hitPos.z-100.f)<.08f&&centre.z<-.98f) || distance>337){
            float edgeTime=(1.f-abs(uv.x-.5f)*2.f)*.92f;
            shade=smoothstep(5.28f+edgeTime,5.82f+edgeTime,moment);
        }
        float finalPulse=exp(-abs(moment-5.1)*3.8f);
        float3 off=float3(.053,.056,.064)+float3(.033,.008,.016)*finalPulse;
        float light=smoothstep(.51f,1.87f,moment);
        float3 lines=mix(off,float3(2.3,2.62,2.95),wire*light);
        lines+=finalPulse*float3(.53,.61,.89)*wire;
        float sweep=exp(-abs(proximity)*3.25f)*smoothstep(4.91f,5.4f,moment)*(1-smoothstep(160.f,230.f,distance));
        col=mix(lines,col,shade)+float3(.28,.65,1.13)*sweep;
        col=mix(float3(3.2,3.9,4.7),col,smoothstep(0.f,.36f,moment));
    }
    if(moment>=5.15f && moment<11.2f){
        float4 mat=float4(normalMap.read(id));
        if(floor(mat.w)==31.f) col=float3(.13,1.23,2.78)+pow(abs(dot(mat.xyz,d)),3.f)*float3(1.3,2.2,2.7);
        float glow=0;
        for(int k=0;k<12;k++){
            float a=k*2.399963f;
            int2 off=int2(round(float2(cos(a),sin(a))*u.size.y*(.002f+.00083f*k)));
            uint2 tc=uint2(clamp(int2(id)+off,int2(0),int2(u.size.xy)-1));
            if(floor(normalMap.read(tc).w)==31.h)glow+=.023*(1.f-.057f*k);
        }
        col+=float3(.36,1.58,2.4)*glow;
    }
    if(u.slice.w>.5f && (moment<0 || moment>4.94f)){
        float bloom=0;
        for(int j=0;j<16;j++){
            float stepRadius=u.size.y*(.001f+.00012f*j*j);
            float a=j*2.39996f;
            int2 off=int2(round(float2(sin(a),cos(a))*stepRadius));
            uint2 tc=uint2(clamp(int2(id)+off,int2(0),int2(u.size.xy)-1));
            if(int(normalMap.read(tc).w)==13)bloom+=.042f/(1.f+.0007f*stepRadius*stepRadius);
        }
        col+=bloom*float3(1.66,.68,.175);
        col=pow(max(col,float3(0.0)),float3(1.075f,1.08f,1.064f));
    }
    float2 v=uv-.5f;
    col=display(col*u.size.z*(1-.21f*dot(v,v)));
    col=mix(12.92f*col,1.055f*pow(col,float3(1.f/2.4f))-.055f,step(.0031308f,col));
    col+=float3((scatter(float2(id))-.5f)/255.f);
    dst.write(half4(half3(col),1),id);
}

struct DropVarying {
    float4 pos [[position]];
    float2 uv;
    float brightness;
};
vertex DropVarying rainVertex(uint id [[vertex_id]],constant Lens& u [[buffer(0)]],
                               const device Vertex* drops [[buffer(1)]]){
    // Model::quad fans its four corners into two triangles. Rebuild only the
    // image-plane normal to enforce an antialiased footprint at long range.
    uint base=id-id%6;
    float3 a=(drops[base].p.xyz+drops[base+1].p.xyz)*.5f-u.eye.xyz;
    float3 b=(drops[base+2].p.xyz+drops[base+5].p.xyz)*.5f-u.eye.xyz;
    constexpr float2 uv[6]={float2(-1,0),float2(1,0),float2(1,1),float2(-1,0),float2(1,1),float2(-1,1)};
    float2 tc=uv[id%6];
    float za=dot(a,u.front.xyz),zb=dot(b,u.front.xyz);
    float2 pa=float2(dot(a,u.right.xyz)/u.right.w,dot(a,u.up.xyz)/u.up.w);
    float2 pb=float2(dot(b,u.right.xyz)/u.right.w,dot(b,u.up.xyz)/u.up.w);
    float2 axis=(pb/max(.03f,zb)-pa/max(.03f,za))*u.size.xy;
    float2 side=float2(-axis.y,axis.x)/max(.0001f,length(axis));
    float z=mix(za,zb,tc.y);
    float r=length(drops[base+1].p.xyz-drops[base].p.xyz)*.5f;
    float pixels=clamp(r*u.size.x/(2.f*u.right.w*max(.04f,z)),.01f,2.1f);
    float halfWidth=1.04f+pixels*mix(1.f,.58f,tc.y);
    float2 xy=mix(pa,pb,tc.y)+tc.x*side*(halfWidth*2.f*z/u.size.xy);
    float alpha=fract(drops[id].n.w)*min(1.f,pixels*1.53f)*smoothstep(.65f,1.66f,z);
    return {float4(xy,u.eye.w,z),tc,alpha};
}
fragment half4 rainFragment(DropVarying sample [[stage_in]]){
    float end=smoothstep(0.f,.09f,sample.uv.y)*(1.f-smoothstep(.35f,1.f,sample.uv.y));
    float glow=exp(-sample.uv.x*sample.uv.x*4.7f);
    float opacity=sample.brightness*end*glow;
    return half4(.76h,.855h,.948h,half(opacity));
}
