shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform sampler2D plume:filter_linear_mipmap,repeat_disable;
varying vec4 tint;
void vertex(){
	tint=COLOR;
	float size=length(MODEL_MATRIX[0].xyz);
	MODELVIEW_MATRIX=VIEW_MATRIX*mat4(INV_VIEW_MATRIX[0]*size,INV_VIEW_MATRIX[1]*size,INV_VIEW_MATRIX[2]*size,MODEL_MATRIX[3]);
}
void fragment(){
	ALBEDO=tint.rgb;
	ALPHA=texture(plume,UV).r*tint.a;
}
