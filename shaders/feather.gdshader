shader_type spatial;
render_mode specular_disabled;
#include "res://shaders/painted_fibre.gdshaderinc"
uniform bool use_thaw_network=true;
varying vec3 barb;
void vertex(){
	vec3 growth=abs(VERTEX.x)>.052 ? vec3(sign(VERTEX.x),.04,-.52) : vec3(.08,-.16,-1.);
	barb=normalize((MODELVIEW_MATRIX*vec4(growth,0.)).xyz);
}
void fragment(){
	ALBEDO=pow(COLOR.rgb,vec3(2.2));
	ROUGHNESS=.88;
	EMISSION=ALBEDO*vec3(.21,.22,.25);
}
void light(){
	// Painted shadow and a narrow warm terminator. The chest lamp is tiny,
	// so keep its nearby point light from clipping the entire breast.
	float nl=dot(NORMAL,LIGHT);
	float key=paint_band(nl);
	vec3 light_tint=mix(vec3(.22,.29,.44),vec3(.86,.79,.65),key);
	float rim=pow(1.-max(0.,dot(NORMAL,VIEW)),3.)*max(nl,0.);
	if(LIGHT_IS_DIRECTIONAL){
		vec3 response=fibre_light(normalize(barb),NORMAL,LIGHT,VIEW,.12,use_thaw_network);
		SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*(vec3(.043,.077,.09)*response.x+vec3(.087,.052,.017)*response.y+.081*rim*response.z);
		DIFFUSE_LIGHT+=(light_tint*(.66+.34*max(0.,nl))+.30*rim)*LIGHT_COLOR*ATTENUATION/PI;
	}else{
		DIFFUSE_LIGHT+=vec3(1.,.62,.16)*min(vec3(.13),LIGHT_COLOR*ATTENUATION*.014)*max(0.,nl);
	}
}
