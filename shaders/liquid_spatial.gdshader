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
	if(glass_variant==1){
		vec2 tap=vec2(2.4)/VIEWPORT_SIZE;
		scene=scene*.40+.15*(texture(scene_color,uv+tap).rgb+texture(scene_color,uv-tap).rgb
			+texture(scene_color,uv+vec2(tap.x,-tap.y)).rgb+texture(scene_color,uv+vec2(-tap.x,tap.y)).rgb);
	}
	if(glass_variant==2){
		scene.r=texture(scene_color,uv+bend*.045).r;
		scene.b=texture(scene_color,uv-bend*.045).b;
	}
	ALBEDO=optical_glass(scene,field,normal);
	ALPHA=1.0-smoothstep(-.65,.65,field.x);
}
