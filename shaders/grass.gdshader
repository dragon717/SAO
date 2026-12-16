shader_type spatial;
#include "res://shaders/howl_weather.gdshaderinc"
render_mode cull_disabled, diffuse_lambert_wrap, specular_disabled;
#include "res://shaders/meadow_wind.gdshaderinc"
uniform sampler2D field : filter_nearest, repeat_disable;
uniform bool first_shoots=false;
uniform float germination=0.;
uniform float arrival_radius=-1.;
uniform vec2 foot_offset=vec2(0.);
uniform float opening=1.;
uniform bool petals=false;
uniform bool first_floor_light=false;
uniform bool bloom_only=false;
uniform vec3 step_point=vec3(0.,-100.,0.);
uniform vec4 gust=vec4(0.);
uniform vec4 lift_floor=vec4(0.);
uniform vec4 cottage=vec4(1000.,1000.,1.,0.);
uniform vec4 farm=vec4(1000.,1000.,1.,0.);
bool inside(vec2 p,vec4 footprint){
	vec2 d=p-footprint.xy;
	return abs(dot(d,footprint.zw))<2.232 && abs(dot(d,vec2(-footprint.w,footprint.z)))<2.076;
}
varying vec3 tint;
void vertex(){
	vec3 origin=MODEL_MATRIX[3].xyz;
	vec3 state=textureLod(field,(origin.xz+64.)/128.,0.).rgb;
	float tip=clamp(VERTEX.y,0.,1.);
	float front=distance(origin.xz,vec2(.2,11.4)+foot_offset)-opening*82.;
	float run=1.-smoothstep(-4.,1.7,front);
	float growth=mix(petals?.12:.38,1.,run);
	if(first_shoots){
		float r=distance(origin.xz,vec2(.2,11.4)+foot_offset);
		growth=smoothstep(.0,.58,world_time-germination-r*.62)*(1.-smoothstep(.72,1.,opening)*.65);
		if(arrival_radius>=0.){
			growth=smoothstep(.01,.43,arrival_radius-r);
			if(!petals)VERTEX.y*=mix(.21,.76,smoothstep(1.51,2.28,r));
		}
	}
	if(bloom_only){growth*=state.b;}
	growth*=1.-state.r;
	if(lift_floor.w>0.){
		float radius=distance(lift_floor.xy,origin.xz);
		growth*=mix(1.,smoothstep(1.66,2.09,radius),lift_floor.w);
	}
	if(inside(origin.xz,cottage) || inside(origin.xz,farm)){growth=.0;}
	VERTEX.y*=1.+state.b*.39;
	float wind=meadow_wind(origin.xz)+.54*exp(-abs(front)*.36);
	vec2 away=origin.xz-step_point.xz;
	float bend=(1.-smoothstep(.09,.67,length(away)))*(1.-smoothstep(.26,.76,abs(origin.y-step_point.y)));
	vec2 outflow=origin.xz-gust.xy;
	float force=gust.w*(1.-smoothstep(0.,max(.01,gust.z),length(outflow)));
	vec2 offset=wind*vec2(.16,.074)+bend*away*.77+force*normalize(outflow+vec2(.0001))*.51;
	mat2 rot=mat2(MODEL_MATRIX[0].xz,MODEL_MATRIX[2].xz);
	VERTEX.xz+=transpose(rot)*offset*tip*tip/(petals?.085:1.);
	VERTEX.y*=1.-.41*bend-.36*force;
	VERTEX*=growth;
	NORMAL=vec3(0.,1.,0.);
	float colour=.73+.10*sin(origin.x*.63+origin.z*.29)+.07*cos(origin.z*.73-origin.x*.48)+wind*.19;
	vec3 c=pow(COLOR.rgb,vec3(1.74))*mix(vec3(.38,.49,.51),vec3(1.28,1.26,.84),tip)*colour;
	if(petals){c=mix(vec3(.06,.27,.047),COLOR.rgb,smoothstep(.78,.87,tip));}
	if(first_floor_light && voyage_light.w<.0){
		float dry=.5+.22*sin(origin.x*.31+origin.z*.25)+.14*cos(origin.x*.735-origin.z*.341);
		vec3 summer=mix(vec3(.059,.144,.041),vec3(.284,.291,.081),dry);
		if(petals){
			float hue=dot(c,vec3(.262,.647,.091));
			c=mix(c,vec3(hue),.427)*(.419+.393*tip);
		}else{
			c=mix(c,summer*mix(.22,1.16,tip)*(.72+colour*.41),.763);
		}
	}
	if(voyage_light.w>=0.)c=field_palette(c,origin);
	tint=mix(c,vec3(.55,.79,.89),state.g*.84);
}
void fragment(){
	ALBEDO=tint;
	BACKLIGHT=tint*.19;
	ROUGHNESS=.91;
	if(bloom_only){EMISSION=tint*evening*.52;}
	if(first_shoots && arrival_radius>=0.)EMISSION=tint*.38;
}
