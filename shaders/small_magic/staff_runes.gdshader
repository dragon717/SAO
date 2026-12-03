// Small Magic v2.2.1 src/staff.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
uniform sampler2D tRunes : filter_linear,repeat_disable;
instance uniform vec4 tint : source_color = vec4(.35,.83,1.,1.);
instance uniform float uNow;
instance uniform float uPower=1.;
void fragment(){
	ALBEDO=tint.rgb*texture(tRunes,UV).r*(1.2+1.2*sin(uNow*1.6-floor(UV.x*8.)))*uPower;
	ALPHA=1.;
}
