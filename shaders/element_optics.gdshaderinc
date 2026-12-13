#include "res://shaders/thaw_weights.gdshaderinc"
// The fallback does not depend on a network prediction. Neither branch has
// any authority over contact, integrity or the age of an elemental effect.
uniform bool use_thaw_network=false;
vec3 film_response(vec3 n,vec3 l,vec3 v,float wet){
	float nl=clamp(dot(n,l),-1.,1.);
	float half_angle=sqrt(clamp(1.-dot(n,normalize(v+l+vec3(.000001))),0.,1.));
	float edge=1.-clamp(dot(n,v),0.,1.);
	if(use_thaw_network){return thaw_response(vec4(.5+.5*nl,half_angle,edge,clamp(wet,0.,1.)));}
	return vec3(pow(max(.0,(nl+.22)/1.22),1.35),
		exp(-8.*nl*nl)*(.23+.42*wet+.21*edge),
		exp(-35.*half_angle*half_angle)*(.30+.49*wet+.13*edge));
}
vec3 element_tint(vec3 c,vec4 s,float grain){
	c=mix(c,vec3(.124,.057,.044),s.x*.76);
	c=mix(c,vec3(.18,.63,.98),s.y*(.46+.29*grain));
	c=mix(c,vec3(.34,.77,.16),s.z*grain*.58);
	return c*(.45+.55*s.w);
}
vec3 element_glow(vec4 s,float grain){
	return vec3(1.,.192,.025)*s.x*(.08+smoothstep(.69,.87,grain)*.78)
		+vec3(.23,.52,.81)*s.y*.1+vec3(.26,.67,.065)*s.z*smoothstep(.61,.88,grain)*.4;
}
float mineral(vec3 v){
	vec2 uv=vec2(v.x+.47*v.z,v.y-.13*v.z);
	float twist=sin(uv.y*11.4+3.2*sin(uv.x*6.7));
	float stroke=sin((uv.x+uv.y*.37)*94.+twist*3.);
	float broad=cos(uv.x*16.+uv.y*8.1+twist*1.6);
	return .5+.19*stroke+.31*broad;
}
