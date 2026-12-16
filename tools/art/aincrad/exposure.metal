#include <metal_stdlib>
#include <metal_raytracing>
using namespace metal;
using namespace raytracing;
constant float PI=3.14159265359f;
constexpr sampler repeatMap(coord::normalized,address::repeat,filter::linear,mip_filter::linear);
constexpr sampler lookUp(coord::normalized,s_address::repeat,t_address::clamp_to_edge,filter::linear,mip_filter::linear);
struct Corner {
    float2 uv;
    half4 direction;
    half4 shade;
};
struct Surface {
    float4 paint;       // surface tint, roughness scale
    float4 light;       // radiance and emission strength
    float4 layer;       // UV scale, layer index and metallic factor
    float4 detail;      // model, tangent strength and reserved
};
struct Gate { float4 eye,right,up,forward; };
struct Film {
    Gate lens[3];       // open, midpoint, close
    float4 sun;         // vector towards the sun, angular radius
    float4 energy;      // direct lighting, sky azimuth
    float4 sampling;    // resolution, samples, sampling seed
    float4 response;    // sky strength, surface return, air fill, highlight clamp
};
float sqr(float x) {return x*x;}
float pow5(float x){return x*x*x*x*x;}
float3 normalise(float3 p,float3 fail) {
    return dot(p,p)<1.e-17f?fail:p*rsqrt(dot(p,p));
}
uint hash32(uint n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return n;
}
float rng(uint key){return (hash32(key)>>8)*5.960464477539063e-8f;}
float3 random3(float3 v) {
    uint3 seed=as_type<uint3>(int3(v));
    uint key=seed.x*657491u+seed.y*1664525u+seed.z*428393u;
    return float3(rng(key),rng(key+27493),rng(key+1187));
}
float turbulence(float3 v) {
    float3 i=floor(v),u=fract(v);
    u=u*u*(3.f-2.f*u);
    uint3 tag=as_type<uint3>(int3(i));
    uint s=tag.x+tag.y*1297u+tag.z*29741u;
    return mix(mix(mix(rng(s),rng(s+1u),u.x),mix(rng(s+1297u),rng(s+1298u),u.x),u.y),
               mix(mix(rng(s+29741u),rng(s+29742u),u.x),mix(rng(s+31038u),rng(s+31039u),u.x),u.y),u.z);
}
float3x3 frameOf(float3 n){
    float3 u=normalize(cross(abs(n.z)>.91f?float3(1,0,0):float3(0,0,1),n));
    return float3x3(u,cross(n,u),n);
}
float2 disc(float a,float b) {
    float t=2.f*PI*b;
    return sqrt(a)*float2(cos(t),sin(t));
}
float3 skySample(float3 d,texture2d<float> sky,constant Film &f,float mip=3.0f) {
    float2 uv=float2(.5f-(atan2(d.y,d.x)+f.energy.w)*.5f/PI,acos(clamp(d.z,-1.f,1.f))/PI);
    float3 value=sky.sample(lookUp,uv,level(mip)).rgb;
    float3 ground=float3(.347,.372,.476);
    return min(mix(ground,value,smoothstep(-.287f,.017f,d.z)),float3(3.3))*f.response.x;
}
float3 roughNormal(float3 n,float3 t,float3 b,float2 xy) {
    return normalise(n*sqrt(max(.109f,1.f-dot(xy,xy)))+t*xy.x+b*xy.y,n);
}
float3 point(device const packed_float3 *p,uint idx){return float3(p[idx]);}
float3 bary(float2 uv){return float3(1.f-uv.x-uv.y,uv);}
float2 coords(device const Corner *a,uint i,float3 w) {
    return a[i].uv*w.x+a[i+1].uv*w.y+a[i+2].uv*w.z;
}
float3 colour(device const Corner *a,uint i,float3 w) {
    return float3(a[i].shade.xyz)*w.x+float3(a[i+1].shade.xyz)*w.y+float3(a[i+2].shade.xyz)*w.z;
}
float2 mapUV(float2 uv,Surface m){
    float2 q=uv/max(m.layer.xy,float2(.00001f));
    return float2(q.x,1.f-q.y);
}
struct Hit { uint id;float2 barycentrics;float dist; };
Hit nearest(primitive_acceleration_structure scene,float3 o,float3 d,float far) {
    intersector<triangle_data> search;
    search.assume_geometry_type(geometry_type::triangle);
    search.force_opacity(forced_opacity::opaque);
    ray r(o,d,.000119f,far);
    auto hit=search.intersect(r,scene);
    if(hit.type==intersection_type::none)return Hit{0xffffffffu,float2(.0f),far};
    return Hit{hit.primitive_id*3,hit.triangle_barycentric_coord,hit.distance};
}
bool blocked(primitive_acceleration_structure scene,float3 o,float3 d,float far) {
    intersector<triangle_data> any;
    any.assume_geometry_type(geometry_type::triangle);
    any.force_opacity(forced_opacity::opaque);
    any.accept_any_intersection(true);
    auto h=any.intersect(ray(o,d,.000147f,far),scene);
    return h.type!=intersection_type::none;
}
// The diffuse sky changes slowly across a stone or a steel truss. Solve the secondary
// hemisphere once per corner. The primary and solar rays still use each exact camera sample.
kernel void ambient(primitive_acceleration_structure scene [[buffer(0)]],
                    device const packed_float3 *p [[buffer(1)]],
                    device const Corner *v [[buffer(2)]],
                    device const Surface *materials [[buffer(3)]],
                    device half4 *light [[buffer(4)]],
                    constant Film &f [[buffer(5)]],
                    constant uint &base [[buffer(6)]],
                    texture2d_array<float> colourMap [[texture(0)]],
                    texture2d_array<float> normalMap [[texture(1)]],
                    texture2d<float> sky [[texture(2)]],
                    uint tid [[thread_position_in_grid]]) {
    uint i=tid+base;
    uint ix=i-i%3;
    float3 A=point(p,ix),B=point(p,ix+1),C=point(p,ix+2);
    float3 pos=mix(point(p,i),(A+B+C)/3.f,.073f);
    float3 n=normalise(float3(v[i].direction.xyz),float3(0,0,1));
    float3 gn=normalise(cross(B-A,C-A),n);
    if (dot(n,gn)<0.f)gn=-gn;
    n=normalise(n+gn*.123f,gn);
    pos+=.00039f*gn;
    float3x3 frame=frameOf(n);
    uint samples=uint(f.sampling.z);
    float3 sum=0.f;
    float exposure=0.f;
    float phi=rng(ix*12367u);
    float u=rng(i+129u);
    for(uint j=0;j<samples;j++){
        float z=(float(j)+u)/float(samples);
        float2 uv=disc(z,fract(.61803398875f*float(j)+phi));
        float3 d=frame*float3(uv,sqrt(1.-z));
        if(dot(gn,d)<.0f)d=reflect(d,gn);
        Hit secondary=nearest(scene,pos,d,149.f);
        if(secondary.id==0xffffffffu){
            exposure+=1.f;
            sum+=skySample(d,sky,f,4.32f);
        } else {
            uint k=secondary.id;
            Surface wall=materials[uint(v[k].direction.w)];
            float3 w=bary(secondary.barycentrics);
            float3 nHit=normalise(float3(v[k].direction.xyz),-d);
            float2 q=mapUV(coords(v,k,w),wall);
            float3 baseColour=colourMap.sample(repeatMap,q,uint(wall.layer.z),level(2.7f)).rgb;
            float3 dye=wall.paint.rgb*colour(v,k,w);
            float3 albedo=clamp(dye*baseColour,float3(.012),float3(.716));
            float3 bounce=skySample(nHit,sky,f,5.f)*.31f;
            float incidence=saturate(dot(nHit,f.sun.xyz));
            float3 exit=pos+d*secondary.dist;
            if(incidence>.019f && !blocked(scene,exit+nHit*.00047f,f.sun.xyz,192.f))bounce+=incidence*f.energy.rgb/PI;
            sum+=albedo*bounce+.196f*wall.light.rgb*wall.light.w;
            exposure+=.24f*(1.f-exp(-secondary.dist*.413f));
        }
    }
    light[i]=half4(float4(sum,exposure)/float(samples));
}
// GGX distribution and correlated Smith visibility, in projected solid angle.
float3 brdf(float3 base,float metal,float rough,float3 n,float3 eye,float3 l) {
    float3 h=normalize(eye+l);
    float nl=saturate(dot(n,l)),nv=max(.017f,dot(n,eye)),nh=saturate(dot(n,h)),lh=saturate(dot(l,h));
    float a2=sqr(max(.019f,rough*rough));
    float D=a2/(PI*sqr(1.f+(a2-1.f)*nh*nh));
    float V=.5f/max(.0001f,nl*sqrt(nv*nv*(1.f-a2)+a2)+nv*sqrt(nl*nl*(1.f-a2)+a2));
    float3 f0=mix(float3(.038f),base,metal);
    float3 Fresnel=f0+(1.f-f0)*pow5(1.f-lh);
    return ((1.-metal)*base*(1.f-Fresnel)/PI+Fresnel*D*V)*nl;
}
float3 terrain(float3 xyz,Surface mat,float3 pigment,float scale) {
    int kind=int(mat.detail.x);
    if(kind==0 || kind==5)return pigment;
    float3 r=xyz*float3(.371,.371,.273);
    float mass=turbulence(r)+.384f*turbulence(r*2.51f)+.163f*turbulence(r*5.26f);
    float flow=turbulence(xyz*float3(3.f,3.f,.331f))+.316f*turbulence(xyz*float3(8.59f,8.59f,.973f));
    float joint=turbulence(xyz*float3(.417,.328,.0423));
    float3 oxid=mix(float3(.491,.284,.127),float3(.975,.993,.998),smoothstep(.243f,.865f,flow));
    float3 weather=mix(float3(.437,.554,.676),float3(1.31,1.185,.963),smoothstep(.227f,1.29f,mass));
    float3 patina=mix(float3(.419,.574,.489),float3(1.19,1.125,.984),smoothstep(.21f,.76f,joint));
    float variation=1.34f;
    if(kind==4)variation=.79f;
    if(kind==7)variation=1.046f;
    float3 base=pigment*mix(patina*oxid*weather*variation,float3(.882,.914,.894),saturate(scale*1.761f));
    // Different exposures of the same mineral react differently. Torrential run-off
    // is channelled by the actual level ledges. The rock below gets bedded strata.
    if(kind==4 || xyz.z<-.51f){
        float shift=.667f*turbulence(xyz*.217f)+.317f*turbulence(xyz*.471f);
        float beds=turbulence(float3(.173f*xyz.x,.19f*xyz.y,1.214f*xyz.z+shift*2.743f));
        base*=mix(float3(.536f,.543f,.499f),float3(1.32f,1.216f,1.069f),smoothstep(.213f,.69f,beds));
        return base;
    }
    float sector=turbulence(xyz*float3(.083f,.112f,.142f));
    float leach=turbulence(xyz*float3(.197f,.184f,.056f));
    float3 mineral=mix(float3(.58f,.633f,.694f),float3(1.23f,1.19f,.989f),smoothstep(.177f,.724f,sector));
    float soot=turbulence(xyz*float3(1.874f,1.867f,.784f))+.247f*flow;
    float patinaAge=smoothstep(.412f,.873f,.51f*soot+.54f*leach);
    float drainage=1.f-smoothstep(.02f,.517f,fract(-xyz.z/1.086f+.013f*flow));
    float stain=smoothstep(.46f,1.07f,flow+.21f*joint)*drainage;
    float3 vault=mix(float3(.672f,.523f,.374f),float3(.463f,.684f,.637f),saturate(leach*1.53f));
    base*=mineral*mix(float3(1.),vault,stain*(.48f+.41f*patinaAge));
    if(kind==2)base*=.58f+.81f*sector;
    if(kind==6 || kind==7)base*=mix(float3(.68f,.968f,.377f),float3(1.1f,1.39f,.793f),mass*.57f);
    return base;
}

