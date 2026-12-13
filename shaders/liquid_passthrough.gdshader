shader_type spatial;
render_mode unshaded,cull_disabled,fog_disabled;
#include "res://shaders/liquid_field.gdshaderinc"
void fragment(){
	vec2 p=UV*vec2(1280.,720.);
	vec4 f=glass_field(p);
	Lens g=lens_at(p,f,VIEW.xy);
	if(f.x>14.){ discard; }
	float mask=under_letters(p);
	float rim=length(g.shine);
	ALBEDO=mix(g.tint*g.tint*.29,vec3(.015,.033,.052),mask)+g.shine;
	ALPHA=mix(g.shadow,clamp(.08+g.fog*.42+mask*.43+rim*.54,.08,.95),g.alpha);
}
