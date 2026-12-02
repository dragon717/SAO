shader_type spatial;
render_mode unshaded, cull_disabled;
varying vec2 world_xz;
void vertex(){ world_xz=(MODEL_MATRIX*vec4(VERTEX,1.)).xz; }
float wave(vec2 p){ return sin(p.x+sin(p.y*.8))+cos(p.y*.86+sin(p.x*.7)); }
void fragment(){
	vec2 p=world_xz*.10+vec2(TIME*.017,TIME*.005);
	float n=wave(p)*.55+wave(p*2.3)*.23+wave(p*5.7)*.08;
	ALBEDO=mix(vec3(.49,.66,.78),vec3(.93,.95,.93),smoothstep(-1.15,.94,n));
}
