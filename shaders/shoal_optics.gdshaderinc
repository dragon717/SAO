#include "res://shaders/scale_film_weights.gdshaderinc"
uniform bool use_thaw_network = true;
uniform int paint_style = 0;
vec3 plating(vec3 n,vec3 v,vec3 l,float axis){
	float incidence=clamp(dot(n,l),-1.,1.);
	float edge=1.-clamp(abs(dot(n,v)),.0,1.);
	float half_angle=sqrt(clamp(1.-dot(n,normalize(v+l+vec3(.0001))),.0,1.));
	if(use_thaw_network){
		return scale_film_response(vec4(.5+.5*incidence,half_angle,edge,clamp(axis,.0,1.)));
	}
	return vec3(clamp((incidence+.42)/1.42,0.,1.),exp(-27.*half_angle*half_angle)*.68,.29*edge);
}
vec3 pearl_light(vec3 value){
	return (value.y*vec3(.419,.489,.465)+value.z*vec3(.057,.151,.184))*(paint_style==1?1.2:.85);
}
