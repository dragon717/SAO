shader_type spatial;
render_mode cull_disabled,specular_disabled;
#include "res://shaders/shoal_optics.gdshaderinc"
varying float band;
void vertex(){
	band=UV.x;
	float lift=smoothstep(.47,1.,UV.x);
	float phase=INSTANCE_CUSTOM.x*TAU-UV.x*6.87;
	VERTEX.x+=lift*(.018+.024*INSTANCE_CUSTOM.y)*sin(phase);
	NORMAL.z+=.146*lift*cos(phase)*NORMAL.x;
}
void fragment(){
	ALBEDO=COLOR.rgb;
	ROUGHNESS=.48;
	EMISSION=COLOR.rgb*.105;
}
void light(){
	vec3 sample_value=plating(NORMAL,VIEW,LIGHT,band);
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*vec3(.66,.844,.943)*(.24+.76*sample_value.x)/PI;
	if(LIGHT_IS_DIRECTIONAL) SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*pearl_light(sample_value)*.465;
}