Gate gateAt(constant Film &f,float u) {
    uint a=u<.5f?0:1;
    float t=2.f*u-float(a);
    Gate v=f.lens[a];Gate w=f.lens[a+1];
    Gate k;
    k.eye=mix(v.eye,w.eye,t);
    k.right=mix(v.right,w.right,t);
    k.up=mix(v.up,w.up,t);
    k.forward=mix(v.forward,w.forward,t);
    return k;
}

kernel void expose(primitive_acceleration_structure scene [[buffer(0)]],
                   device const packed_float3 *p [[buffer(1)]],
                   device const Corner *v [[buffer(2)]],
                   device const Surface *materials [[buffer(3)]],
                   device const half4 *light [[buffer(4)]],
                   constant Film &f [[buffer(5)]],
                   constant uint &firstRow [[buffer(6)]],
                   device float4 *result [[buffer(7)]],
                   device float *depth [[buffer(8)]],
                   texture2d_array<float> colourMap [[texture(0)]],
                   texture2d_array<float> normalMap [[texture(1)]],
                   texture2d<float> sky [[texture(2)]],
                   uint2 xy [[thread_position_in_grid]]) {
    uint target=xy.y*uint(f.sampling.x)+xy.x;
    xy.y+=firstRow;
    float2 pixel=2.f*(float2(xy)+.5f)-f.sampling.xy;
    uint id=xy.x+xy.y*uint(f.sampling.x);
    uint seed=hash32(id+uint(f.sampling.w));
    uint samples=uint(f.sampling.z);
    float3x3 sunBasis=frameOf(f.sun.xyz);
    float3 jitter=float3(rng(seed),rng(seed+9871u),rng(seed+941u));
    float4 sum=0.f;
    float z=0.f;
    float2 q=pixel/f.sampling.x;
    Gate midpoint=f.lens[1];
    float3 look=normalize(midpoint.forward.xyz+midpoint.eye.w*(midpoint.right.xyz*q.x-midpoint.up.xyz*q.y));
    // A conservative union of five spheres bounds the entire edited silhouette.
    // This only rejects rays in the sky and never supplies a colour.
    float bound=-1.e6f;
    for(int j=0;j<5;j++){
        float4 b=j==0?float4(0,0,-6,78):j==1?float4(0,0,28,63):j==2?float4(0,0,58,48):
             j==3?float4(0,0,87,35):float4(0,0,108,19);
        float3 vec=b.xyz-midpoint.eye.xyz;
        bound=max(bound,b.w*b.w-dot(vec,vec)+sqr(dot(vec,look)));
    }
    if(bound<0.f){
        result[target]=float4(0);
        depth[target]=65504.f;
        return;
    }
    float stepSize=1.f/float(samples);
    for(uint j=0;j<samples;j++) {
        float jf=float(j);
        float time=fract(jf*.414213562f+jitter.z);
        Gate camera=gateAt(f,time);
        float2 uv=fract(float2((jf+.5f)*stepSize,jf*.618033989f)+jitter.xy);
        float2 ndc=(pixel+2.f*uv-1.f)/f.sampling.x;
        float2 ap=disc(fract(.7614251f*jf+jitter.y),fract(jf*.3236068f+jitter.z))*camera.up.w;
        float3 lens=camera.right.xyz*ap.x+camera.up.xyz*ap.y;
        float3 ro=camera.eye.xyz+lens;
        float3 rd=normalize(camera.forward.xyz+camera.eye.w*(ndc.x*camera.right.xyz-ndc.y*camera.up.xyz)-lens/camera.right.w);
        Hit hit=nearest(scene,ro,rd,1450.f);
        if(hit.id==0xffffffffu)continue;
        uint i=hit.id;
        float3 w=bary(hit.barycentrics);
        float3 pos=ro+rd*hit.dist;
        float3 edge1=point(p,i+1)-point(p,i);
        float3 edge2=point(p,i+2)-point(p,i);
        float3 facet=cross(edge1,edge2);
        float3 gn=normalise(facet,-rd);
        if(dot(gn,rd)>.0f)gn=-gn;
        float3 n=normalise(float3(v[i].direction.xyz)*w.x+float3(v[i+1].direction.xyz)*w.y+float3(v[i+2].direction.xyz)*w.z,gn);
        if(dot(n,gn)<0.f)n=-n;
        float incidence=max(.031f,-dot(rd,gn));
        float footprint=2.f*hit.dist*camera.eye.w/f.sampling.x;
        Surface m=materials[uint(v[i].direction.w)];
        uint layer=uint(m.layer.z);
        float2 st=mapUV(coords(v,i,w),m);
        float2 e1=(v[i+1].uv-v[i].uv)/m.layer.xy;
        float2 e2=(v[i+2].uv-v[i].uv)/m.layer.xy;
        float det=e1.x*e2.y-e1.y*e2.x;
        float texels=footprint*colourMap.get_width()*sqrt(abs(det)/max(1.e-16f,length(facet)*incidence));
        float mip=clamp(log2(max(texels,1.f))-.591f,.0f,10.f);
        float3 dye=colour(v,i,w);
        float3 albedo=m.paint.rgb*dye*colourMap.sample(repeatMap,st,layer,level(mip)).rgb;
        float4 map=normalMap.sample(repeatMap,st,layer,level(mip));
        if (abs(det)>.0000001f && layer>0) {
            float3 u=normalise((edge1*e2.y-edge2*e1.y)*sign(det),float3(1,0,0));
            float3 b=normalise(cross(n,u),float3(0,1,0));
            float3 t=cross(b,n);
            float2 dh=(map.rg*2.f-1.f)*m.detail.y;
            n=roughNormal(n,t,b*sign(det),dh);
        }
        float3 diffuse=terrain(pos,m,albedo,footprint);
        float metallic=m.layer.w;
        float rain=turbulence(pos*float3(1.83f,1.83f,.138f));
        float pits=turbulence(pos*float3(13.81f,13.94f,.71f));
        float wet=smoothstep(.432f,.783f,rain*.76f+pits*.31f);
        diffuse*=mix(float3(1.11,1.073,.987),float3(.617,.652,.741),.64f*wet);
        float roughness=clamp(m.paint.w*map.b+(.981f-wet)*.177f-.069f,.183f,.961f);
        roughness=mix(roughness,max(roughness,.523f),saturate(footprint*1.59f));
        if(layer>0 && m.detail.x!=5.f){
            // Reduce large, repeated blocks to the scale of an inhabited masonry
            // wall. The second octave is filtered in ray-cone space.
            float2 q2=(float2(.982f,.19f)*st.x+float2(-.19f,.982f)*st.y)*3.931f;
            float2 q3=q2*float2(1.229f,.917f)+float2(.373f,.181f);
            float l2=min(mip+1.96f,9.f);
            float3 grainMap=colourMap.sample(repeatMap,q3,layer,level(l2)).rgb;
            float3 low=colourMap.sample(repeatMap,q3,layer,level(min(9.f,l2+2.375f))).rgb;
            float relief=clamp(dot((grainMap+.01f)/(low+.01f),float3(.24f,.61f,.15f)),.431f,1.674f);
            diffuse*=.526f+.474f*relief;
            float salt=turbulence(pos*float3(3.93f,2.73f,.769f))+.416f*pits;
            float verdigris=smoothstep(.698f,.937f,salt)*smoothstep(.28f,.68f,metallic);
            metallic*=1.f-.68f*verdigris;
            float3 carbonate=float3(.414f,.777f,.671f)*dot(diffuse,float3(.31f,.49f,.2f));
            diffuse=mix(diffuse,carbonate,verdigris*.687f);
            roughness=clamp(roughness+.21f*verdigris+.081f*(relief-.718f),.167f,.963f);
            float falloff=1.f-smoothstep(.084f,.227f,footprint);
            float3 granular=float3(turbulence(pos*8.61f),turbulence(pos*12.317f+.55f),turbulence(pos*11.33f));
            n=normalise(n+(granular-.5f)*(.116f*falloff+.037f),gn);
        }
        float4 irr=float4(light[i])*w.x+float4(light[i+1])*w.y+float4(light[i+2])*w.z;
        if (dot(n,-rd)<.012f)n=normalise(n-rd*(dot(n,rd)+.021f),gn);
        float3 L=0.f;
        float2 u=disc(fract(.512387f*jf+jitter.z),fract(.2916829f*jf+jitter.x))*f.sun.w;
        float3 solar=sunBasis*float3(u,sqrt(1.f-dot(u,u)));
        if(dot(gn,solar)>.0f && dot(n,solar)>.0f) {
            if(!blocked(scene,pos+gn*.00033f,solar,222.f)){
                L=brdf(diffuse,metallic,roughness,n,-rd,solar)*f.energy.rgb;
            }
        }
        float3 F=mix(float3(.037f),diffuse,metallic);
        float3 refl=reflect(rd,n);
        float3 environment=skySample(refl,sky,f,1.81f+roughness*6.74f);
        float schlick=pow5(1.f-saturate(-dot(n,rd)));
        F+=(max(1.f-roughness,F)-F)*schlick;
        float occ=clamp(irr.a,.0f,1.f);
        // Randomised per-sample bounce from the precise point on the primary triangle,
        // blended with the longer, shared hemisphere solve to keep large faces continuous.
        float3x3 frame=frameOf(gn);
        float2 elev=disc(fract(.346046f*jf+jitter.y),fract(.826439f*jf+jitter.x));
        float3 up=frame*float3(elev,sqrt(max(.0f,1.f-dot(elev,elev))));
        Hit neighbour=nearest(scene,pos+gn*.00042f,up,93.f);
        float3 returnLight=skySample(up,sky,f,4.31f);
        if(neighbour.id!=0xffffffffu){
            uint k=neighbour.id;
            Surface other=materials[uint(v[k].direction.w)];
            float3 uvw=bary(neighbour.barycentrics);
            float3 tex=colourMap.sample(repeatMap,mapUV(coords(v,k,uvw),other),uint(other.layer.z),level(3.27f)).rgb;
            float3 albedo2=other.paint.rgb*tex*colour(v,k,uvw);
            returnLight=albedo2*float3(light[k].rgb)+other.light.rgb*other.light.w;
        }
        L+=mix(irr.rgb,min(returnLight,float3(1.22f)),.367f)*(1.f-metallic)*diffuse*f.response.y;
        L+=environment*F*(1.f-.54f*roughness)*(.119f+.881f*occ);
        L+=f.response.z*diffuse*(.19f+.81f*occ)*float3(.693f,.735f,.829f);
        L+=m.light.rgb*m.light.w*dye*(.476f+.41f*turbulence(pos*.41f));
        sum+=float4(clamp(L,float3(0),float3(f.response.w)),1.f);
        z+=hit.dist*dot(rd,camera.forward.xyz);
    }
    result[target]=sum*stepSize;
    depth[target]=sum.w>0.f?z/sum.w:65504.f;
}

