shader_type spatial;
render_mode specular_disabled;
uniform bool cut=false;
uniform vec3 bark : source_color = vec3(.43,.25,.14);
uniform vec3 heart : source_color = vec3(.85,.58,.31);
varying vec3 local_pos;
float h(vec2 p){
	vec3 t=fract(p.xyx*vec3(.197,.319,.143));
	t+=dot(t,t.yzx+16.28);
	return fract(t.x*(t.z+t.y));
}
float n(vec2 p){
	vec2 q=floor(p),u=fract(p);
	u=u*u*(3.-2.*u);
	return mix(mix(h(q),h(q+vec2(1.,0.)),u.x),mix(h(q+vec2(0.,1.)),h(q+vec2(1.,1.)),u.x),u.y);
}
void vertex(){local_pos=VERTEX;}
void fragment(){
	if(cut){
		vec2 p=local_pos.xz;
		float growth=sin((length(p)*39.+n(p*12.)*.33)*TAU);
		ALBEDO=heart*(.86+.116*growth+.15*n(p*72.));
	}else{
		float u=UV.x+sin(7.*UV.y+UV.x*TAU*6.)*.007;
		float scale=length(MODEL_MATRIX[1].xyz);
		vec2 p=vec2(u*24.,UV.y*scale*3.);
		float swell=n(p+vec2(0.,UV.y*3.));
		float ridge=n(p*vec2(2.,.67)+.7*swell);
		float grain=n(p*vec2(6.,1.1)+ridge*.49);
		float split=1.-smoothstep(.008,.047,abs(fract(1.2*p.x+.29*swell+.1*ridge)-.5));
		float fleck=.22+.72*ridge+.34*grain+.42*swell-.26*split;
		ALBEDO=bark*fleck+vec3(.061,.045,.028)*smoothstep(.58,.97,grain);
	}
	ROUGHNESS=.89;
}
