shader_type spatial;
render_mode cull_disabled,specular_disabled;
#include "res://shaders/element_optics.gdshaderinc"
#include "res://shaders/painted_fibre.gdshaderinc"
#include "res://shaders/skin_weights.gdshaderinc"
uniform bool has_pelage=false;
uniform bool boar=false;
uniform sampler2D climate : filter_linear,repeat_enable;
varying float frozen;
instance uniform int coat_kind=0;
instance uniform float nap_time=0.;
varying vec3 fibre;
uniform vec4 base_color : source_color=vec4(1.);
instance uniform vec4 element=vec4(0.,0.,0.,1.);
varying vec3 local;

void vertex(){
	local=VERTEX;
	fibre=normalize((MODELVIEW_MATRIX*vec4(coat_kind==2?vec3(0.,-.24,1.):vec3(.13,-1.,.05),0.)).xyz);
	if(coat_kind==4){
		vec3 radial=(VERTEX-vec3(0.,.041,0.))/vec3(.0446,.043,.0425);
		vec3 n=normalize(radial);
		float tip=smoothstep(1.,1.29,length(radial));
		float phase=nap_time*4.2+3.1*n.x+4.*n.z;
		vec3 breeze=vec3(sin(phase),.52*cos(phase+3.*n.y),.48*sin(phase*.75));
		VERTEX+=.00186*tip*(breeze-n*dot(n,breeze))*(1.-element.y);
		NORMAL=n;
		fibre=normalize(mat3(MODELVIEW_MATRIX)*(n+vec3(.1,-.28,-.21)));
	}
}
void fragment(){
	if(coat_kind==4 && !FRONT_FACING){NORMAL=-NORMAL;}
	vec3 c=COLOR.rgb*base_color.rgb;
	ALBEDO=c;
	if(paint_style==1){ALBEDO*=vec3(1.08,1.0,.94);}
	if(paint_style==2){ALBEDO=mix(ALBEDO,vec3(dot(ALBEDO,vec3(.21,.72,.07))),.11);}
	ROUGHNESS=.89;
	EMISSION=c*vec3(.17,.18,.225);
	frozen=element.y;
	if(has_pelage){
		vec2 root=vec2(.5+atan(local.x,local.z+.00001)/TAU,clamp(boar?local.y+.5:local.y/2.665,.024,.976));
		vec4 p=texture(climate,root);
		frozen=p.z;
		ALBEDO=mix(c*(.871-.285*p.y),vec3(.081,.043,.022),p.w*.72);
		ALBEDO=mix(ALBEDO,vec3(.39,.63,.74),p.z*.28);
		EMISSION=ALBEDO*vec3(.16,.18,.21)+p.x*vec3(.41,.074,.005)+element.z*vec3(.03,.088,.02);
	}else if(dot(element.xyz,vec3(1.))>.001 || element.w<.999){
		float grain=mineral(local);
		ALBEDO=element_tint(c,element,grain);
		EMISSION+=element_glow(element,grain);
	}
}
void light(){
	float nl=dot(NORMAL,LIGHT);
	float shade=paint_band(nl);
	float rim=smoothstep(.66,.97,1.-abs(dot(VIEW,NORMAL)))*max(.0,nl);
	vec3 tint=mix(vec3(.17,.15,.29),vec3(.89,.86,.8),shade);
	if(LIGHT_IS_DIRECTIONAL){
		if(frozen>.01){
			vec3 lobes=film_response(NORMAL,LIGHT,VIEW,frozen);
			DIFFUSE_LIGHT+=frozen*(has_pelage?.34:1.)*LIGHT_COLOR*ATTENUATION*vec3(.34,.58,.77)*(.14*lobes.x+.37*lobes.y+.72*lobes.z)/PI;
		}
		if(coat_kind==1 || coat_kind==2 || coat_kind==4){
			vec3 response=fibre_light(normalize(fibre),NORMAL,LIGHT,VIEW,frozen,use_thaw_network);
			float lobe=paint_style==0?smoothstep(.34,.66,response.x):response.x;
			vec3 sheen=vec3(.098,.092,.081)*lobe+vec3(.055,.032,.015)*response.y+vec3(.085,.094,.11)*response.z;
			float gain=coat_kind==4?.24:1.;
			SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*sheen*(.13+.19*shade)*(paint_style==1?1.38:1.)*gain;
		}
		if((coat_kind==3 || coat_kind==0) && use_thaw_network){
			float half_angle=sqrt(max(0.,1.-clamp(dot(NORMAL,normalize(VIEW+LIGHT+vec3(.0001))),0.,1.)));
			vec3 response=skin_response(vec4(.5+.5*nl,half_angle,1.-clamp(dot(NORMAL,VIEW),0.,1.),0.));
			tint=mix(tint,vec3(.22,.19,.29)+vec3(.69,.67,.63)*response.x+response.y*vec3(.18,.056,.039),coat_kind==3?.53:.23);
		}
		DIFFUSE_LIGHT+=(tint*(.86+.14*nl)+vec3(.51,.35,.17)*rim)*LIGHT_COLOR*ATTENUATION/PI;
	}else{
		DIFFUSE_LIGHT+=min(vec3(.22),LIGHT_COLOR*ATTENUATION/PI)*max(.0,nl);
	}
}
