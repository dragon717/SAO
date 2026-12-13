shader_type spatial;
render_mode cull_disabled, unshaded, fog_disabled, shadows_disabled;
uniform sampler2D field : repeat_enable, filter_linear_mipmap;
uniform float clock;
uniform float dusk;
varying vec3 p;
void vertex(){
	p=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	vec3 d=normalize(p-INV_VIEW_MATRIX[3].xyz);
	vec2 uv=p.xz*.026;
	float a=texture(field,uv-vec2(.02,-.009)*clock).r;
	float b=texture(field,uv*1.67+.086*a+vec2(.013,.022)*clock).r;
	float c=texture(field,uv*4.23-.118*b+.05*clock).r;
	vec3 sun=normalize(vec3(-.31,.873,-.43));
	float ripple=clamp(b*.42+a*.34+c*.24,.0,1.);
	vec3 ray=normalize(d+vec3((a-.5)*.28,.0,(b-.5)*.32));
	float along=max(.0,dot(ray,sun));
	float flare=pow(along,48.);
	float glitter=smoothstep(.58,.63,ripple+.115*along)*.31+pow(along,429.);
	float hole=smoothstep(.24,.75,d.y+.26*(ripple-.58));
	vec3 sky=mix(vec3(.013,.21,.266),vec3(.126,.572,.519),.34+.41*b);
	vec3 colour=mix(vec3(.003,.132,.16),sky,hole*.81);
	colour+=vec3(.68,.968,.821)*(glitter*.37+flare*.67)*hole;
	ALBEDO=mix(colour,colour*vec3(1.24,.71,.72)+vec3(.12,.036,.012),dusk*.73);
}
