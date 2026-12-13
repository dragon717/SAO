shader_type spatial;
render_mode cull_disabled;
uniform float tick;
uniform float wind;
varying vec3 local;
void vertex(){
	float k=UV.y;
	float a=UV.x*22.+sin(3.*k)*.43;
	float puff=sin(tick*2.1+7.*UV.x+.8*k);
	float sway=wind*k*k*(.116+.085*puff+.046*sin(tick*5.15-UV.x*6.2));
	VERTEX.x+=.044*sin(a)+sway;
	VERTEX.z+=.032*k*wind*sin(tick*3.4+1.6*UV.x);
	VERTEX.y+=sway*.4;
	local=VERTEX;
	NORMAL=normalize(vec3(1.,.24,-1.06*cos(a)));
}
void fragment(){
	float fibre=.78+.19*cos(UV.x*22.+.43*sin(3.*UV.y));
	float band=1.-smoothstep(.003,.016,abs(UV.y-.943));
	float stripe=1.-smoothstep(.0,.003,abs(UV.y-.912));
	ALBEDO=mix(vec3(.972,.875,.702),vec3(.091,.319,.373),.95*band+.53*stripe);
	ALBEDO*=fibre;
	EMISSION=ALBEDO*vec3(.46,.39,.34);
	ROUGHNESS=.83;
}
