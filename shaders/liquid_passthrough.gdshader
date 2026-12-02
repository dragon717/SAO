shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled, depth_draw_always;
#include "res://shaders/liquid_field.gdshaderinc"
void fragment(){
	vec4 field=glass_field(UV*vec2(1280.0,720.0));
	vec2 normal=glass_normal(field.x);
	if(field.x>0.65){ discard; }
	ALBEDO=optical_glass(vec3(.25,.28,.32),field,normal);
	ALPHA=((glass_variant==1 ? .24 : .10)+field.y*.46+field.z*.10)*(1.0-smoothstep(-.65,.65,field.x));
}
