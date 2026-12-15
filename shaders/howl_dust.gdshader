shader_type spatial;
render_mode blend_add,depth_draw_never,cull_disabled,ambient_light_disabled,fog_disabled;
uniform float clock;
varying float visibility;
void vertex(){
	vec4 seed=INSTANCE_CUSTOM;
	float t=clock*(.35+.26*seed.y)+TAU*seed.x;
	vec3 drift=vec3(.255*sin(.649*t+seed.z*21.),.205*cos(.881*t+seed.w*31.),.319*sin(t+seed.x*8.));
	vec3 world=MODEL_MATRIX[3].xyz+drift;
	float distance0=distance(world,INV_VIEW_MATRIX[3].xyz);
	float r=.0041+.005*seed.z*seed.z;
	float coc=.027*(1.-smoothstep(.0,1.24,distance0));
	vec3 q=(VIEW_MATRIX*vec4(world,1.)).xyz;
	q.xy+=VERTEX.xy*(r+coc+.003*distance0);
	POSITION=PROJECTION_MATRIX*vec4(q,1.);
	VERTEX=(inverse(MODEL_MATRIX)*vec4(world,1.)).xyz;
	visibility=smoothstep(.25,.845,distance0)*(1.-smoothstep(5.1,11.,distance0))*(.43+.36*seed.w+.21*sin(t*2.1));
}
void fragment(){
	float r=length(2.*UV-1.);
	float a=(1.-smoothstep(.064,.63,r))+.113*(1.-smoothstep(.1,1.,r));
	ALBEDO=vec3(1.,.847,.619);
	ALPHA=visibility*a*.442;
}
void light(){
	if(LIGHT_IS_DIRECTIONAL){
		DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(.42+1.41*pow(max(0.,dot(LIGHT,-VIEW)),3.));
	}
}
