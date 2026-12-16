shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, shadows_disabled;
uniform float world_time;
varying float glint;

void vertex(){
	// The motes orbit a physical point. Only their small luminous footprint faces the eye.
	float seed = float(INSTANCE_ID) * .61803399;
	float phase = fract(seed * 3.17 + .071*world_time);
	float theta = seed * 6.283185 + .092*world_time;
	float radius = 1.28 + .98*fract(seed*7.491);
	vec3 centre = vec3(radius*cos(theta),mix(-2.81,2.43,phase),radius*sin(theta));
	vec3 eye = (MODELVIEW_MATRIX*vec4(centre,1.)).xyz;
	float d = length(eye);
	glint = sin(phase*3.14159) * smoothstep(1.,3.,d) * (1.-smoothstep(21.,40.,d));
	glint *= .39 + .61*pow(.5+.5*sin(theta*8.+world_time*1.7),4.);
	eye.xy += VERTEX.xy * (.059+.072*fract(seed*19.));
	POSITION = PROJECTION_MATRIX*vec4(eye,1.);
}
void fragment(){
	vec2 v = (UV-.5)*2.;
	float r = dot(v,v);
	ALBEDO = vec3(.21,.91,1.45);
	ALPHA = glint*(.37*exp(-4.*r)+.63*exp(-24.*r));
}
