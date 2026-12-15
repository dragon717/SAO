shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never,depth_test_disabled,fog_disabled;
uniform sampler2D source : hint_screen_texture,repeat_disable,filter_linear;
uniform sampler2D depth_map : hint_depth_texture,repeat_disable,filter_nearest;
uniform float age;
uniform mat3 entry;
uniform vec3 anchor;

void vertex(){
	POSITION=vec4(VERTEX.xy,1.,1.);
}
float hash(float id){return fract(sin(id*8.321+5.664)*17387.23);}
float streaks(vec2 p,float r,float phase,float count){
	float a=atan(p.y,p.x+.00001)*.15915494+.5;
	float cell=floor(a*count);
	float seed=hash(cell+count);
	float x=abs(fract(a*count)-.5);
	float width=.08+.38*seed;
	float aa=clamp(.00027*count/max(.025,r),.01,.31);
	float lane=1.-smoothstep(width-aa,width+aa,x);
	float span=fract(log(max(.012,r))*.302-phase*(.45+seed*.42)+hash(cell+15.));
	return lane*pow(max(0.,sin(span*3.141593)),3.)*(.28+.72*seed);
}
void fragment(){
	vec2 uv=SCREEN_UV;
	vec2 px=1./VIEWPORT_SIZE;
	vec4 eye=INV_PROJECTION_MATRIX*vec4(uv*2.-1.,1.,1.);
	vec3 ray=transpose(entry)*mat3(INV_VIEW_MATRIX)*normalize(eye.xyz);
	vec2 p=ray.xy/max(.22,-ray.z);
	float r=length(p);
	float shine=smoothstep(1.47,2.12,age)*(1.-smoothstep(2.19,2.59,age));
	vec3 result=vec3(.012,.036,.093);
	float alpha=1.;
	if(age<2.59){
		float phase=max(0.,age-.44);
		float a=streaks(p,r,phase,36.);
		float b=streaks(p.yx,r,phase*1.43,104.);
		float tunnel=1.-smoothstep(.12+.5*phase,1.12+phase,r);
		float core=exp(-r*(14.-11.*shine));
		vec3 blue=vec3(.038,.215,1.)*a+vec3(.02,.91,1.18)*b;
		vec3 glow=vec3(.158,.496,1.04)*.12/max(.15,r);
		result+=(glow+blue+core*vec3(.7,1.14,1.3))*tunnel*smoothstep(.32,.97,age)*smoothstep(.0,.7,-ray.z);
		result=mix(result,vec3(.55,.79,.91),shine);
	}
	if(age>=2.19){
		// Expand from the player's floor anchor through the real depth
		// field. Occluding edges and their parallax come from this eye.
		float depth=texture(depth_map,uv).r;
		vec4 point=INV_PROJECTION_MATRIX*vec4(uv*2.-1.,depth,1.);
		vec3 world=(INV_VIEW_MATRIX*vec4(point.xyz/max(.00001,point.w),1.)).xyz;
		vec2 dx=vec2(px.x*1.24,0.),dy=vec2(0.,px.y*1.24);
		float edges=abs(texture(depth_map,uv+dx).r-texture(depth_map,uv-dx).r)
			+abs(texture(depth_map,uv+dy).r-texture(depth_map,uv-dy).r);
		float line=smoothstep(.028,.119,edges/max(.00015,depth));
		float range_m=depth<.00001?110.:min(110.,length(world-anchor));
		float front=pow(smoothstep(3.02,4.88,age),2.)*131.;
		float width=1.85+front*.14;
		float reveal=1.-smoothstep(front-width,front+width,range_m);
		float crest=exp(-abs(range_m-front)*2./width)*smoothstep(3.,3.33,age);
		vec3 base=texture(source,uv).rgb;
		vec3 sketch=mix(vec3(.029,.046,.074),vec3(.11,.153,.202),smoothstep(.08,.68,base.g));
		sketch+=line*vec3(.68,.84,1.);
		result=mix(sketch,vec3(.55,.79,.91),shine);
		result+=vec3(.12,.64,1.)*crest;
		alpha=1.-reveal;
	}
	ALBEDO=result;
	ALPHA=alpha;
}
