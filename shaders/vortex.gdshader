shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform float phase;
uniform float heat;
void vertex(){
	float h=1.-UV.y;
	float extent=length(VERTEX.xz);
	VERTEX.xz+=vec2(sin(phase*1.7+h*5.),cos(phase*1.2+h*7.))*(.05+.15*h)*extent;
}
void fragment(){
	float h=1.-UV.y;
	float theta=UV.x*6.283185;
	float twist=theta*3.0+h*17.0-phase*4.4+sin(theta+h*5.-phase)*.9;
	float bands=smoothstep(.02,.92,sin(twist));
	float wisps=sin(twist*2.+h*27.)*.5+.5;
	float body=smoothstep(.0,.08,h)*smoothstep(.0,.26,1.-h);
	vec3 dust=mix(vec3(.11,.145,.17),vec3(.58,.66,.62),wisps*.62+.18);
	ALBEDO=mix(dust,vec3(1.35,.42,.075),heat*bands*(1.-h)*.88);
	ALPHA=body*(.08+.44*bands)*(.72+.28*wisps);
}
