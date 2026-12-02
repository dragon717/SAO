shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
void fragment(){
	float h=1.-UV.y;
	float n=sin(UV.x*31.42+h*19.)*.5+.5;
	float flicker=sin(h*25.+n*3.+UV.x*12.)*.5+.5;
	ALBEDO=mix(vec3(2.5,.36,.035),vec3(3.,1.45,.26),smoothstep(.1,.85,1.-h)*(.55+.45*flicker));
	ALPHA=smoothstep(.0,.14,h)*(1.-smoothstep(.20,1.,h))*(.21+.67*flicker);
}
