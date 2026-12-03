// Exposure curve of the original blast, src/page.js (Patch, MIT).
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, depth_test_disabled, blend_mul;
instance uniform float blaze;
void vertex(){POSITION=vec4(VERTEX.xy*2.,1.,1.);}
void fragment(){
	ALBEDO=mix(vec3(1.),vec3(.55,.25,.16),min(1.,blaze*1.2));
	ALPHA=1.;
}
