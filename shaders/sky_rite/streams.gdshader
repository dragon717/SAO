shader_type spatial;
render_mode cull_disabled, unshaded, blend_mix, fog_disabled, shadows_disabled, depth_draw_never;
uniform float age;
uniform float amount;
uniform float size;
uniform float twist;
uniform float phase;
uniform float gold;
uniform float level;
uniform float tight;
uniform sampler2D field : repeat_enable, filter_linear_mipmap;
varying float crest;
void vertex(){
	// Each curled ribbon is a ruled surface between two helical curves.
	float len=UV.x;
	float k=UV.y-.5;
	float a=phase+len*twist+age*(2.3+phase*.028);
	float w=sin(len*PI);
	float r=size*(.91+.092*sin(len*6.+phase)+.056*sin(a*3.));
	r*=mix(.36+len,1.-pow(len,1.48),tight);
	float y=level*(len-.14)+size*.117*sin(2.*a+age*.75);
	float width=(.11+.081*sin(a*5.))*size*pow(max(0.,w),.68);
	float tilt=.87*sin(a*2.+age);
	VERTEX=vec3(cos(a)*(r+width*k*sin(tilt)),y+width*k*cos(tilt),sin(a)*(r+width*k*sin(tilt)));
	crest=w;
}
void fragment(){
	vec2 u=vec2(UV.x*1.82-age*.68,UV.y*.62+phase);
	float speed=texture(field,u*vec2(.78,1.94)).r;
	float t=abs(2.*UV.y-1.);
	float ink=smoothstep(.47,.57,speed+.27*t);
	vec3 deep=mix(vec3(.015,.184,.567),vec3(1.,.235,.006),gold);
	vec3 sun=mix(vec3(.17,.786,1.08),vec3(1.34,.81,.012),gold);
	vec3 rim=mix(vec3(.79,1.29,1.64),vec3(1.47,1.386,.491),gold);
	vec3 surface=mix(deep,sun,ink);
	surface=mix(surface,rim,smoothstep(.64,.684,speed+.15*t));
	surface=mix(surface,rim,smoothstep(.78,.91,t));
	ALBEDO=surface;
	ALPHA=amount*(.58+.42*ink)*smoothstep(.01,.38,crest)*smoothstep(.12,.36,speed+.14*crest);
}
