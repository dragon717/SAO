R"msl(
#include <metal_stdlib>
using namespace metal;
struct Region { float4 corner,across,down; uint id; };
struct Out { float4 position [[position]]; float2 local; float3 shape [[flat]]; uint area [[flat]]; };
vertex Out sao_vertex(uint v [[vertex_id]],uint i [[instance_id]],ushort eye [[amplification_id]],
	constant Region *regions [[buffer(0)]],constant float4x4 *viewProjection [[buffer(1)]]) {
	const float2 corners[6]={float2(0,0),float2(1,0),float2(0,1),float2(1,0),float2(1,1),float2(0,1)};
	Region r=regions[i]; float2 uv=corners[v];
	Out o; o.position=viewProjection[eye]*float4(r.corner.xyz+r.across.xyz*uv.x+r.down.xyz*uv.y,1);
	o.position.z+=0.000001*o.position.w;
	o.shape=float3(r.corner.w,r.across.w,r.down.w);
	o.local=(uv-.5)*o.shape.xy;
	o.area=r.id; return o;
}
struct Attachment { uint value [[color(1)]]; };
fragment Attachment sao_fragment(Out in [[stage_in]]) {
	float2 q=abs(in.local)-.5*in.shape.xy+in.shape.z;
	if(length(max(q,0.f))+min(max(q.x,q.y),0.f)>in.shape.z) discard_fragment();
	return {in.area};
}
)msl"
