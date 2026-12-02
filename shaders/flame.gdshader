shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform float simulation_time = 0.0;
varying float seed;
float hash(vec2 p){p=fract(p*vec2(.1031,.11369));p+=dot(p,p.yx+19.19);return fract((p.x+p.y)*p.x);}
float noise2(vec2 p){
	vec2 i=floor(p),u=fract(p); u=u*u*(3.-2.*u);
	return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
void vertex(){
	seed=MODEL_MATRIX[3].x*13.3+MODEL_MATRIX[3].z*.83;
	vec3 side=normalize(vec3(INV_VIEW_MATRIX[0].x,0.,INV_VIEW_MATRIX[0].z));
	vec3 top=vec3(0.,length(MODEL_MATRIX[1].xyz),0.);
	MODELVIEW_MATRIX=VIEW_MATRIX*mat4(vec4(side*length(MODEL_MATRIX[0].xyz),0.),vec4(top,0.),vec4(cross(side,vec3(0,1,0)),0.),MODEL_MATRIX[3]);
}
void fragment(){
	float h=1.-UV.y;
	float t=simulation_time;
	float drift=noise2(vec2(seed+h*3.2,-t*1.9))-.5;
	vec2 p=vec2((UV.x-.5)*2.+drift*h*.72,h);
	float flow=noise2(p*vec2(4.,3.)+vec2(seed,-t*3.4));
	float detail=noise2(p*vec2(10.,7.)+vec2(seed*1.4,-t*6.));
	float envelope=(1.-h)*.88-abs(p.x)+(flow-.5)*.69+(detail-.5)*.19;
	float body=smoothstep(-.11,.29,envelope);
	float core=smoothstep(.18,.80,envelope+flow*.23);
	float alpha=body*smoothstep(0.,.14,h)*(1.-smoothstep(.82,1.,h))*(.52+.35*flow);
	if(alpha<.025){discard;}
	ALBEDO=mix(vec3(.91,.13,.018),vec3(2.8,1.42,.24),core);
	ALPHA=alpha;
}
