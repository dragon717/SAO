// Small Magic v2.2.1 src/hole.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
instance uniform float strength = 1.0;
void fragment(){
	float r=length(UV*2.0-1.0);
	if (r>1.0) discard;
	float d=(r-.96)/.02, d2=(r-.8)/.012;
	ALBEDO=vec3(3.2,2.4,4.2)*(exp(-d*d)+.45*exp(-d2*d2)+.05*smoothstep(.7,.96,r)*step(r,.96));
	ALPHA=strength;
}
