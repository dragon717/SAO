shader_type spatial;
#include "res://shaders/howl_weather.gdshaderinc"
render_mode cull_disabled,world_vertex_coords,diffuse_lambert_wrap,specular_disabled;
#include "res://shaders/meadow_wind.gdshaderinc"
uniform sampler2D foliage : source_color, filter_linear_mipmap, repeat_disable;
uniform bool fir=false;
uniform bool first_floor_light=false;
varying vec3 tint;
void vertex(){
	float lift=1.-UV.y;
	float angle=meadow_wind(VERTEX.xz);
	VERTEX.xz+=vec2(.086,.044)*angle*(fir?smoothstep(.06,.93,lift):(.34+.76*lift));
	NORMAL=vec3(0.,1.,0.);
	tint=voyage_light.w<0.?COLOR.rgb:field_palette(COLOR.rgb,VERTEX);
}
void fragment(){
	vec4 leaf=texture(foliage,UV);
	ALPHA=leaf.a;
	ALPHA_SCISSOR_THRESHOLD=fir?.4:.54;
	vec3 pigment=leaf.rgb*tint;
	if(first_floor_light && voyage_light.w<.0){
		vec3 grey=vec3(dot(pigment,vec3(.219,.699,.082)));
		pigment=mix(pigment,grey,.231)*vec3(.86,.757,.827);
	}
	ALBEDO=pigment*1.12;
	ROUGHNESS=.92;
	EMISSION=pigment*vec3(.06,.1,.14);
	BACKLIGHT=.14*pigment;
	if(voyage_light.w>=0.){
		float sunward=clamp(dot(normalize(mat3(INV_VIEW_MATRIX)*(-VIEW)),voyage_light.xyz),.0,1.);
		float crown=1.-smoothstep(.0,.82,UV.y);
		BACKLIGHT+=vec3(1.24,1.03,.37)*pigment*crown*.65;
		EMISSION+=pigment*crown*mix(vec3(.125,.21,.097),vec3(.416,.232,.132),voyage_weather.y);
		EMISSION+=vec3(.429,.365,.152)*pow(sunward,6.)*crown*voyage_light.w;
	}
}
