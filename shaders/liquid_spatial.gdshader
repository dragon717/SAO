shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled, depth_draw_always;
#include "res://shaders/liquid_field.gdshaderinc"
// Godot's Mobile shader compiler rewrites this hint and its UV for the current multiview layer.
uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_linear;
void fragment(){
	vec4 field=glass_field(UV*vec2(1280.0,720.0));
	vec2 normal=glass_normal(field.x);
	if(field.x>0.65){ discard; }
	vec2 bend=normal*lens_shift(field.x)/VIEWPORT_SIZE;
	vec2 uv=clamp(SCREEN_UV+bend,vec2(.001),vec2(.999));
	vec3 scene=texture(scene_color,uv).rgb;
	float mask=under_letters(UV*vec2(1280.,720.));
	if(mask>.001){
		vec2 t=(vec2(1.)/VIEWPORT_SIZE)*mix(2.2,4.5,thickness);
		// Two-dimensional binomial Gaussian: center 4/16, edges 2/16, corners 1/16.
		vec3 sum=scene*4.;
		sum+=2.*(texture(scene_color,uv+vec2(t.x,0)).rgb+texture(scene_color,uv-vec2(t.x,0)).rgb+
			texture(scene_color,uv+vec2(0,t.y)).rgb+texture(scene_color,uv-vec2(0,t.y)).rgb);
		sum+=texture(scene_color,uv+t).rgb+texture(scene_color,uv-t).rgb+
			texture(scene_color,uv+vec2(t.x,-t.y)).rgb+texture(scene_color,uv+vec2(-t.x,t.y)).rgb;
		scene=mix(scene,sum*(.70/16.),mask);
	}
	ALBEDO=optical_glass(scene,field,normal);
	ALPHA=1.0-smoothstep(-.65,.65,field.x);
}
