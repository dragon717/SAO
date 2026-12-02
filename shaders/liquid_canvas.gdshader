shader_type canvas_item;
render_mode unshaded;
#include "res://shaders/liquid_field.gdshaderinc"
uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_linear;

void fragment(){
	vec4 field=glass_field(UV*vec2(1280.0,720.0));
	vec2 normal=glass_normal(field.x);
	if(field.x>0.75){ discard; }
	vec2 bend=normal*SCREEN_PIXEL_SIZE*lens_shift(field.x);
	vec2 uv=clamp(SCREEN_UV+bend,vec2(.001),vec2(.999));
	vec3 scene=texture(scene_color,uv).rgb;
	if(glass_variant==1){
		vec2 tap=SCREEN_PIXEL_SIZE*3.0;
		scene=scene*.40
			+.15*(texture(scene_color,uv+vec2(tap.x,0.)).rgb+texture(scene_color,uv-vec2(tap.x,0.)).rgb
			+texture(scene_color,uv+vec2(0.,tap.y)).rgb+texture(scene_color,uv-vec2(0.,tap.y)).rgb);
	}else if(glass_variant==2){
		scene.r=texture(scene_color,clamp(uv+bend*.065,vec2(.001),vec2(.999))).r;
		scene.b=texture(scene_color,clamp(uv-bend*.065,vec2(.001),vec2(.999))).b;
	}
	COLOR=vec4(optical_glass(scene,field,normal),1.0-smoothstep(-.75,.75,field.x));
}
