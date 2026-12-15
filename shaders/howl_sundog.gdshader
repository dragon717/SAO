shader_type spatial;
render_mode unshaded, blend_add, depth_test_disabled, depth_draw_never, cull_disabled, fog_disabled;
uniform sampler2D live_depth : hint_depth_texture, repeat_disable, filter_nearest;
uniform vec3 sun_ray;
uniform float day;
uniform float dusk;
varying flat vec3 disk;
varying flat float magnification;

void vertex(){
	POSITION=vec4(VERTEX.xy,1.,1.);
	vec4 projected=PROJECTION_MATRIX*VIEW_MATRIX*vec4(sun_ray,0.);
	magnification=abs(PROJECTION_MATRIX[1][1]);
	disk=vec3(projected.xy*vec2(.5,.5)/max(.0001,projected.w)+.5,projected.w);
}
float transmission(vec2 center,vec2 step_uv){
	// Reverse-Z sky only. Sample the solid scene at the apparent disc,
	// including the muntins, hills, the awning, wing tips and any furniture.
	float amount=0.;
	for(int j=0;j<21;j++){
		float index=float(j);
		float theta=index*2.399963;
		vec2 offset=vec2(cos(theta),sin(theta))*sqrt((index+.5)/21.);
		float depth=textureLod(live_depth,center+offset*step_uv,0.).r;
		amount+=1.-smoothstep(.0000002,.000008,depth);
	}
	return amount/21.;
}
float streak(vec2 q,float long_side,float feather){
	float dist=max(0.,abs(q.x)/long_side);
	float thickness=feather*(1.+4.9*dist);
	return exp(-abs(q.y)/thickness-dist*4.6);
}
float iris(vec2 v,float r){
	float a=atan(v.y,v.x+.00001);
	float f=TAU/8.;
	float d=length(v)*cos(floor(.5+a/f)*f-a)/r;
	return 1.-smoothstep(.74,1.,d);
}
void fragment(){
	vec2 margin=min(disk.xy,1.-disk.xy);
	if(disk.z<.02 || min(margin.x,margin.y)<.002 || day<.001)discard;
	vec2 aspect=vec2(VIEWPORT_SIZE.x/VIEWPORT_SIZE.y,1.);
	float clear=transmission(disk.xy,.0091*magnification/aspect);
	float visibility=smoothstep(.022,.91,clear)*smoothstep(.001,.058,min(margin.x,margin.y));
	if(visibility<.0001)discard;
	vec2 sun=(disk.xy-.5)*aspect;
	vec2 p=(SCREEN_UV-.5)*aspect;
	vec2 q=p-sun;
	float r=length(q);
	vec3 warm=mix(vec3(1.,.739,.385),vec3(1.,.377,.084),dusk);
	vec3 tint=warm*(.785*exp(-r*21.)+.139*exp(-r*6.));
	mat2 spin=mat2(vec2(.978,.208),vec2(-.208,.978));
	vec2 d=q*spin;
	tint+=vec3(.704,.813,1.275)*streak(d,.394,.00089)*.54;
	tint+=warm*streak(d.yx,.283,.00128)*.806;
	d*=mat2(vec2(.707,.707),vec2(-.707,.707));
	tint+=warm*(streak(d,.148,.00121)+streak(d.yx,.215,.00087))*.519;
	tint+=vec3(.029,.132,.352)*streak(q,.687,.0021);
	float ghost=length(sun);
	vec3 optical=vec3(.19,.063,.03)*iris(p+sun*.33,.044);
	optical+=vec3(.011,.154,.174)*iris(p+sun*.951,.0183);
	optical+=vec3(.031,.064,.203)*iris(p+sun*.86,.0326);
	optical+=vec3(.052,.033,.083)*iris(p-sun*.38,.0836);
	vec2 b=p+sun*1.369;
	float arc=length(b);
	optical+=vec3(.029,.08,.177)*exp(-abs(arc-.151)*214.)*smoothstep(.0,.022,dot(-sun,b));
	optical+=vec3(.12,.043,.198)*exp(-abs(arc-.157)*189.)*smoothstep(.0,.022,dot(-sun,b));
	tint+=optical*smoothstep(.032,.289,ghost)*.813;
	ALBEDO=tint*visibility*day;
	ALPHA=1.;
}
