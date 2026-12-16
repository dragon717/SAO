shader_type spatial;
render_mode diffuse_burley, specular_schlick_ggx;
uniform sampler2DArray stone : source_color,filter_linear_mipmap_anisotropic,repeat_enable;
uniform sampler2DArray relief : filter_linear_mipmap,repeat_enable;
uniform int cobble=43;
uniform int grass=44;
uniform int track=45;
uniform int rock=46;
uniform int aerial=8;
uniform bool mobile=false;
uniform float world_time;
uniform float normal_scale=.76;
uniform float rain_patches=1.;
uniform float wet_roughness=.21;
#include "res://shaders/aincrad_paths.gdshaderinc"
varying vec3 place;
float hash(vec2 p){return fract(sin(dot(p,vec2(13.133,37.941)))*1431.37);}
float weather(vec2 p){
	vec2 i=floor(p),v=fract(p);
	v=v*v*(3.-2.*v);
	return mix(mix(hash(i),hash(i+vec2(1,0)),v.x),mix(hash(i+vec2(0,1)),hash(i+1.),v.x),v.y);
}
void vertex(){
	place=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	if(CAMERA_VISIBLE_LAYERS==524288u && place.y<2.996)discard;
	vec2 p=place.xz;
	float distance_m=distance(CAMERA_POSITION_WORLD,place);
	float mottling=weather(p*.66);
	float shade=weather(p*.089);
	float weathered=mottling*.39+.61*shade;
	float radius=length(p-vec2(0.,534.));
	float gate=smoothstep(499.,502.,radius+(mottling-.5)*2.9);
	vec2 uv=p/1.72;
	vec3 n=vec3(.5,.5,.86);
	vec3 pigment=vec3(.121,.192,.079);
	if(gate<1.){
		vec3 setts=vec3(uv,float(cobble));
		float damp=rain_patches*(1.-smoothstep(.35,.57,weathered));
		pigment=texture(stone,setts).rgb*vec3(.956,.881,.786)*mix(.64,1.12,shade)*(1.-damp*.38);
		n=texture(relief,setts).rgb;
		n.z=mix(max(.49,n.z),wet_roughness,damp);
	}
	if(gate>.0){
		// The northbound road branches to the western ruins and the northeast water.
		float north=-p.y;
		vec2 tracks=old_road(p);
		float lane=tracks.x;
		float fringe=weather(p*.307+vec2(.413,.771));
		float margin=1.-smoothstep(1.32,2.513,lane+(weathered-.5)*1.47+(fringe-.5)*1.07);
		float rut=1.-smoothstep(.046,.441,abs(lane-.794)+.11*(mottling-.5));
		margin=mix(margin,clamp(.615*margin+.46*rut,0.,1.)*(.752+.3*fringe),tracks.y);
		float wake=smoothstep(.21,.72,weather(p*.019+vec2(world_time*.021,.0)));
		float drift=sin(dot(p,vec2(1.28,.32))-world_time*2.78+.31*shade);
		float bank=1.-smoothstep(.0,1.,abs(place.y-3.1));
		bank*=step(112.,p.x)*step(p.x,3168.)*step(1184.,north)*step(north,3232.);
		float slope=1.-smoothstep(.72,.965,(INV_VIEW_MATRIX*vec4(NORMAL,0.)).y);
		float climate=weather(p*.013)+.25*weather(p*.039);
		vec3 upland=texture(stone,vec3(p/15.,float(aerial))).rgb;
		vec3 turf=mix(vec3(.057,.112,.039),vec3(.32,.353,.138),smoothstep(.13,.98,climate));
		vec3 base=mix(turf,upland*.91,.46);
		float variation=.43*weather(p*.043)+.31*fringe+.26*mottling;
		base*=mix(vec3(.527,.687,.546),vec3(1.356,1.127,.838),variation);
		base*=.741+.52*weather(p*.434+vec2(.0,world_time*.011));
		vec3 grain=vec3(.5,.5,.92);
		if(distance_m<(mobile?45.:108.)){
			vec3 lawn=vec3(p/2.51,float(grass));
			base=mix(base,texture(stone,lawn).rgb*vec3(.77,1.36,.62),.53);
			grain=texture(relief,lawn).rgb;
		}
		if(slope>.01){
			vec3 face=vec3(p/3.45+place.y*.17,float(rock));
			base=mix(base,texture(stone,face).rgb,slope);
			grain=mix(grain,texture(relief,face).rgb,slope);
		}
		if(margin>.01){
			vec3 path=vec3(p/2.5,float(track));
			base=mix(base,texture(stone,path).rgb*mix(vec3(1.),vec3(1.48,1.311,1.041),tracks.y),margin);
			grain=mix(grain,texture(relief,path).rgb,margin);
		}
		base=mix(base,vec3(.121,.097,.041)*(.71+mottling*.69),bank);
		base*=1.+(.024*drift+.089*(wake-.5))*(1.-slope)*(1.-margin);
		pigment=mix(pigment,base*(.76+weathered*.51),gate);
		n=mix(n,grain,gate);
	}
	vec3 point_normal=(INV_VIEW_MATRIX*vec4(NORMAL,0.)).xyz;
	vec2 xy=(n.rg*2.-1.)*vec2(normal_scale,-normal_scale);
	point_normal=normalize(point_normal+vec3(xy.x,0.,xy.y)*(1.-smoothstep(19.,57.,distance_m)));
	NORMAL=normalize((VIEW_MATRIX*vec4(point_normal,0.)).xyz);
	ALBEDO=pigment;
	ROUGHNESS=clamp(n.z,.186,.961);
	SPECULAR=.41;
}

