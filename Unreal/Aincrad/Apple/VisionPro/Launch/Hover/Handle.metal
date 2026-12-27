#include <metal_stdlib>
using namespace metal;
struct Area { float x,y,ax,ay,bx,by,w,h,r; uint value; };
struct V { float4 p [[position]]; float2 local; float3 size [[flat]]; uint value [[flat]]; };
vertex V handleVS(uint i [[vertex_id]], uint instance [[instance_id]], constant Area *areas [[buffer(0)]]) {
    Area a=areas[instance];
    float2 uv=float2(i&1,i>>1)*2.f-1.f;
    float2 xy=float2(a.x,a.y)+uv.x*float2(a.ax,a.ay)+uv.y*float2(a.bx,a.by);
    return {float4(xy,.5f,1.f),uv*float2(a.w,a.h),float3(a.w,a.h,a.r),a.value};
}
fragment uint handleFS(V v [[stage_in]]) {
    float2 d=max(abs(v.local)-v.size.xy+v.size.z,0.f);
    if(!v.value || dot(d,d)>v.size.z*v.size.z) discard_fragment();
    return v.value;
}
#include "Surface.metal"
