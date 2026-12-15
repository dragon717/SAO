shader_type spatial;
render_mode specular_disabled;
varying float length_m;
void vertex(){
	length_m=length(MODEL_MATRIX[1].xyz);
}
void fragment(){
	float turns=TAU*(UV.x*4.+UV.y*length_m*12.);
	float fade=1.-smoothstep(.18,3.12,fwidth(turns));
	float twist=.5+.5*sin(turns);
	ALBEDO=mix(vec3(.087,.053,.033),vec3(.218,.156,.091),mix(.38,twist,fade));
	ROUGHNESS=.72;
}
