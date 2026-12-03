// The warm afterimage is composited above transparent smoke and particles.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, depth_test_disabled, blend_add;
instance uniform float blaze;
void vertex(){POSITION=vec4(VERTEX.xy*2.,1.,1.);}
void fragment(){
	ALBEDO=vec3(1.,.33,.08)*min(blaze,1.2)*.6;
	ALPHA=1.;
}
