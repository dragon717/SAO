// The physics tick supplies a coarse, shared displacement lattice. Both
// eyes and the shadow pass sample the same nodes. The underlying tailored
// pleats, stitched hems, embroidery and individual paper fibres stay intact.
uniform sampler2D fabric_delta : filter_linear,repeat_disable;
instance uniform vec4 warp_axis=vec4(0.);
instance uniform vec4 weft_axis=vec4(0.);
instance uniform float first_row=0.;
instance uniform vec4 loft=vec4(0.);
vec3 fold_at(vec2 uv) {
	vec2 pixel=clamp(uv,vec2(0.),vec2(1.))*vec2(6.,8.)+vec2(.5,first_row+.5);
	return textureLod(fabric_delta,pixel/vec2(textureSize(fabric_delta,0)),0.).xyz;
}
void displace_cloth(inout vec3 point,inout vec3 normal) {
	if (dot(warp_axis.xyz,warp_axis.xyz)<.0001)return;
	vec2 uv=vec2(dot(warp_axis,vec4(point,1.)),dot(weft_axis,vec4(point,1.)));
	uv=clamp(uv,vec2(.0),vec2(1.));
	vec3 a=warp_axis.xyz/dot(warp_axis.xyz,warp_axis.xyz);
	vec3 b=weft_axis.xyz/dot(weft_axis.xyz,weft_axis.xyz);
	vec2 e=vec2(.075,.059);
	vec2 lo=max(vec2(0.),uv-e),hi=min(vec2(1.),uv+e);
	vec3 da=a+(fold_at(vec2(hi.x,uv.y))-fold_at(vec2(lo.x,uv.y)))/(hi.x-lo.x);
	vec3 db=b+(fold_at(vec2(uv.x,hi.y))-fold_at(vec2(uv.x,lo.y)))/(hi.y-lo.y);
	mat3 ref=mat3(normalize(a),normalize(b),normalize(cross(a,b)));
	vec3 side=normalize(da),n=normalize(cross(da,db));
	mat3 bent=mat3(side,normalize(cross(n,side)),n);
	vec3 warped=bent*transpose(ref)*normal;
	if (dot(warped,warped)>.01)normal=normalize(warped);
	vec3 delta=fold_at(uv);
	if(dot(loft.xyz,loft.xyz)>.001){
		float h=clamp(dot(loft,vec4(point,1.)),.0,1.);
		vec3 up=normalize(loft.xyz);
		vec3 compress=up*dot(up,delta);
		// Lower stuffing stays against its supporting frame. A yielding
		// surface pushes the sides out between the welt and the top.
		vec3 tangent=delta-compress;
		float bulge=4.*h*(1.-h);
		delta=compress*smoothstep(0.,.91,h)+tangent*(.56+.89*bulge);
	}
	point+=delta;
}
