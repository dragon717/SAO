shader_type spatial;
render_mode unshaded, blend_add, cull_back, depth_draw_never, shadows_disabled, fog_disabled;
uniform sampler2D field : filter_linear_mipmap, repeat_enable;
uniform float clock;
varying vec3 p;
void vertex(){
	p=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	float h=clamp((p.y+24.)/19.2,.0,1.);
	float fade=smoothstep(.03,.32,h)*(1.-smoothstep(.88,.99,h));
	float profile=abs(dot(NORMAL,VIEW));
	vec2 ray=(p.xz+vec2(.31,.43)*p.y)*.11;
	float scatter=texture(field,ray+.014*clock).r;
	float light=smoothstep(.26,.67,scatter);
	float drop=1.-smoothstep(12.,38.,length(VERTEX));
	ALBEDO=vec3(.44,.789,.63);
	ALPHA=drop*profile*profile*fade*light*.124;
}
