shader_type spatial;
render_mode unshaded,cull_disabled,fog_disabled,depth_test_disabled,depth_draw_never;
#define SPATIAL_FOCUS
#include "res://shaders/focus_lens.gdshaderinc"
uniform float crown;

void vertex(){
	vec2 p=(UV*2.-1.)*(extent+pad);
	float over=max(abs(p.x)-(extent.x-extent.y),0.);
	float h=max(0.,1.-dot(vec2(over,p.y),vec2(over,p.y))/(extent.y*extent.y));
	VERTEX.z+=crown*sqrt(h);
}

void fragment(){
	vec4 layer=focus_at(UV,SCREEN_UV,1./VIEWPORT_SIZE,VIEW.xy);
	ALBEDO=layer.rgb;
	ALPHA=layer.a;
}
