shader_type spatial;
render_mode diffuse_burley,specular_schlick_ggx;
#include "res://shaders/stream_light.gdshaderinc"
varying vec3 wp;
varying vec3 pigment;
varying float up;
void vertex(){
	wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
	pigment=COLOR.rgb;
	up=VERTEX.y;
}
void fragment(){
	float wet=1.-smoothstep(-.18,-.075,wp.y);
	float l=light_lace(wp.xz+wp.y*.28);
	float fleck=texture(caustic,wp.xz*.71+wp.xy*.26).r;
	vec3 base=pigment*(.64+.31*up+.08*fleck);
	base=mix(base,base*vec3(.54,.66,.71),wet);
	base+=smoothstep(.18,.33,-wp.y)*l*vec3(.18,.25,.16);
	ALBEDO=base;
	ROUGHNESS=mix(.82,.27,wet);
	SPECULAR=.34;
}
