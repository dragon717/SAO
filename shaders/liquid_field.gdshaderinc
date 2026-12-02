// All distances use the shared 1280 x 720 layout, independent of the XR eye texture size.
uniform int pane_count=0;
uniform vec4 pane_bounds[32];
uniform vec4 pane_style[32]; // radius, amber selection, focus, caution
uniform int text_count=0;
uniform vec4 text_bounds[40];
uniform float thickness : hint_range(0.0,1.0)=0.78;
uniform vec4 flow_box=vec4(0.);
uniform float rail_flow : hint_range(0.0,1.0)=0.0;
uniform vec2 focus_point=vec2(-10000.0);

float rounded_box(vec2 p,vec2 half_size,float r){
	vec2 q=abs(p)-half_size+r;
	return length(max(q,vec2(0.0)))+min(max(q.x,q.y),0.0)-r;
}
float under_letters(vec2 p){
	float d=10000.;
	for(int i=0;i<text_count;i++){
		vec4 b=text_bounds[i];
		d=min(d,rounded_box(p-b.xy,b.zw,3.0));
	}
	return 1.0-smoothstep(-1.,3.,d);
}
vec4 glass_field(vec2 p){
	float surface=10000., rim=0., accent=0., danger=0.;
	float glint=exp(-length(p-focus_point)*.022);
	float zone=1.-smoothstep(-4.,12.,rounded_box(p-flow_box.xy,flow_box.zw,0.));
	float k=mix(10.,50.,rail_flow*zone);
	for(int i=0;i<pane_count;i++){
		vec4 b=pane_bounds[i], s=pane_style[i];
		float d=rounded_box(p-b.xy,b.zw,s.x)-s.z*glint*1.5;
		float bridge=max(k-abs(surface-d),0.);
		surface=min(surface,d)-bridge*bridge/(4.*k);
		rim=max(rim,exp(-abs(d+1.15)*.85)*(1.+.32*s.z*glint));
		float inside=1.-smoothstep(-1.,1.,d);
		accent=max(accent,s.y*inside);
		danger=max(danger,s.w*inside);
	}
	return vec4(surface,rim,accent,danger);
}
vec2 glass_normal(float d){
	vec2 g=vec2(dFdx(d),dFdy(d));
	return g/max(length(g),.001);
}
float lens_shift(float d){
	float width=mix(5.,44.,thickness);
	float depth=mix(3.,34.,thickness);
	return depth*exp(-abs(d+width*.32)/width)*(1.-smoothstep(width*.85,width*2.2,-d));
}
vec3 optical_glass(vec3 scene,vec4 f,vec2 normal){
	float side=dot(normal,normalize(vec2(-.55,-.84)));
	float rim=f.y*(.22+.78*max(0.,side));
	float bevel=exp(-abs(f.x+4.+thickness*3.)*.40);
	vec3 tint=mix(mix(vec3(.78,.89,.92),vec3(.96,.68,.25),f.z),vec3(.95,.21,.17),f.w);
	return mix(scene,tint,.017+.09*f.z+.14*f.w)+rim*vec3(.81,.87,.92)*.48+bevel*side*.075*thickness;
}
