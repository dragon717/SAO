shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform float simulation_time = 0.0;
varying float seed;
float hash(vec2 p){p=fract(p*vec2(.1031,.11369));p+=dot(p,p.yx+19.19);return fract((p.x+p.y)*p.x);}
float noise2(vec2 p){vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);}
void vertex(){
	seed=MODEL_MATRIX[3].x*13.3+MODEL_MATRIX[3].z*.83;
	mat4 mv=VIEW_MATRIX*mat4(vec4(INV_VIEW_MATRIX[0].xyz*length(MODEL_MATRIX[0].xyz),0.),vec4(0.,length(MODEL_MATRIX[1].xyz),0.,0.),vec4(INV_VIEW_MATRIX[2].xyz,0.),MODEL_MATRIX[3]);
	MODELVIEW_MATRIX=mv;
}
void fragment(){
	float h=1.-UV.y;
	float n=noise2(vec2(UV.x*4.+seed,h*4.-simulation_time*4.));
	float x=abs((UV.x-.5)*2.+sin(h*5.-simulation_time*3.+seed)*h*.19);
	float body=1.-x/(.91-.64*h)-h*.61+n*.53;
	float alpha=smoothstep(.32,.48,body)*smoothstep(0.,.16,UV.y)*smoothstep(0.,.06,h);
	vec3 col=mix(vec3(.90,.19,.045),vec3(1.,.68,.12),smoothstep(.49,.93,body));
	col=mix(col,vec3(1.,.94,.55),smoothstep(.95,1.21,body)*(1.-h*.66));
	ALBEDO=col;ALPHA=alpha*.90;
}
