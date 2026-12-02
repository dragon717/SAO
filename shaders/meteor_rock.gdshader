shader_type spatial;
uniform sampler2D strata : source_color, filter_linear_mipmap, repeat_disable;
void fragment(){
	vec2 uv=fract(UV*1.7)*.47+vec2(.515,.515);
	float seam=texture(strata,uv).g; float molten=1.-smoothstep(.05,.23,seam);
	ALBEDO=mix(vec3(.10,.037,.017),vec3(.8,.14,.015),molten);
	EMISSION=vec3(2.35,.32,.028)*molten+vec3(.58,.07,.008)*pow(1.-max(dot(VIEW,NORMAL),0.),2.);
	ROUGHNESS=.85;
}
