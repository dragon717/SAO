shader_type spatial;
render_mode cull_disabled;
uniform sampler2D field : filter_nearest, repeat_disable;
varying vec3 wp;
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
void fragment(){
	float ice=texture(field,(wp.xz+64.)/128.).g;
	float a=sin(wp.z*5.+wp.x*.6+sin(wp.x*1.7+TIME*.54)*2.+TIME*1.7);
	float b=sin(wp.z*2.4-wp.x*2.3-TIME*.58);
	float glint=smoothstep(.78,1.,a*b);
	vec3 river=mix(vec3(.09,.51,.59),vec3(.50,.86,.85),glint*.61+(b+1.)*.1);
	vec3 frost=mix(vec3(.62,.81,.89),vec3(.91,.98,1.),smoothstep(.965,1.,sin(wp.z*3.+sin(wp.x*3.))));
	ALBEDO=mix(river,frost,ice);ROUGHNESS=.33;SPECULAR=.6;
}
