#include "res://shaders/fibre_weights.gdshaderinc"
// style = 0 gouache, 1 sunlit, 2 natural. Occlusion remains in ATTENUATION.
uniform int paint_style=0;
vec3 fibre_light(vec3 tangent,vec3 n,vec3 l,vec3 v,float wet,bool learned){
	vec3 h=normalize(l+v+vec3(.000001));
	float a=clamp(dot(tangent,h),-1.,1.);
	float edge=1.-clamp(dot(n,v),0.,1.);
	float side=.5+.5*dot(n,l);
	if(learned){
		return fibre_response(vec4(a*.5+.5,side,edge,wet));
	}
	float first=exp(-24.*(a+.118)*(a+.118));
	float second=exp(-13.*(a-.15)*(a-.15));
	return vec3(first*(.64+.36*side),second*(.31+.65*side),exp(-4.9*a*a)*(.27+.71*edge*edge));
}
float paint_band(float d){
	float width=paint_style==0?.045:(paint_style==1?.145:.36);
	float band=smoothstep(-.02-width,-.02+width,d);
	return mix(band,clamp(.5+.5*d,0.,1.),paint_style==2?.62:.09);
}
