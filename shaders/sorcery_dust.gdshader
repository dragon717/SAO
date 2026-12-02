shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never;
varying vec4 state;
void vertex(){
	state=INSTANCE_CUSTOM;
	vec4 center=VIEW_MATRIX*vec4(MODEL_MATRIX[3].xyz,1.);
	vec2 scale=vec2(length(MODEL_MATRIX[0].xyz),length(MODEL_MATRIX[1].xyz));
	center.xy+=VERTEX.xy*scale;
	POSITION=PROJECTION_MATRIX*center;
}
float hash(vec2 p){return fract(sin(dot(p,vec2(13.57,39.41)))*4375.6);}
float noise(vec2 p){
	vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
	return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void fragment(){
	vec2 p=UV*2.-1.;
	float u=state.x, kind=state.y, seed=state.z, heat=state.w;
	float fade=1.-smoothstep(.42,1.,u);
	if(kind<.5){
		float n=noise(p*2.7+seed*19.+vec2(.3,-u))+noise(p*6.1-seed*9.)*.30;
		float a=1.-smoothstep(.26,.93,length(p)+(n-.67)*.42);
		vec3 dust=mix(vec3(.12,.145,.16),vec3(.45,.44,.37),n*.77);
		ALBEDO=mix(dust,vec3(.73,.33,.085),heat*.48*(1.-u));
		ALPHA=a*fade*.47;
	}else{
		float r=length(p);
		ALBEDO=mix(vec3(.44,.72,.72),mix(vec3(2.9,.47,.035),vec3(3.4,1.9,.39),1.-smoothstep(.03,.45,r)),heat);
		ALPHA=(1.-smoothstep(.20,.93,r))*fade;
	}
	if(ALPHA<.015){discard;}
}
