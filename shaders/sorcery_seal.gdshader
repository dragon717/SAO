shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never;
uniform sampler2D atlas : source_color, filter_linear_mipmap, repeat_disable;
uniform vec2 tile;
uniform float strength = 1.;
void fragment(){
	vec4 glyph=texture(atlas,(clamp(UV,vec2(.003),vec2(.997))+tile)*.5);
	if(glyph.a<.035){ discard; }
	ALBEDO=glyph.rgb*(1.2+strength*.7);
	ALPHA=glyph.a*clamp(.48+strength*.34,0.,.96);
}
