shader_type spatial;
render_mode unshaded, cull_disabled,shadows_disabled,depth_draw_never;
instance uniform float clock;
instance uniform vec3 tint;
void fragment(){
	float front=clamp(clock*3.33,0.,1.);
	float mask=1.-smoothstep(front-.013,front,UV.x);
	float distance_to_seam=abs(UV.y-.5)*2.;
	float spark=1.-smoothstep(.014,.34,distance_to_seam);
	float glow=1.-smoothstep(.14,.79,clock);
	ALBEDO=mix(vec3(.062,.018,.016),tint*1.61+vec3(.53,.157,.02),spark*glow);
	ALPHA=mask*(1.-smoothstep(.72,1.,clock))*(1.-smoothstep(.545,.997,distance_to_seam));
}
