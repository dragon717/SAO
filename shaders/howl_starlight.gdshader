shader_type spatial;
render_mode unshaded,blend_add,depth_draw_never,cull_disabled,fog_disabled;
uniform float time;
void vertex(){
	vec3 mid=MODELVIEW_MATRIX[3].xyz;
	POSITION=PROJECTION_MATRIX*vec4(mid+vec3(VERTEX.xy*length(MODEL_MATRIX[0].xyz),0.),1.);
}
void fragment(){
	vec2 p=UV-.5;
	float r=length(p);
	float a=atan(p.y,p.x+.00001);
	float sweep=.5+.5*sin(4.*a+1.7*time);
	float star=exp(-r*(13.+66.*sweep));
	float inner=exp(-r*r*137.);
	float arc=.34*exp(-abs(r-.221)*213.)*smoothstep(.32,.92,cos(3.*a+time*8.));
	float bright=exp(-r*10.);
	float rays=exp(-abs(p.y)*209.-abs(p.x)*8.6)+exp(-abs(p.x)*252.-abs(p.y)*12.);
	ALBEDO=vec3(.11,.543,.972)*bright*2.92+vec3(.581,.883,1.)*(3.62*star+rays+arc)+vec3(3.52,1.84,.616)*inner;
	ALPHA=1.-smoothstep(.31,.49,r);
}
