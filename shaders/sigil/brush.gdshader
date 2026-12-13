shader_type spatial;
render_mode cull_disabled,unshaded,depth_draw_never,shadows_disabled,blend_premul_alpha,fog_disabled;
uniform sampler2D field : filter_linear_mipmap, repeat_enable;
instance uniform vec4 sweep=vec4(-1.4,2.8,2.18,.55);
instance uniform vec4 span=vec4(.14,0.,0.,0.);
instance uniform vec3 tint=vec3(1.,.431,.02);
instance uniform float clock=0.;
instance uniform float strength=1.;
instance uniform int pattern=0;
varying float along;
varying float blade;
varying float fall;
void vertex(){
	float t=clamp(clock,.0,1.);
	float a=UV.x;
	float k=UV.y*2.-1.;
	float end=1.-pow(1.-min(1.,t*1.94),2.);
	float tail=smoothstep(.117,1.,t);
	float u=mix(tail,end,a);
	along=u;
	blade=k;
	float theta=sweep.x+sweep.y*u;
	float taper=pow(max(.0,sin(3.141593*a)),.44);
	float spread=k*sweep.w*taper;
	float rise=sin(3.141593*u);
	vec3 point;
	if(pattern==0){
		float radial=sweep.z*(.63+.37*u)+spread;
		point=vec3(sin(theta)*radial,span.x*(u-.5)+span.y*spread+span.z*rise,-cos(theta)*radial);
	} else if(pattern==1) {
		float wave=(.049+.043*span.y)*sin(9.44*u+span.x)*rise;
		point=vec3(span.z*rise+wave,spread*.63+span.x*rise,-u*sweep.z);
	} else if(pattern==2){
		// A rising brushstroke, never a camera overlay.
		float lift=mix(.06,1.,smoothstep(.0,.44,t));
		point=vec3(cos(sweep.x)*sweep.y*pow(a,1.22)+spread,sweep.z*a*lift,sin(sweep.x)*sweep.y*a+span.x*spread);
		along=a;
	} else {
		float arc=mix(sweep.x,sweep.y,a);
		point=vec3(sin(arc)*sweep.z,span.x*rise+spread,-cos(arc)*sweep.z-t*t*span.y);
		along=a;
	}
	fall=smoothstep(.0,.079,t)*(1.-smoothstep(.49,1.,t))*smoothstep(.01,.56,taper);
	VERTEX=point;
}
void fragment(){
	float a=along;
	float brush=texture(field,vec2(.87*a-.52*clock,blade*1.92+span.w)).r;
	float ink=abs(blade+.157*(brush-.5));
	float strand=(1.-smoothstep(.001,.046,abs(ink-.557+.09*brush)))*smoothstep(.376,.645,brush);
	float light=1.-smoothstep(.035,.186,ink);
	float core=1.-smoothstep(.08,.32,ink-.28*(brush-.45));
	float blur=pow(max(.0,1.-ink),2.09);
	float fibre=smoothstep(.490,.64,brush)*(1.-smoothstep(.50,.92,ink));
	float density=clamp(core+.39*fibre+.78*strand+.74*blur,.0,1.)*fall*strength;
	vec3 hot=mix(tint*.64,tint*1.54+.058*vec3(1.),smoothstep(.16,.95,blur+fibre));
	hot=mix(hot,vec3(1.62,1.196,.965),light*.941);
	ALBEDO=hot*density;
	ALPHA=min(.971,density*(.54+.431*core));
}
