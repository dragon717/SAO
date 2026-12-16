#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal;
using namespace raytracing;

constant float PI=3.141592654f;
constant uint MISS=0xffffffffu;
constexpr sampler wrapMap(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
constexpr sampler globe(coord::normalized,s_address::repeat,t_address::clamp_to_edge,filter::linear,mip_filter::linear);
struct Geometry {
    uint firstPoint,firstFace,vertices,triangles,weight,keys,delta,cutout;
};
struct Corner {float2 uv;half4 normal;half4 tint;};
struct Instance {
    float4 x,y,z;
    float4 dye;
    float4 address;
};
struct Paint {float4 color,emitter,layer,structure,tag;};
struct Lamp {float4 position,right,up,power;};
struct Camera {float4 origin,right,up,forward;};
struct Control {
    Camera start,end;
    float4 sun,sunlight,gate,climate,ground,output,sampling,options;
};
struct Set {
    instance_acceleration_structure tlas;
    device const packed_float3 *p;
    device const packed_uint3 *triangles;
    device const Corner *attrs;
    device const Instance *models;
    device const Paint *mats;
    device const Lamp *lamps;
    texture2d_array<float> pigment;
    texture2d_array<float> relief;
    texture2d<float> sunSky;
};
struct Intersection {
    uint id,face;
    float3 weights;
    float distance;
};
struct SurfaceHit {
    float3 p,albedo,n,g,glow;
    float roughness,metal,extent;
    int kind;
    uint instance;
};
kernel void samplePose(device const packed_float3 *bind [[buffer(0)]],
                       device packed_float3 *points [[buffer(1)]],
                       device const packed_float3 *deltas [[buffer(2)]],
                       device const float *coefficients [[buffer(3)]],
                       constant Geometry &g [[buffer(4)]],
                       uint i [[thread_position_in_grid]]) {
    float3 p=float3(bind[g.firstPoint+i]);
    for (uint j=0;j<g.keys;j++) {
        float u=coefficients[g.weight+j];
        if(abs(u)>1.e-6f)p+=float3(deltas[g.delta+i+j*g.vertices])*u;
    }
    points[g.firstPoint+i]=packed_float3(p);
}
float sq(float a){return a*a;}
float fifth(float a){return a*a*a*a*a;}
float3 unitVector(float3 v,float3 fallback){
    float q=dot(v,v);
    return q>1.e-17f?v*rsqrt(q):fallback;
}
uint wang(uint n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return n;
}
float randomScalar(uint key){return float(wang(key)>>8)*5.960464477539063e-8f;}
float2 disk(float2 u) {float a=u.y*2.f*PI;return sqrt(u.x)*float2(cos(a),sin(a));}
float2 r2(float j,float2 start){return fract(float2(.754877666f,.569840296f)*j+start);}
float noise3(float3 p){
    uint3 v=as_type<uint3>(int3(floor(p)));
    uint s=v.x+v.y*8849u+v.z*36551u;
    float3 f=fract(p);
    f=f*f*(3.f-2.f*f);
    return mix(mix(mix(randomScalar(s),randomScalar(s+1u),f.x),mix(randomScalar(s+8849u),randomScalar(s+8850u),f.x),f.y),
               mix(mix(randomScalar(s+36551u),randomScalar(s+36552u),f.x),mix(randomScalar(s+45400u),randomScalar(s+45401u),f.x),f.y),f.z);
}
float3x3 frame(float3 normal){
    float3 t=normalize(cross(abs(normal.z)>.91f?float3(1,0,0):float3(0,0,1),normal));
    return float3x3(t,cross(normal,t),normal);
}
float3x3 linear(Instance o){
    return transpose(float3x3(o.x.xyz,o.y.xyz,o.z.xyz));
}
float3 scaleNormal(float3x3 m,float3 n) {
    float3 d=float3(dot(m[0],m[0]),dot(m[1],m[1]),dot(m[2],m[2]));
    return m*(n/max(d,float3(.0000001f)));
}
float3 bary(float2 w) {return float3(1.f-w.x-w.y,w);}
float2 texel(Set s,uint corner,float3 w){
    return s.attrs[corner].uv*w.x+s.attrs[corner+1].uv*w.y+s.attrs[corner+2].uv*w.z;
}
float3 swatch(Set s,uint corner,float3 w){
    return float3(s.attrs[corner].tint.xyz)*w.x+float3(s.attrs[corner+1].tint.xyz)*w.y+float3(s.attrs[corner+2].tint.xyz)*w.z;
}
float2 transformUV(float2 uv,Paint m){
    float t=m.structure.w;
    float2 p=uv;
    if(abs(t)>.00001f)p=float2(cos(t)*uv.x-sin(t)*uv.y,sin(t)*uv.x+cos(t)*uv.y);
    p/=max(m.layer.xy,float2(.00001f));
    return float2(p.x,1.f-p.y);
}
Intersection reach(Set s,float3 origin,float3 direction,float near_t,float far_t,bool shadow) {
    intersection_params flags;
    flags.assume_geometry_type(geometry_type::triangle);
    flags.accept_any_intersection(shadow);
    ray path(origin,direction,near_t,far_t);
    intersection_query<instancing,triangle_data> query(path,s.tlas,shadow?2u:1u,flags);
    while(query.next()){
        uint i=query.get_candidate_instance_id();
        uint f=query.get_candidate_primitive_id()+uint(s.models[i].address.z);
        uint p=f*3;
        Paint m=s.mats[uint(s.attrs[p].normal.w)];
        bool open=m.tag.x>.0f;
        if(open){
            float3 w=bary(query.get_candidate_triangle_barycentric_coord());
            float2 uv=texel(s,p,w);uv.y=1.-uv.y;
            float opacity=s.pigment.sample(wrapMap,uv,uint(m.layer.z),level(.0f)).a;
            if(opacity<m.tag.x)continue;
        }
        query.commit_triangle_intersection();
    }
    if(query.get_committed_intersection_type()==intersection_type::none)return Intersection{MISS,MISS,float3(0),far_t};
    uint index=query.get_committed_instance_id();
    return Intersection{index,query.get_committed_primitive_id()+uint(s.models[index].address.z),
                        bary(query.get_committed_triangle_barycentric_coord()),query.get_committed_distance()};
}
bool hidden(Set s,float3 p,float3 d,float bias,float far) {
    return reach(s,p,d,bias,far,true).id!=MISS;
}
float3 sky(Set s,constant Control &cfg,float3 d,float mip) {
    float2 uv=float2(.5f-(atan2(d.y,d.x)+cfg.climate.w)*.5f/PI,acos(clamp(d.z,-1.f,1.f))/PI);
    float3 beam=s.sunSky.sample(globe,uv,level(mip)).rgb;
    return min(mix(float3(.29,.296,.289),beam,smoothstep(-.216f,.017f,d.z)),float3(3.61f))*cfg.climate.x;
}
inline float3 tangentNormal(float3 n,float3 t,float3 b,float2 slope) {
    return unitVector(n*sqrt(max(.121f,1.f-dot(slope,slope)))+t*slope.x+b*slope.y,n);
}
float3 drawNormal(float3 n,float3 e1,float3 e2,float2 t1,float2 t2,float det,float2 map) {
    float3 xu=(e1*t2.y-e2*t1.y)*sign(det);
    float3 b=unitVector(cross(n,xu),float3(.0f,1.f,.0f));
    return tangentNormal(n,cross(b,n),b*sign(det),map);
}
float3 scatter(float3 diffuse,float metal,float roughness,float3 n,float3 v,float3 l) {
    float3 h=unitVector(v+l,n);
    float nl=saturate(dot(n,l)),nv=max(.009f,dot(n,v)),nh=saturate(dot(n,h)),lh=saturate(dot(l,h));
    float a2=sq(max(.0169f,sq(roughness)));
    float D=a2/(PI*sq(1.f+(a2-1.f)*nh*nh));
    float V=.5f/max(.00001f,nl*sqrt(nv*nv*(1.f-a2)+a2)+nv*sqrt(nl*nl*(1.f-a2)+a2));
    float3 f0=mix(float3(.039f),diffuse,metal);
    float3 F=f0+(1.f-f0)*fifth(1.f-lh);
    return ((1.-metal)*diffuse*(1.-F)/PI+F*D*V)*nl;
}
Camera shutter(constant Control &c,float u) {
    Camera a=c.start,b=c.end;
    return Camera{mix(a.origin,b.origin,u),mix(a.right,b.right,u),mix(a.up,b.up,u),mix(a.forward,b.forward,u)};
}

float3 atmosphere(float3 L,float3 rd,float distance,constant Control &cfg) {
    float haze=cfg.climate.y;
    float mu=saturate(dot(rd,cfg.sun.xyz));
    float glow=sq(mu)*sq(mu);
    float3 air=mix(float3(.483,.618,.823),float3(.86,.826,.789),glow);
    air+=float3(.727,.538,.318)*pow(mu,23.1f);
    if(cfg.gate.w==11.f){
        // The sunlit, drier high terraces sit above the ground mist.
        float top=cfg.start.origin.z+rd.z*distance;
        float strata=1.f-smoothstep(7.f,34.f,top);
        float humidity=noise3((cfg.start.origin.xyz+rd*min(distance,541.f))*.0164f);
        haze*=.716f+.273f*strata+.213f*humidity;
        air=mix(air,float3(.569f,.611f,.629f),.417f);
    }
    float3 T=exp(-min(distance,14000.f)*haze*float3(.783,.953,1.12));
    return L*T+(1.f-T)*air;
}
float3 broadDay(Set s,constant Control &cfg,float3 d,float3 eye) {
    float3 clear=sky(s,cfg,d,.76f);
    float sun=saturate(dot(d,cfg.sun.xyz));
    clear+=float3(1.,.921,.738)*(pow(sun,71.f)*.511f+21.f*pow(sun,5432.f));
    float3 mist=mix(float3(.663,.752,.873),float3(.923,.891,.823),pow(saturate(dot(d,cfg.sun.xyz)),4.5f));
    return mix(mist,clear,smoothstep(.011f,.481f,d.z));
}
float3 underside(float3 p,float3 d,float3 tint,float length,constant Control &cfg) {
    float cloud=.64f*noise3(.0061f*p)+.264f*noise3(.0167f*p)+.112f*noise3(.055f*p);
    float3 scattering=mix(float3(.341,.529,.795),float3(1.114,1.196,1.343),smoothstep(.241,.726,cloud));
    float3 steel=float3(.471,.619,.757)*tint;
    float weight=smoothstep(71.,481.,length);
    float3 result=mix(steel+scattering*.26f,scattering,mix(.006f,.917f,weight));
    // The 100 m ceiling recedes in grazing rays. Its beams dissolve into the horizon
    // before their projected spacing falls below the lens resolution.
    float far=smoothstep(257.f,907.f,length);
    float3 azimuth=d*3.974f+float3(3.147f+cfg.climate.z*.001f,1.62f,.31f);
    float billow=noise3(azimuth)+.41f*noise3(azimuth*2.31f)+.221f*noise3(azimuth*5.32f);
    float3 horizon=mix(float3(.663,.752,.873),float3(.923,.891,.823),pow(saturate(dot(d,cfg.sun.xyz)),4.5f));
    float3 plume=mix(float3(.258,.452,.707),float3(1.37,1.19,.926),smoothstep(.583f,1.084f,billow));
    horizon=mix(horizon,plume,smoothstep(-.019f,.271f,d.z)*.717f);
    result=mix(result,horizon,far);
    float orientation=saturate(dot(d,cfg.sun.xyz));
    result+=float3(.85,.542,.371)*pow(orientation,31.f);
    if(cfg.gate.w==11.f){
        // Scattered daylight falls away at the load-bearing ring of the labyrinth.
        float2 local=p.xy-float2(0.f,9636.f);
        float r=sqrt(dot(local,local));
        float theta=atan2(local.y,local.x);
        float rib=1.f-smoothstep(.019f,.051f,abs(fract(theta*15.2788745f+.5f)-.5f));
        float bay=1.f-smoothstep(.16f,.74f,abs(fract(r*.058f+.5f)-.5f));
        float steel=smoothstep(216.f,376.f,r+16.f*cloud);
        float copper=clamp(.48f+.321f*cloud+.341f*noise3(p*.114f),.15f,1.f);
        float3 near=(float3(.154f,.181f,.196f)+float3(.227f,.211f,.158f)*copper)*(.917f-.28f*rib-.058f*bay);
        float scatter=smoothstep(39.f,341.f,length)*.673f;
        result=mix(mix(near,result,scatter),result,steel);
    }
    return result;
}
float3 clothPattern(float3 base,int kind,float3 p,float2 tex,float footprint){
    float n=noise3(float3(tex*7.44f,p.z*2.f))+.239f*noise3(p*77.1f);
    float3 fibre=base*(.45f+.72f*n);
    if(kind==15){
        float2 loc=(tex-float2(.5,.44))*float2(1.,2.93);
        float r=length(loc);
        float seam=max(1.f-smoothstep(.003f,.014f,abs(r-.285f)),1.f-smoothstep(.002f,.0091f,abs(r-.325f)));
        seam=max(seam,1.f-smoothstep(.006f,.024f,abs(dot(abs(loc),float2(2.51,1.))-.509f)));
        seam=max(seam,1.f-smoothstep(.009f,.018f,abs(abs(loc.x)-.439f)));
        fibre=mix(fibre,float3(.601,.327,.086)*(.36f+n),seam);
    }
    float strands=.7f+.3f*sin(tex.x*3712.f+.31f*n)*cos(tex.y*4211.f+.57f*n);
    return fibre*mix(strands,.863f,smoothstep(.00031f,.00231f,footprint));
}
// Distance to the nearest submerged plinth, in the bridge's local frame.
float3 causeway(float2 p) {
    float2 axis=float2(.881862f,.471509f);
    float2 transverse=float2(-axis.y,axis.x);
    float2 rel=p-float2(904.f,1823.f);
    float u=dot(rel,axis);
    float bay=clamp(round(u/11.26f),-2.f,5.f);
    float2 q=float2(u-bay*11.26f,dot(rel,transverse));
    float2 r=abs(q)-float2(1.439f,2.07f);
    float2 edge=max(r,0.f);
    float dist=length(edge)+min(max(r.x,r.y),0.f);
    float2 normal=sign(q)*(dot(edge,edge)>.000001f?normalize(edge):(r.x>r.y?float2(1.,0.):float2(0.,1.)));
    return float3(dist,axis*normal.x+transverse*normal.y);
}
SurfaceHit surfaceAt(Set s,constant Control &cfg,Intersection hit,float3 p,float3 d,float diameter) {
    Instance o=s.models[hit.id];
    uint index=hit.face*3;
    uint3 ids=uint3(s.triangles[hit.face])+uint(o.address.y);
    float3x3 mat=linear(o);
    float3 a=float3(s.p[ids.x]),b=float3(s.p[ids.y]),c=float3(s.p[ids.z]);
    float3 e1=mat*(b-a),e2=mat*(c-a);
    float3 crossE=cross(e1,e2);
    float3 gn=unitVector(crossE,-d);
    if(dot(gn,d)>.0f)gn=-gn;
    float3 w=hit.weights;
    Corner A=s.attrs[index],B=s.attrs[index+1],C=s.attrs[index+2];
    float3 smoothNormal=float3(A.normal.xyz)*w.x+float3(B.normal.xyz)*w.y+float3(C.normal.xyz)*w.z;
    float3 n=unitVector(scaleNormal(mat,smoothNormal),gn);
    if(dot(n,gn)<0.f)n=-n;
    if(dot(n,gn)<.5f)n=unitVector(n+.719f*gn,gn);
    float3 local=a*w.x+b*w.y+c*w.z;
    float3 dye=swatch(s,index,w);
    Paint m=s.mats[uint(A.normal.w)];
    int kind=int(m.structure.x);
    uint layer=uint(m.layer.z);
    float2 uv=A.uv*w.x+B.uv*w.y+C.uv*w.z;
    float2 slope1=(B.uv-A.uv)/m.layer.xy,slope2=(C.uv-A.uv)/m.layer.xy;
    float det=slope1.x*slope2.y-slope2.x*slope1.y;
    float incidence=max(.05f,-dot(gn,d));
    float lod=clamp(log2(max(1.f,diameter*float(s.pigment.get_width())*sqrt(abs(det)/max(length(crossE)*incidence,.0000001f))))-.726f,.0f,10.f);
    float2 st=transformUV(uv,m);
    float4 colour=s.pigment.sample(wrapMap,st,layer,level(lod));
    float4 normalMap=s.relief.sample(wrapMap,st,layer,level(lod));
    float3 base=m.color.rgb*colour.rgb*dye;
    float metal=m.layer.w;
    float rough=m.color.w*normalMap.z;
    float3 glow=m.emitter.rgb*dye*m.emitter.w;
    float2 relief=(normalMap.xy*2.f-1.f)*m.structure.y;
    if(kind==1 || kind==2){
        float stain=.693f*noise3(p*.634f)+.23f*noise3(p*2.67f)+.109f*noise3(p*8.7f);
        float weather=noise3(p*float3(3.2f,3.2f,.723f));
        float3 patina=mix(float3(.234,.166,.107),float3(1.126,1.07,.996),smoothstep(.193f,.761f,stain));
        base*=mix(float3(1.),patina,m.structure.z);
        base*=.861f+.263f*weather;
        // In world metres, follow the ground line and gravity rather than the
        // edges of an atlas tile. Geometry derivatives attenuate the finest scale.
        if(m.tag.z>.5f) {
            const float role=m.tag.z;
            float patch=noise3(p*float3(.136f,.136f,.262f));
            float run=noise3(p*float3(3.716f,4.57f,.52f)+.6f*weather);
            float grit=mix(.5f,noise3(p*29.91f),1.f-smoothstep(.013f,.061f,diameter));
            float furrow=1.f-smoothstep(.242f,.573f,normalMap.w);
            float motes=stain*.29f+.21f*weather+.19f*run+.19f*patch+.12f*grit;
            float foot=1.f-smoothstep(.034f,.29f+.48f*run+1.11f*patch,p.z);
            float wash=smoothstep(.484f,.75f,motes+.128f*run-.043f);
            if(role==1.f){
                // Lime below cornices and streaks that darken narrow joints.
                float veil=smoothstep(.556f,.73f,motes+.054f*furrow);
                base=mix(base,base*.764f+float3(.076f,.073f,.058f),veil);
                base*=1.f-.136f*wash-.106f*furrow*patch;
                float growth=foot*smoothstep(.337f,.624f,motes+.094f*furrow);
                base=mix(base,base*float3(.283f,.431f,.227f)+float3(.014f,.023f,.006f),growth*.82f);
                rough=mix(rough,.389f,.57f*growth);
                relief*=1.f+.169f*growth;
            }else if(role==2.f){
                // Group firing colour by the original roof instance.
                float kiln=randomScalar(hit.id*311u+53u);
                float north=saturate(.47f+.48f*gn.y-.381f*gn.x);
                base*=mix(float3(.611f,.591f,.567f),float3(1.269f,1.123f,.921f),kiln);
                float moss=smoothstep(.548f,.693f,motes+.086f*north+.027f*furrow);
                base=mix(base,base*float3(.449f,.626f,.488f)+float3(.012f,.026f,.009f),moss*.817f);
                rough=mix(rough,.823f,.24f*moss);
            }else if(role==3.f){
                float runoff=smoothstep(.574f,.74f,.432f*run+.208f*weather+.244f*patch+.116f*grit);
                float pit=smoothstep(.594f,.735f,motes+.068f*furrow+.057f*foot);
                base=mix(base,base*float3(1.697f,.821f,.612f)+float3(.029f,.008f,.002f),pit*.839f);
                base*=1.04f-.312f*runoff;
                metal*=1.f-pit*.779f;
                rough=mix(rough,.739f,pit*.8f);
            }else{
                base*=mix(float3(.584f,.482f,.355f),float3(1.106f,1.115f,1.177f),.9f*wash+.1f*grit);
                base*=1.f-.326f*foot;
            }
        }
        if(kind==2){
            float moist=1.f-smoothstep(.461f,.578f,stain+.12f*noise3(p*5.9f));
            rough=mix(rough,.163f,.857f*moist);
            base*=1.f-.463f*moist;
            relief*=1.f-.443f*moist;
        }
        if(diameter<.027f){
            float stepUV=1.f/float(s.relief.get_width());
            float2 diff=float2(s.relief.sample(wrapMap,st+float2(stepUV,0),layer,level(lod)).w,
                               s.relief.sample(wrapMap,st-float2(0,stepUV),layer,level(lod)).w)-normalMap.ww;
            relief-=diff*.85f;
        }
    }else if(kind>=3&&kind<=6){
        float variation=randomScalar(hit.id*31337u);
        base*=o.dye.rgb*(.756f+.419f*variation);
        if(kind==4){
            rough=max(.567f,rough);metal=0.f;
            base*=mix(float3(.831,.941,.773),float3(1.073,.986,.618),variation);
            glow=base*.038f;
        }else if(kind==5){
            float3 originSeed=float3(variation,randomScalar(hit.id+56u),randomScalar(hit.id+118u));
            float3 coord=local+.041f*originSeed;
            float r=.67f*noise3(coord*67.6f)+.33f*noise3(coord*173.f);
            float orange=smoothstep(.369f,.762f,r);
            float pores=noise3(local*1297.f);
            float3 blush=mix(float3(.683,.541,.461),float3(1.116,1.071,.993),orange);
            base*=blush*mix(.881f,1.07f,pores);
            if(m.tag.y==1.f) {
                // Russet, sun-facing blush and lenticels are independent of the skin scan.
                // Ripening follows the cultivar rather than the fruit's world-space height.
                float mottled=noise3(coord*28.f);
                float streak=noise3(coord*float3(246.f,226.f,31.71f));
                float red=smoothstep(.259f,.673f,.71f*mottled+.29f*streak);
                float rosy=originSeed.z;
                float richness=sqrt(max(.00001f,dot(base,float3(.6f,.29f,.11f))));
                float3 yellow=mix(float3(.293f,.227f,.037f),float3(.611f,.319f,.057f),red)*dye;
                float3 ochre=mix(float3(.096f,.113f,.017f),float3(.71f,.247f,.041f),red)*dye;
                float3 body=mix(yellow,ochre,smoothstep(.417f,.821f,originSeed.y));
                float ripeness=rosy>.774f?.837f-.692f*red:.097f+.031f*streak;
                if(rosy>.924f)ripeness=.893f-.227f*red;
                base=mix(base,body*(.416f+1.493f*richness),ripeness);
                float bruised=smoothstep(.658f,.844f,.71f*noise3(coord*49.2f)+.29f*noise3(coord*217.f));
                base*=mix(float3(1.f),float3(.326f,.333f,.231f),bruised);
                base=mix(base,float3(.418,.19,.047)*dye,smoothstep(.787f,.939f,pores)*.691f);
                float scabs=smoothstep(.717f,.937f,.57f*noise3(coord*228.f)+.43f*pores);
                base*=1.f-.46f*scabs;
                rough=clamp(rough+.313f*bruised+.346f*scabs-.191f*red,.217f,.87f);
            }
            float weather=.55f*noise3(coord*144.f)+.31f*noise3(coord*521.f)+.14f*noise3(coord*1217.f);
            base*=.876f+.25f*weather;
            rough=.249f*rough+.203f+.171f*r+.164f*originSeed.x;
            if(m.tag.y==1.f){
                float bloom=noise3(coord*75.3f)*.615f+.24f*noise3(coord*210.f)+.145f*noise3(coord*666.f);
                float patina=.54f*noise3(coord*23.f)+.21f*noise3(coord*84.f)+.25f*bloom;
                float swab=smoothstep(.637f,.821f,patina+.174f*originSeed.x);
                rough=clamp(rough+.153f+.347f*(bloom-.476f)+.229f*(originSeed.y-.54f)-.249f*swab,.282f,.827f);
                float scurf=smoothstep(.62f,.844f,.64f*weather+.29f*noise3(coord*398.f)+.16f*originSeed.x);
                base*=mix(float3(1.f),float3(.429f,.392f,.311f),scurf);
                base+=.009f*float3(.98f,.774f,.316f)*smoothstep(.41f,.67f,patina);
                rough+=scurf*.071f;
                glow=base*float3(.027f,.009f,.002f)*saturate(.71f-dot(gn,cfg.sun.xyz));
            }
            if(m.tag.y==2.f){
                float fiber=noise3(local*float3(1063.f,1184.f,121.f));
                base*=mix(float3(.673,.591,.497),float3(1.211,1.263,1.167),smoothstep(.13f,.87f,fiber));
                rough+=.146f+.117f*weather;
                relief.x+=.20f*(fiber-.419f);
            }
            if(m.tag.y==3.f){
                base*=mix(float3(.691,.496,.362),float3(1.19,1.06,.993),smoothstep(.17f,.617f,weather));
                rough+=.083f;
            }
            relief*=.71f;
            relief.x+=(pores-.5f)*.067f;
            relief.y+=(noise3(local*1354.f)-.5f)*.073f;
        }else if(kind==6){
            float weft=noise3(local*float3(343.f,372.f,1873.f));
            float bark=.67f*noise3(local*float3(7.f,173.f,397.f))+.33f*noise3(local*1717.f);
            rough=clamp(rough*.61f+.321f+.253f*bark,.587f,.947f);
            float reed=noise3(local*float3(9.f,11.f,221.f));
            float scuffed=noise3(local*float3(51.f,114.f,51.f));
            base*=.61f+.527f*noise3(p*17.4);
            base*=mix(float3(.49f,.423f,.394f),float3(1.276f,1.19f,1.046f),smoothstep(.179f,.843f,reed));
            if(bark>.73f && scuffed>.419f)base+=float3(.047f,.031f,.016f);
            base*=mix(float3(.39,.246,.117),float3(1.51,1.36,1.12),.27f*weft+.73f*bark);
            relief+=float2((weft-.47f)*.27f,(bark-.51f)*.32f);
        }
    }else if(kind==7){
        float head=smoothstep(1.41f,1.589f,local.z);
        float wool=1.f-head+.61f*smoothstep(1.63f,1.743f,local.z);
        float gray=dot(base,float3(.263,.582,.155));
        base=mix(float3(gray),base,.672f);
        if(base.g>base.r*1.23f && base.g>base.b*1.29f)base=mix(base,float3(gray)*o.dye.rgb*1.67f,.79f);
        float3 dyeing=o.dye.rgb;
        float key=max(.044f,max(dyeing.r,max(dyeing.g,dyeing.b)));
        float3 indigo=clamp((dyeing/key-.53f)*1.586f+.53f,.083f,1.1f);
        // Garments keep their seam texture, but each dyer's bath has a different hue.
        float pigment=smoothstep(.11f,.49f,local.z)*(1.f-smoothstep(1.26f,1.54f,local.z));
        float cloth=dot(base,float3(.387f,.49f,.123f));
        base=mix(base,(cloth+.006f)*(indigo+.123f),pigment*.693f);
        base*=mix(float3(1.),dyeing*.823f+.206f,.751f*wool);
        base*=.72f+.326f*noise3(local*9.32f);
        rough=clamp(rough+.194f,.47f,.931f);
        metal=.189f;
    }else if(kind==8){
        float field=.593f*noise3(p*.00737f)+.311f*noise3(p*.0241f)+.12f*noise3(p*.119f);
        float clumps=.74f*noise3(p*.154f)+.26f*noise3(p*.51f);
        float3 moss=mix(float3(.148,.273,.086),float3(.618,.665,.221),smoothstep(.21f,.77f,clumps));
        float3 wheat=mix(float3(.318,.521,.267),float3(1.013,.847,.442),smoothstep(.291f,.873f,field));
        float mip=clamp(log2(max(1.f,diameter*float(s.pigment.get_width())/2.37f))-.27f,.0f,10.f);
        float2 v=uv*float2(1.,-1.);
        float3 pasture=s.pigment.sample(wrapMap,v*.381f,uint(cfg.ground.x),level(mip)).rgb;
        float3 far=s.pigment.sample(wrapMap,v*.0612f,uint(cfg.ground.y),level(max(.0f,mip-2.6f))).rgb;
        float3 track=s.pigment.sample(wrapMap,v*.446f,uint(cfg.ground.z),level(mip)).rgb;
        float3 crags=s.pigment.sample(wrapMap,v*.213f,uint(cfg.ground.w),level(max(.0f,mip-.97f))).rgb;
        float3 grass=mix(pasture*moss,far,.39f)*wheat*float3(1.47,1.63,1.13);
        float parcel=noise3(p*float3(.052,.027,.081))+.39f*noise3(p*.24f);
        float stem=.37f*noise3(p*float3(6.16,3.6,2.46))+.63f*noise3(p*float3(.729,1.3,.956));
        grass*=mix(float3(.439,.627,.439),float3(1.35,1.153,.784),smoothstep(.174f,1.1f,parcel));
        grass*=.772f+.667f*stem;
        if(cfg.gate.w==8.f){
            float2 rel=p.xy-float2(-73.,532.);
            float along=dot(rel,float2(.789,.615));
            float lateral=dot(rel,float2(.615,-.789))-4.1f-12.91f*sin(along*.0276f)-8.41f*sin(along*.0437f)-1.411f*cos(along*.096f);
            float brush=.76f*noise3(p*.734f)+.34f*noise3(p*3.418f)+.67f*noise3(p*.255f)-.164f;
            float foot=1.f-smoothstep(1.23f,2.85f,abs(lateral)+brush-.59f);
            float rut=1.f-smoothstep(.031f,.396f,abs(abs(lateral)-.794f)+.11f*(brush-.5f));
            float wear=foot*(.43f+.28f*brush)+(.271f+.28f*clumps)*rut;
            wear*=mix(.53f,1.12f,smoothstep(.174f,.789f,noise3(p*.327f)+.13f*brush));
            float active=smoothstep(9.f,29.f,along)*(1.f-smoothstep(291.f,548.f,along));
            dye.r=1.f-saturate(wear*active);
            track*=.751f+.279f*brush;
        }
        if(cfg.gate.w==11.f){
            float grain=sin(15.1f*p.x+.97f*noise3(p*.23f)+.616f*p.y);
            grass*=1.f+grain*(cfg.sunlight.w>1.5f?.036f:.126f)*(1.f-smoothstep(.14f,.43f,diameter));
        }
        grass*=.616f+.632f*clumps;
        base=mix(mix(track*float3(1.43,1.294,1.02),grass,dye.r),crags,dye.g);
        float3 nx=s.relief.sample(wrapMap,v*.381f,uint(cfg.ground.x),level(mip)).xyz;
        float3 tx=s.relief.sample(wrapMap,v*.446f,uint(cfg.ground.z),level(mip)).xyz;
        relief=.82f*(mix(tx.xy,nx.xy,dye.r)*2.f-1.f);
        rough=mix(.271f,.897f,dye.b);
        if(cfg.gate.w==10.f && cfg.options.w>4.5f){
            // The lake has two separate transition lines: soluble salt at the historic
            // water mark and wave-polished sand further down. Both break across swales.
            uint layer0=uint(cfg.options.z);
            float2 soilPos=p.xy-float2(934.f,1879.f);
            float section=.43f*noise3(p*.141f)+.32f*noise3(p*.376f)+.25f*noise3(p*.793f);
            float cracked=.67f*noise3(p*1.94f)+.26f*noise3(p*6.913f)+.113f*noise3(p*13.73f);
            float tide=p.z-3.f+(section-.5f)*.711f+(cracked-.5f)*.193f;
            float dune=1.f-smoothstep(.071f,1.26f,tide);
            float mossy=smoothstep(.114f,.662f,section+.31f*(field-.53f));
            float exposure=smoothstep(.27f,.74f,clumps+.27f*cracked-.071f);
            float wetland=1.f-smoothstep(-.063f,.43f,tide);
            float2 stream=soilPos*float2(.0447f,-.0447f);
            float3 rock=s.pigment.sample(wrapMap,stream,layer0,level(max(.0f,mip-2.91f))).rgb;
            float3 mud=s.pigment.sample(wrapMap,stream*2.731f,layer0+1,level(max(.0f,mip-1.73f))).rgb;
            float3 leaves=s.pigment.sample(wrapMap,stream*7.391f,layer0+2,level(max(.0f,mip-.39f))).rgb;
            float3 turf=s.pigment.sample(wrapMap,stream*11.14f,layer0+3,level(mip)).rgb;
            float3 strata=s.pigment.sample(wrapMap,stream*.412f,layer0+4,level(max(.0f,mip-4.37f))).rgb;
            float3 alluvium=mix(rock*.88f+strata*.27f,mud*float3(.79f,.696f,.547f),mossy);
            float3 grove=mix(leaves*float3(.71f,.73f,.61f),turf*float3(.816f,1.039f,.663f),exposure);
            float3 green=mix(grass,grove,.41f+.276f*mossy);
            green*=.637f+.64f*cracked;
            // Upper ground has sheltered patches of humus below a broken canopy.
            base=mix(green,alluvium,dune)*(.806f+.413f*section);
            base=mix(base,rock*(.691f+.634f*strata),dye.g);
            base*=1.f-.43f*wetland;
            float2 dirt=s.relief.sample(wrapMap,stream*2.731f,layer0+1,level(max(.0f,mip-1.61f))).rg;
            relief=mix(relief,.842f*(dirt*2.f-1.f),dune);
            rough=mix(.86f,.263f,wetland);
        }
        layer=1;
    }else if(kind==9){
        base*=mix(float3(.46,.58,.56),float3(1.,.993,.942),smoothstep(.179f,.73f,noise3(p*.62f)));
        rough=.663f;
        if(cfg.sunlight.w>1.5f) {
            float scale=cfg.gate.w==11.f?1.f:smoothstep(8.f,21.f,dot(p.xy-float2(-73.,532.),float2(.789,.615)));
            float soil=noise3(p*.051f);
            float wind=noise3((p+float3(7.f,-4.f,3.f)*soil)*.179f);
            float cut=.541f*wind+.269f*soil+.19f*noise3(p*.711f);
            float light=smoothstep(.381f,.66f,cut);
            float3 straw=mix(float3(.407f,.587f,.364f),float3(1.417f,1.163f,.846f),light);
            base*=mix(float3(1.f),straw,scale);
            rough=mix(rough,.467f+.35f*cut,scale);
        }
        glow=.036f*base;
    }else if(kind==10){
        glow=underside(p,d,dye,hit.distance,cfg);base=0.f;
    }else if(kind==11){
        float t=cfg.climate.z;
        // Finite, wind-aligned gravity/capillary components. Angular frequency follows
        // the deep-water dispersion relation. Local fetch varies over the lake.
        float2 v=p.xy-float2(904.f,1823.f);
        float gust=noise3(float3(v*.084f+t*float2(.049f,-.031f),t*.063f));
        float2 wave=v+.08f*float2(noise3(float3(v*.83f,t*.39f)),noise3(float3(v*.51f,t*.519f)));
        float2 normal=0.f;
        for(int j=0;j<14;j++){
            uint seed=3191u+uint(j)*9007u;
            float k=1.69f*pow(1.39f,float(j))*(.847f+.313f*randomScalar(seed));
            float yaw=.412f+1.91f*(randomScalar(seed+13u)-.5f)+(j%4==0?-1.47f:.0f);
            float2 dir=float2(cos(yaw),sin(yaw));
            float omega=sqrt(9.81f*k+.000073f*k*k*k);
            float phase=dot(wave,dir)*k-omega*t+6.28f*randomScalar(seed+2u);
            float amplitude=(.007f+.007f*randomScalar(seed+5u))*(1.f-smoothstep(1.63f,5.817f,diameter*k));
            normal+=dir*amplitude*(cos(phase)+.211f*cos(phase*2.f));
        }
        float3 seaCell=float3(v*.031f+float2(.027f,-.041f)*t,.032f*t);
        float eddy=noise3(seaCell);
        float crossWind=dot(v,float2(1.036f,2.586f))+t*5.193f-1.043f*noise3(seaCell*3.17f);
        normal+=float2(.003f,.009f)*sin(crossWind)*(.317f+.839f*eddy);
        normal*=.169f+.717f*gust+.419f*eddy;
        float roll=1.763f*(eddy-.481f)+.54f*(gust-.5f);
        normal=float2(normal.x*cos(roll)-normal.y*sin(roll),normal.x*sin(roll)+normal.y*cos(roll));
        float3 foot=causeway(p.xy);
        if(foot.x<4.84f){
            float rim=max(0.f,foot.x);
            float ripple=sin(rim*21.3f-t*12.74f+2.6f*noise3(p*1.53f));
            float slow=sin(rim*7.16f-t*6.83f+1.9f*noise3(p*2.1f));
            normal+=foot.yz*(.027f*ripple+.012f*slow)*exp(-.713f*rim);
            normal+=.041f*foot.yz*(1.f-smoothstep(.0f,.104f,rim));
        }
        n=normalize(float3(normal,1.));
        base=float3(.013,.057,.054);rough=.137f;metal=.0f;
    }else if(kind==12){
        base=float3(.043,.186,.235)*(.87f+.14f*dye);
        float rho=noise3(local*21.37f);
        rough=.041f+rho*.026f;metal=.131f;
        n=unitVector(gn+(float3(noise3(local*7.),noise3(local*9.),rho)-.5f)*.0067f,gn);
        glow=float3(.037,.321,.437)*(.078f+.167f*noise3(local*8.33f));
    }else if(kind==13){
        base=float3(.046,.059,.066);rough=.073f;metal=.29f;
    }else if(kind==14){
        rough=.125f+.21f*noise3(local*2.617f);
        n=unitVector(gn+.037f*(float3(noise3(p*1.93f),noise3(p*2.54f),noise3(p*4.39f))-.5f),gn);
        if(cfg.gate.w==5.f){
            float frost=noise3(p*17.71f)+.237f*noise3(p*64.17f);
            float drip=noise3(p*float3(27.86f,47.12f,1.142f));
            float film=clamp(.536f*frost+.529f*drip,.0f,1.f);
            base*=.41f+film;
            rough+=.127f*film;
            n=unitVector(n+(.021f+.083f*film)*float3(frost-.723f,film-.473f,drip-.453f),n);
        }
    }else if(kind==15 || kind==16){
        if(m.tag.y<1.5f)base=clothPattern(base,kind,p,uv,diameter);
        else {
            float fuzz=noise3(float3(uv*879.f,1.4f));
            float aged=noise3(float3(uv*12.f,3.1f))+.27f*noise3(float3(uv*33.7f,11.71f));
            base*=mix(float3(.581,.438,.36),float3(1.119,1.143,1.106),smoothstep(.231f,.817f,aged));
            base*=.71f+.491f*fuzz;
            relief*=.861f;
            float velvet=fifth(1.f-saturate(-dot(n,d)));
            glow=base*velvet*.361f;
        }
        rough=.831f;
    }else if(kind==17){
        float worn=noise3(p*32.78f)+.429f*noise3(local*231.f)+.173f*noise3(p*911.f);
        float rim=smoothstep(.313f,1.157f,worn);
        float old=clamp(.613f*normalMap.z+.431f*noise3(p*float3(171.2f,141.3f,47.2f)),.0f,1.f);
        base=mix(float3(.103,.041,.012),float3(.546,.276,.085),rim);
        float oxidation=smoothstep(.623f,.867f,.568f*old+.72f*noise3(p*17.3f));
        float3 plated=mix(float3(.167f,.051f,.013f),float3(.719f,.368f,.064f),colour.r);
        base=mix(base,plated,.33f)*(.76f+.511f*old);
        base=mix(base,float3(.034f,.052f,.047f),.663f*oxidation);
        rough=.429f-.264f*rim+.094f*old+.152f*oxidation;
        metal=.914f-.29f*oxidation;
        n=unitVector(n+.033f*(float3(worn,noise3(p*73.),noise3(p*137.))-.678f),n);
    }else if(kind==18){
        float speck=noise3(p*21.391f);
        base=mix(float3(.287,.101,.03),float3(1.,.78,.392),speck);
        glow=base*.976;rough=.25f;
    }else if(kind==19){
        float sugar=noise3(local*815.f)+.33f*noise3(local*547.f);
        glow=base*float3(.347,.124,.069)*saturate(.775f+dot(d,n));
        base*=.617f+.72f*sugar;
        rough=.197f+.067f*sugar;
        n=unitVector(n+.055f*float3(sugar-.67f,noise3(local*1491.f)-.5f,0.f),n);
    }else if(kind==20){
        float glaze=noise3(p*131.f)*.64f+.32f*noise3(p*31.f);
        float pit=noise3(local*326.f);
        base*=mix(float3(.26,.193,.112),float3(.831,.763,.67),smoothstep(.167f,.71f,glaze));
        base*=1.f-.513f*smoothstep(.748f,.874f,pit);
        rough=.243f+.264f*glaze;
        n=unitVector(n+float3(.037f*glaze,.019f*pit,.0f),n);
    }else if(kind==21){
        base*=.811f+.15f*noise3(p*916.f);
        n=unitVector(n+float3(.068f*noise3(p*617.f),.051f*noise3(p*423.f),.0f),n);
    }else if(kind==22){
        float speck=noise3(local*1457.f);
        float papilla=noise3(float3(uv*float2(61.f,18.f),5.74f));
        rough=.464f+.136f*speck+.147f*papilla;
        base*=.63f+.46f*papilla+.313f*speck;
        glow=base*float3(.043f,.083f,.011f);
        n=unitVector(n+float3(speck-.5f,papilla-.5f,.0f)*.071f,n);
    }else if(kind==23){
        float fibre=noise3(local*float3(2674.f,1804.f,133.f));
        base*=.437f+.89f*fibre;
        rough=.661f+.227f*fibre;
    }else if(m.emitter.w<.01f){
        float grain=noise3(p*(metal>.324f?28.f:12.4f));
        base*=.621f+.516f*grain;
        rough=clamp(rough+.243f*(grain-.45f),.069f,.97f);
    }
    if(cfg.gate.w==10.f && kind!=11 && kind!=4 && kind!=9 && kind!=10 && p.z<5.6f){
        float edge=3.094f+.136f*noise3(p*2.76f)+.044f*noise3(p*23.f);
        float wet=1.f-smoothstep(-.14f,.311f,p.z-edge);
        float moss=(1.f-smoothstep(.071f,.441f,abs(p.z-edge-.29f)))*
                   smoothstep(.31f,.87f,noise3(p*3.72f)+.23f*noise3(p*31.f));
        base=mix(base,base*float3(.67f,.741f,.51f)+float3(.018f,.032f,.005f),moss);
        base*=1.f-wet*.426f;
        rough=mix(rough,.179f,.86f*wet);
    }
    if(cfg.gate.w==11.f && p.y>9447.f && kind==1){
        // Oxidation and black rain streaks run from ledges down the metal sheathing.
        float3 q=float3(p.x,p.y-9636.f,p.z);
        float stain=noise3(q*float3(.981f,.971f,.071f));
        float block=noise3(q*.067f)+.161f*noise3(q*.397f);
        float drip=stain*.427f+.41f*block+.162f*noise3(q*float3(4.1f,3.81f,.32f));
        float growth=1.-smoothstep(.0f,12.f,p.z-2.41f*block);
        float oxide=smoothstep(.542f,.726f,drip);
        base*=mix(float3(1.113f,1.09f,1.036f),float3(.719f,.414f,.291f),oxide);
        base*=.761f+.429f*block;
        base=mix(base,base*float3(.311f,.563f,.278f),growth*(.437f+.482f*stain));
        rough=mix(rough,.821f,oxide*.69f);
        metal*=1.f-oxide*.51f;
        if(cfg.sunlight.w>1.5f) {
            float azimuth=atan2(q.y,q.x);
            float bay=floor((azimuth+PI)*12.732396f);
            float bayMottling=noise3(float3(bay,.043f*q.z,.007f*q.x));
            float salt=.39f*noise3(q*float3(.21f,.19f,.023f))+.23f*stain+.38f*bayMottling;
            float pits=smoothstep(.536f,.681f,salt+.073f*growth);
            float damp=smoothstep(.54f,.734f,block*.777f+.201f*noise3(q*1.71f));
            base*=mix(float3(.817f,.721f,.634f),float3(1.183f,1.07f,.97f),bayMottling);
            base=mix(base,base*float3(.846f,.473f,.397f)+float3(.022f,.009f,.003f),pits*.723f);
            base*=1.f-.38f*damp;
            rough=mix(rough,.797f-.347f*damp,pits*.723f);
            metal*=1.-.577f*pits;
        }
    }
    if(layer>0 && abs(det)>1.e-11f)n=drawNormal(n,e1,e2,slope1,slope2,det,relief);
    if(dot(n,d)>-.019f)n=unitVector(n-d*(dot(n,d)+.023f),gn);
    return SurfaceHit{p,clamp(base,float3(.0f),float3(1.166f)),n,gn,glow,clamp(rough,.059f,.978f),metal,diameter,kind,hit.id};
}

float3 incident(Set s,constant Control &cfg,float3 o,float3 d,float cone,bool gloss,Intersection hit) {
    if(hit.id==MISS)return sky(s,cfg,d,gloss?2.4f:4.31f);
    uint j=hit.face*3;
    Instance inst=s.models[hit.id];
    Corner corner=s.attrs[j];
    Paint m=s.mats[uint(corner.normal.w)];
    int kind=int(m.structure.x);
    if(kind==10)return sky(s,cfg,d,4.2f);
    float3 pos=o+d*hit.distance;
    float3 norm=scaleNormal(linear(inst),float3(corner.normal.xyz));
    norm=unitVector(norm,-d);
    if(dot(norm,d)>0.f)norm=-norm;
    float3 weights=hit.weights;
    float3 dye=swatch(s,j,weights);
    float2 uv=transformUV(texel(s,j,weights),m);
    float mip=clamp(log2(1.f+hit.distance*cone*float(s.pigment.get_width())/m.layer.x),.13f,7.86f);
    float3 color=s.pigment.sample(wrapMap,uv,uint(m.layer.z),level(mip)).rgb*m.color.rgb*dye;
    if(kind==3 || kind==4 || kind==5 || kind==6 || kind==7)color*=inst.dye.rgb;
    if(kind==8)color=mix(float3(.171,.139,.071),float3(.077,.139,.027),dye.r);
    float3 lit=sky(s,cfg,norm,5.16f)*(.124f+.39f*saturate(.5f+.5f*norm.z));
    float edge=max(.0f,dot(norm,cfg.sun.xyz));
    float bias=max(.000317f,max(abs(pos.x),abs(pos.y))*.00000031f);
    if(edge>.001f && !hidden(s,pos+norm*bias,cfg.sun.xyz,bias*.61f,362.f)){
        lit+=cfg.sunlight.rgb*edge/PI;
    }
    float climate=gloss?1.f:mix(.531f,1.17f,smoothstep(.0f,8.6f,hit.distance));
    float3 result=lit*color*climate+m.emitter.w*m.emitter.rgb*dye;
    if(kind==12)result+=float3(.151,.862,1.092);
    if(gloss)result=atmosphere(result,d,hit.distance,cfg);
    return result;
}
float3 bounce(Set s,constant Control &cfg,float3 o,float3 d,float eps,float cone,bool gloss) {
    return incident(s,cfg,o,d,cone,gloss,reach(s,o,d,eps,gloss?4500.f:118.f,false));
}
// Nearly colourless first-surface reflections, coloured absorption over the interior path.
// Sparse cleavage planes are evaluated in object coordinates, including after internal reflection.
float3 fissures(float3 p,float3 d,float len,float footprint) {
    float3 shine=0.f;
    for(uint i=0;i<9;i++){
        uint key=15263u+i*20011u;
        float3 normal=normalize(float3(randomScalar(key)-.5f,randomScalar(key+24u)-.5f,.121f+randomScalar(key+6u)));
        float3 centre=(float3(randomScalar(key+7u),randomScalar(key+4u),randomScalar(key+112u))-.5f)*float3(1.51f,1.51f,2.913f);
        float denom=dot(normal,d);
        if(abs(denom)<.0007f)continue;
        float distance=dot(centre-p,normal)/denom;
        if(distance<.001f || distance>len)continue;
        float3 local=p+d*distance-centre;
        float r=.085f+.432f*randomScalar(key+17u);
        if(dot(local,local)>r*r*1.2f)continue;
        float3 st=local*float3(18.7f,18.7f,66.f)+centre*4.f;
        float v=noise3(st*.37f)+.339f*noise3(st*1.3f)+.157f*noise3(st*4.31f);
        float edge=length(local)/r+.27f-v*.578f;
        float fringe=1.f-smoothstep(.0f,.073f+min(.11f,footprint/r),abs(edge-.791f));
        float shell=(1.f-smoothstep(.13f,.79f,edge))*smoothstep(.46f,1.057f,v);
        float glint=.15f+.85f*fifth(1.f-abs(denom));
        shine+=float3(.234f,.738f,.889f)*(.518f*shell+fringe*.796f)*glint;
    }
    return shine;
}
float3 wetGlass(Set s,constant Control &cfg,SurfaceHit h,float3 dir,float2 aperture) {
    Instance o=s.models[h.instance];
    float3x3 worldToLocal=transpose(linear(o));
    float3 centre=float3(o.x.w,o.y.w,o.z.w);
    float3 modelPoint=worldToLocal*(h.p-centre);
    float3 n=unitVector(mix(h.g,h.n,.644f),h.g);
    float nv=saturate(-dot(n,dir));
    float eta=1.576f;
    float dielectric=sq((eta-1.f)/(eta+1.f));
    float fresnel=dielectric+(1.f-dielectric)*fifth(1.f-nv);
    float3 first=reflect(dir,n);
    float3 sky=bounce(s,cfg,h.p+h.g*.00047f,first,.000312f,.00026f,true);
    float3 through=refract(dir,n,1.f/eta);
    float3 from=h.p;
    float3 light=0.f;float3 attenuation=1.f;
    float3 sun=normalize(frame(cfg.sun.xyz)*float3(aperture*cfg.sun.w,1.f));
    float3 source=float3(.092f,.545f,.621f);
    for(int layer=0;layer<10;layer++) {
        Intersection hit=reach(s,from,through,.00057f,6.7f,false);
        if(hit.id!=h.instance)break;
        uint3 idx=uint3(s.triangles[hit.face])+uint(o.address.y);
        float3 a=float3(s.p[idx.x]),b=float3(s.p[idx.y]),c=float3(s.p[idx.z]);
        float3 local=unitVector(linear(o)*cross(b-a,c-a),-through);
        if(dot(local,through)>.0f)local=-local;
        float3 surface=from+through*hit.distance;
        float3 ray=refract(through,local,eta);
        float3 q=worldToLocal*(from-centre);
        float3 r=worldToLocal*through;
        float3 crossing=q+r*(.571f*hit.distance);
        float haze=noise3(crossing*float3(.72f,.951f,2.61f))+.179f*noise3(crossing*19.43f);
        float turbidity=.86f+.28f*haze;
        float3 absorb=exp(-float3(1.056f,.271f,.123f)*hit.distance*turbidity);
        float caustic=.28f+.72f*saturate(-dot(local,sun));
        float plane=smoothstep(.0f,.17f,min(abs(crossing.z),abs(crossing.z-.007f)));
        float3 scatter=source*(.067f+.174f*caustic+.063f*(1.f-plane))*(.31f+.69f*haze);
        light+=attenuation*(scatter*(1.f-exp(-hit.distance*.871f))+
                          fissures(q,r,hit.distance,h.extent)*sqrt(absorb));
        attenuation*=absorb;
        if(dot(ray,ray)>.5f){
            float escape=saturate(-dot(local,ray));
            float ff=dielectric+(1.f-dielectric)*fifth(1.f-escape);
            float3 outside=bounce(s,cfg,surface-local*.000619f,ray,.00041f,.00054f,true);
            outside+=float3(67.f,52.f,37.f)*pow(saturate(dot(sun,ray)),1998.f);
            light+=attenuation*outside*(1.f-ff);
            attenuation*=ff;
            if(attenuation.b<.036f)break;
        }
        from=surface;through=reflect(through,local);
    }
    float sparkle=saturate(dot(first,sun));
    sky+=float3(1.,.82,.65)*(14.f*pow(sparkle,394.f)+317.f*pow(sparkle,4096.f));
    float3 emerald=mix(float3(.28,.824,1.),float3(.68,.962,1.),.82f-.292f*noise3(modelPoint*17.f));
    float skirt=exp(-23.6f*abs(modelPoint.z))*(.67f+.33f*noise3(modelPoint*36.7f));
    float thick=saturate(.947f-abs(modelPoint.z)*.381f);
    return mix(light*emerald,sky,fresnel)+h.glow*.235f
           +float3(.129f,.685f,.751f)*(.295f*skirt+.017f*thick);
}

float3 shade(Set s,constant Control &cfg,SurfaceHit h,float3 direction,float4 random,float2 solar) {
    if(h.kind==10)return h.glow;
    if(h.kind==12)return wetGlass(s,cfg,h,direction,solar);
    bool undergrowth=h.kind==4||h.kind==9||h.kind==22;
    float3 n=h.n,g=h.g,pos=h.p;
    float3 pigment=h.albedo;
    float eps=max(.000094f,max(abs(pos.x),abs(pos.y))*.000000228f);
    float3 origin=pos+eps*g;
    float3 eye=-direction;
    float3 L=h.glow;
    float3 sun=frame(cfg.sun.xyz)*float3(solar*cfg.sun.w,1.f);
    sun=normalize(sun);
    float cosine=dot(g,sun);
    if(cosine>.0f || undergrowth) {
        float3 shift=g*(cosine>=0.f?eps:-eps);
        if(!hidden(s,pos+shift,sun,eps,614.f)) {
            if(cosine>0.f)L+=cfg.sunlight.xyz*scatter(pigment,h.metal,h.roughness,n,eye,sun);
            if(undergrowth)L+=pigment*cfg.sunlight.xyz*(.045f+.097f*saturate(-dot(n,sun)));
        }
    }
    // Finite lamps have inverse-square falloff and finite specular highlights.
    for(uint i=0;i<uint(cfg.sampling.y);i++) {
        Lamp m=s.lamps[i];
        float3 ray=m.position.xyz-pos;
        float r2=dot(ray,ray);
        if(m.position.w<=.0f || r2>m.position.w*53.f)continue;
        float2 jitter=fract(random.zw+float2(.481,.376)*float(i))-.5f;
        float3 surface=ray+(m.right.xyz*m.right.w*jitter.x+m.up.xyz*m.up.w*jitter.y);
        float distance=length(surface);
        if(distance<eps*4.f)continue;
        float3 d=surface/distance;
        if(dot(g,d)<=.0f)continue;
        float3 normal=cross(m.right.xyz,m.up.xyz);
        float scale=m.power.w>.0f?saturate(dot(d,normal)):.25f;
        if(scale>.00037f&&!hidden(s,origin,d,eps,distance-2.f*eps)) {
            float3 energy=m.power.xyz*(m.position.w*scale/(PI*max(.0031f,distance*distance)));
            L+=energy*scatter(pigment,h.metal,h.roughness,n,eye,d)*cfg.options.x;
        }
    }
    // One stochastic secondary diffuse ray, with the full set visible, including moving characters.
    float2 jitter=disk(random.xy);
    float3 up=frame(n)*float3(jitter,sqrt(max(.0f,1.f-dot(jitter,jitter))));
    if(dot(up,g)<0.f)up=reflect(up,g);
    float3 indirect;
    float visibleSky=1.f;
    if(undergrowth&&h.extent>.047f)indirect=sky(s,cfg,n,4.716f)*.66f;
    else {
        Intersection second=reach(s,origin,up,eps,118.f,false);
        indirect=incident(s,cfg,origin,up,.017f,false,second);
        // Calibrate the residual diffuse fill against the real open solid angle.
        // Retain reflected radiance in corners, attenuate only the unoccluded studio fill.
        if(cfg.gate.w==5.f){
            visibleSky=.034f+.966f*smoothstep(.006f,.141f,second.distance);
            indirect*=.43f+.57f*smoothstep(.0012f,.051f,second.distance);
        }
    }
    float3 skyFill=sky(s,cfg,n,4.6f)*cfg.output.z*visibleSky;
    float incidence=saturate(dot(n,eye));
    float3 f0=mix(float3(.038),pigment,h.metal);
    float3 F=f0+(max(float3(1.f-h.roughness),f0)-f0)*fifth(1.f-incidence);
    L+=(cfg.output.y*indirect+skyFill)*pigment*(1.f-h.metal)*(1.f-F);
    float3 r=reflect(direction,n);
    float3 gloss=sky(s,cfg,r,1.4f+5.6f*h.roughness);
    if((h.roughness<.41f || h.metal>.49f || h.kind==11) && !undergrowth) {
        float2 diskPoint=disk(random.zw);
        float rough=h.kind==11?.012f:sq(h.roughness);
        float3 lobes=frame(r)*float3(diskPoint*rough,1.);
        float3 d=normalize(lobes);
        if(dot(d,g)>.00001f)gloss=bounce(s,cfg,origin,d,eps,max(.00031f,h.roughness*.017f),true);
        else gloss*=.136f;
    }else gloss*=.14f+.74f*saturate(dot(indirect,float3(.7f,1.0f,.7f)));
    if(h.kind==11){
        float fresnel=.0204f+.9796f*fifth(1.f-incidence);
        float3 ray=refract(direction,n,.7501875f);
        Intersection bedHit=reach(s,pos-g*eps,ray,eps,31.f,false);
        float3 bed=incident(s,cfg,pos-g*eps,ray,.0037f,true,bedHit);
        float3 foot=causeway(pos.xy);
        float depth=min(bedHit.distance,17.f);
        float shallow=1.f-smoothstep(.13f,1.51f,depth);
        float3 damp=exp(-float3(2.36f,1.229f,1.146f)*depth);
        float growth=noise3(float3(pos.xy*.0217f,1.133f))+.328f*noise3(float3(pos.xy*.0637f,2.75f));
        float3 waterBlue=mix(float3(.003f,.023f,.029f),float3(.017f,.068f,.061f),smoothstep(.237f,1.031f,growth));
        float3 scatter=mix(waterBlue,float3(.053f,.079f,.041f),shallow);
        float3 transmission=bed*damp+scatter*(1.-damp);
        float wall=.52f+.48f*smoothstep(.026f,1.81f,foot.x);
        return mix(transmission*wall,gloss,fresnel)+L*.241f;
    }
    if(h.kind==5)F*=.74f+.26f*(1.f-h.roughness);
    L+=gloss*F*(1.-h.roughness*.473f);
    return L;
}
kernel void photograph(instance_acceleration_structure tlas [[buffer(0)]],
                       device const packed_float3 *positions [[buffer(1)]],
                       device const packed_uint3 *index [[buffer(2)]],
                       device const Corner *attrs [[buffer(3)]],
                       device const Instance *objects [[buffer(4)]],
                       device const Paint *surfaces [[buffer(5)]],
                       device const Lamp *lights [[buffer(6)]],
                       device float4 *film [[buffer(7)]],
                       constant Control &cfg [[buffer(8)]],
                       constant uint &row [[buffer(9)]],
                       texture2d_array<float> a [[texture(0)]],
                       texture2d_array<float> b [[texture(1)]],
                       texture2d<float> hdr [[texture(2)]],
                       uint2 gid [[thread_position_in_grid]]) {
    Set s={tlas,positions,index,attrs,objects,surfaces,lights,a,b,hdr};
    uint slot=gid.y*uint(cfg.gate.x)+gid.x;
    gid.y+=row;
    uint hash=wang(gid.x+gid.y*uint(cfg.gate.x)+uint(cfg.sampling.x));
    uint samples=uint(cfg.gate.z);
    float3 sum=0.f;
    float minZ=65504.f;
    float2 centre=2.f*(float2(gid)+.5f)-cfg.gate.xy;
    float4 xi=float4(randomScalar(hash),randomScalar(hash+17u),randomScalar(hash+197u),randomScalar(hash+4921u));
    float4 seed=float4(randomScalar(hash+4u),randomScalar(hash+3u),randomScalar(hash+713u),randomScalar(hash+1274u));
    for(uint i=0;i<samples;i++){
        float k=float(i);
        float dt=fract(.446093f*k+xi.z);
        Camera cam=shutter(cfg,dt);
        float2 variance=fract(float2((k+.5f)/float(samples),k*.618033989f)+xi.xy);
        float2 uv=(centre+2.f*variance-1.f)/cfg.gate.x;
        float2 disc=disk(fract(float2(k*.324717957f,k*.7836041f)+xi.zw));
        float3 offset=cam.up.w*(cam.right.xyz*disc.x+cam.up.xyz*disc.y);
        float3 pos=cam.origin.xyz+offset;
        float3 path=normalize(cam.forward.xyz+cam.origin.w*(cam.right.xyz*uv.x-cam.up.xyz*uv.y)-offset/cam.right.w);
        Intersection hit=reach(s,pos,path,.00361f,17000.f,false);
        float3 light;
        if(hit.id==MISS)light=broadDay(s,cfg,path,pos);
        else {
            float3 p=pos+hit.distance*path;
            minZ=min(minZ,hit.distance);
            float footprint=2.f*cam.origin.w*hit.distance/cfg.gate.x;
            SurfaceHit surface=surfaceAt(s,cfg,hit,p,path,footprint);
            float4 random=fract(seed+float4(.8191725f,.2667298f,.3847631f,.5411961f)*k);
            float2 solar=disk(fract(float2(.693129f,.41421356f)*k+xi.yw));
            light=shade(s,cfg,surface,path,random,solar);
            if(surface.kind!=10)light=atmosphere(light,path,hit.distance,cfg);
        }
        sum+=clamp(light,float3(.0f),float3(cfg.output.w));
    }
    film[slot]=float4(sum/float(samples),minZ);
}
