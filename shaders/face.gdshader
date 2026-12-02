shader_type spatial;
uniform vec4 skin : source_color = vec4(.91,.74,.63,1.);
uniform sampler2D shadow_field : filter_linear, repeat_disable;
varying vec3 face_right;
varying vec3 face_forward;
void vertex(){
	face_right=normalize((MODELVIEW_MATRIX*vec4(1,0,0,0)).xyz);
	face_forward=normalize((MODELVIEW_MATRIX*vec4(0,0,1,0)).xyz);
}
void fragment(){ ALBEDO=skin.rgb; ROUGHNESS=.84; }
void light(){
	float side=dot(LIGHT,face_right);
	float angle=acos(clamp(dot(LIGHT,face_forward),-1.,1.))/3.14159;
	float threshold=texture(shadow_field,vec2(side<0.?1.-UV.x:UV.x,UV.y)).r;
	float lit=smoothstep(angle-.055,angle+.055,threshold);
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*mix(vec3(.38,.34,.47),vec3(.99,.93,.87),lit)/3.14159;
}
