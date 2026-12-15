shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform float clock;
uniform bool streaks;
uniform vec3 tint=vec3(.95,.89,.76);
uniform float opacity=.34;
void fragment(){
	vec2 uv=UV;
	if(streaks){
		float x=(uv.x+.03*sin(uv.y*3.+clock))*21.;
		float stripe=1.-smoothstep(.013,.114,abs(fract(x)-.5));
		ALPHA=stripe*(.52+.48*cos(uv.y*5.+floor(x)*4.7+clock*13.))*.60;
	}else{
		float rise=uv.y*11.1+clock*2.327;
		vec2 q=uv-.5;
		q.x+=.097*sin(rise+2.4*uv.x)*pow(1.-uv.y,.78);
		float d=length(q*vec2(2.4+uv.y*4.812,1.953));
		float fog=smoothstep(.0,.3,uv.y)*(1.-smoothstep(.55,1.,uv.y));
		float cloud=cos(uv.y*13.+uv.x*9.+1.7*clock)+sin(uv.x*11.-clock*2.74);
		float steam=max(0.,1.-smoothstep(.0,.92,d+.105*cloud));
		float wisps=.293+.707*smoothstep(-.57,.953,sin(33.*q.x+sin(rise)*1.268+uv.y*7.63));
		ALPHA=steam*opacity*fog*mix(1.,wisps,opacity<.165?.69:.283);
	}
	ALBEDO=tint;
}