// The shadow is an actual three-dimensional field, never a screen-space projection.
// At this scale each 125 m voxel averages many smaller railings and open atria.
kernel void shelter(primitive_acceleration_structure scene [[buffer(0)]],
                    device uchar4 *mask [[buffer(1)]],
                    constant float4 &sun [[buffer(2)]],
                    constant uint &slice [[buffer(3)]],
                    uint3 q [[thread_position_in_grid]]) {
    uint dest=q.x+256u*(q.y+256u*q.z);
    q.z+=slice;
    float3 mid=(float3(q)+.5f)*1.25f+float3(-160,-160,-81);
    float3x3 solar=frameOf(sun.xyz);
    float3 axis=normalise(float3(0,0,28)-mid,float3(0,0,1));
    float3x3 frame=frameOf(axis);
    float visibility=0.f,ambientLoss=0.f,stone=0.f,distance=.0f;
    float phi=rng(dest*1897u+q.z);
    for(uint i=0;i<12;i++){
        float k=(float(i)+.5f)/12.f;
        float2 cir=disc(k,fract(.618034f*float(i)+phi));
        float3 o=mid+solar*float3(cir*.66f,0);
        float3 d=solar*float3(cir.yx*sun.w,1.);
        bool eclipse=blocked(scene,o,normalize(d),297.f);
        visibility+=eclipse?1.f:.0f;
        float3 path=frame*float3(cir,sqrt(1.f-k));
        Hit h=nearest(scene,o,path,123.f);
        if(h.id!=0xffffffffu){
            ambientLoss+=.85f-.51f*smoothstep(13.f,94.f,h.dist);
            stone+=exp(-h.dist*.093f);
            distance=max(distance,1.f-smoothstep(.0f,27.f,h.dist));
        }
    }
    mask[dest]=uchar4(clamp(float4(visibility/12.f,ambientLoss/12.f,stone/12.f,distance)*255.f+.5f,.0f,255.f));
}
