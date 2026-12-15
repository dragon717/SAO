shader_type spatial;
render_mode unshaded,cull_disabled,fog_disabled;
uniform sampler2D picture : filter_linear,repeat_disable;
uniform sampler2D right_picture : filter_linear,repeat_disable;
uniform vec2 coverage=vec2(1.);
uniform bool stereo=false;
uniform bool horizon=false;
void vertex(){
	if(horizon)POSITION=vec4(VERTEX.xy,0.000001,1.);
	else POSITION=PROJECTION_MATRIX*MODELVIEW_MATRIX*vec4(VERTEX,1.);
}
void fragment(){
	vec2 st=horizon?SCREEN_UV:vec2(.5)+(UV-vec2(.5))*coverage;
	ALBEDO=stereo && VIEW_INDEX==1 ? texture(right_picture,st).rgb : texture(picture,st).rgb;
}
