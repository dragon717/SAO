shader_type spatial;
#include "res://shaders/howl_weather.gdshaderinc"
#include "res://shaders/stream_light.gdshaderinc"
uniform sampler2D heat : filter_linear,repeat_disable,hint_default_black;
uniform sampler2D field : filter_linear, repeat_disable;
uniform sampler2D bank_contact : filter_linear_mipmap, repeat_disable;
uniform bool first_floor_light=false;
uniform sampler2DArray soil_skin : source_color,filter_linear_mipmap_anisotropic,repeat_enable;
uniform sampler2DArray soil_bump : filter_linear_mipmap,repeat_enable;
uniform int pasture_layer=0;
uniform int trail_layer=0;
uniform float relief_strength=.81;
varying vec3 wp;
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise2(vec2 p){vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);}
void fragment(){
	float n=noise2(wp.xz*.65)*.48+noise2(wp.xz*.16)*.35+noise2(wp.xz*4.2)*.17;
	float path=min(abs(wp.x-1.8*sin(wp.z*.14)),abs(wp.z+4.+1.35*sin(.26*wp.x)));
	float trail=1.-smoothstep(.82,1.49,path+(n-.5)*1.35);

	vec3 base=mix(vec3(.047,.18,.042),vec3(.23,.48,.08),n);
	base=mix(base,mix(vec3(.44,.29,.15),vec3(.64,.49,.28),n),trail);
	vec3 sand=mix(vec3(.45,.31,.145),vec3(.89,.74,.44),n);
	sand*=.76+.24*smoothstep(-.16,-.045,wp.y);
	vec3 bed=mix(vec3(.11,.22,.17),vec3(.4,.45,.24),n);
	float green=smoothstep(.02,.97,COLOR.r+(n-.5)*.52);
	base=mix(mix(sand,bed,COLOR.b),base,green);
	if(first_floor_light && voyage_light.w<.0){
		vec3 lawn=vec3(wp.xz/2.51,float(pasture_layer));
		vec3 stones=vec3(wp.xz/2.5,float(trail_layer));
		vec3 turf=texture(soil_skin,lawn).rgb*vec3(.84,1.39,.67);
		vec3 dirt=texture(soil_skin,stones).rgb*vec3(1.17,1.12,1.01);
		vec3 scan=mix(turf,dirt,trail)*(.851+.433*noise2(wp.xz*.281));
		base=mix(base*vec3(1.,.762,.717),scan,.712*green);
		vec2 xy=mix(texture(soil_bump,lawn).xy,texture(soil_bump,stones).xy,trail)*2.-1.;
		vec3 world=(INV_VIEW_MATRIX*vec4(NORMAL,0.)).xyz;
		float weight=green*relief_strength*(1.-smoothstep(15.,47.,distance(wp,CAMERA_POSITION_WORLD)));
		NORMAL=normalize((VIEW_MATRIX*vec4(normalize(world+vec3(xy.x,.0,-xy.y)*weight),0.)).xyz);
	}
	vec4 state=texture(field,(wp.xz+64.)/128.);
	base=mix(base,vec3(.083,.064,.052),state.r*.96);
	base=mix(base,vec3(.65,.83,.89),state.g*.86);
	base=mix(base,vec3(.20,.49,.125),state.b*green*(1.-trail)*.58);
	float grain=noise2(wp.xz*18.);
	base*=.86+.21*grain+.085*noise2(wp.xz*7.8);
	float shade=texture(bank_contact,vec2((wp.x-5.)/16.,(wp.z+64.)/128.)).r;
	base*=1.-shade*.69;
	float immersed=smoothstep(.165,.35,-wp.y)*(1.-state.g);
	if(immersed>.001){
		float l=light_lace(wp.xz);
		base=mix(base,vec3(.11,.28,.21)*(.67+grain*.73),immersed*.53);
		base+=vec3(.38,.51,.35)*l*immersed;
	}
	float glow=texture(heat,(wp.xz+64.)/128.).r;
	if(glow>.01){
		float spark=smoothstep(.52,.736,grain+.12*sin(world_time*6.+wp.z*3.));
		EMISSION=vec3(.31,.035,.006)*glow*glow+vec3(1.16,.172,.016)*spark*glow;
	}
	if(voyage_light.w>=0.)base=field_palette(base,wp);
	float soaked=1.-state.a;
	ALBEDO=mix(base,base*vec3(.51,.65,.74),soaked);
	ROUGHNESS=mix(.95,.23,soaked);
	SPECULAR=.28+.37*soaked;
}
