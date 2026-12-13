shader_type spatial;
render_mode cull_disabled, unshaded, blend_add, fog_disabled, shadows_disabled, depth_draw_never;
uniform float age;
uniform float fill;
uniform float power;
uniform float halo;
uniform float gild;
void fragment(){
	vec2 p=(UV-.5)*2.;
	float r=length(p);
	float a=atan(p.y,p.x+.000001);
	float f=fract(a*.159155+.5);
	float d=abs(r-.799+.0035*sin(a*15.+2.*age));
	float line=1.-smoothstep(.001,.012,d);
	float sun=pow(max(0.,1.-abs(r-.717)),110.);
	vec2 petal=vec2(r-.751,sin(12.*a+age*.16));
	float glyph=1.-smoothstep(.006,.018,abs(abs(petal.x)+.056*abs(petal.y)-.041));
	float ink=1.-smoothstep(fill,fill+.014,f);
	float point=length(p-.796*vec2(cos(fill*6.283-3.14159),sin(fill*6.283-3.14159)));
	float star=exp(-point*18.);
	float rim=(line+.36*sun+.45*glyph+.51*exp(-d*55.))*ink+.6*star;
	float fan=pow(max(.0,cos(6.*a+age*1.1)),94.)+pow(max(.0,cos(10.*a-age*1.5)),31.)*.25;
	rim+=halo*(exp(-r*7.)*2.+fan*(1.-r));
	ALBEDO=mix(vec3(.12,.81,1.43),vec3(1.4,.82,.17),gild)+.6*star;
	ALPHA=clamp(rim*power,0.,1.);
}
