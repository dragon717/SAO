shader_type spatial;
render_mode unshaded, cull_back,depth_draw_never,shadows_disabled;
uniform float time;
uniform float fill;
uniform vec3 energy;
uniform float ice;
varying vec3 local;
void vertex(){
	local=VERTEX;
	VERTEX.xz*=1.+.163*sin(15.*time+VERTEX.y*21.)*ice;
}
void fragment(){
	float y=.5+.5*local.y;
	float ridge=abs(sin(local.x*2.3+15.*local.y-10.*time));
	float border=pow(1.-clamp(dot(NORMAL,VIEW),0.,1.),2.);
	vec3 glass=mix(energy,vec3(.646,.936,1.38),.32+border*.61);
	float lead=smoothstep(.0,.05,fill-y)*(1.-smoothstep(.046,.161,fill-y));
	ALBEDO=mix(energy*1.46,glass,ice)+vec3(.75,.86,.931)*(lead+ridge*.377+border*.615);
	ALPHA=.91*(1.-smoothstep(fill-.044,fill,y));
}
