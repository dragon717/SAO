shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never;
uniform float darkness;
uniform float seconds;
varying float intensity;
void vertex(){
	MODELVIEW_MATRIX=VIEW_MATRIX*mat4(INV_VIEW_MATRIX[0],INV_VIEW_MATRIX[1],INV_VIEW_MATRIX[2],MODEL_MATRIX[3]);
	intensity=darkness*(.84+.16*sin(seconds*3.+float(INSTANCE_ID)));
}
void fragment(){
	float d=2.*length(UV-.5);
	float a=mix(1.,.88,smoothstep(0.,.09,d));
	a=mix(a,.39,smoothstep(.09,.23,d));
	a=mix(a,.093,smoothstep(.23,.51,d));
	ALBEDO=vec3(1.,.296,.021);
	ALPHA=intensity*a*(1.-smoothstep(.51,1.,d));
}
