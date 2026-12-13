shader_type spatial;
render_mode cull_disabled,world_vertex_coords,diffuse_lambert_wrap,specular_disabled;
#include "res://shaders/meadow_wind.gdshaderinc"
uniform sampler2D foliage : source_color, filter_linear_mipmap, repeat_disable;
uniform bool fir=false;
varying vec3 tint;
void vertex(){
	float lift=1.-UV.y;
	float angle=meadow_wind(VERTEX.xz);
	VERTEX.xz+=vec2(.086,.044)*angle*(fir?smoothstep(.06,.93,lift):(.34+.76*lift));
	NORMAL=vec3(0.,1.,0.);
	tint=COLOR.rgb;
}
void fragment(){
	vec4 leaf=texture(foliage,UV);
	ALPHA=leaf.a;
	ALPHA_SCISSOR_THRESHOLD=fir?.4:.54;
	vec3 pigment=leaf.rgb*tint;
	ALBEDO=pigment*1.12;
	ROUGHNESS=.92;
	EMISSION=pigment*vec3(.06,.1,.14);
	BACKLIGHT=.14*pigment;
}
