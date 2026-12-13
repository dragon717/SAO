shader_type spatial;
render_mode cull_disabled, blend_mix, depth_draw_never, unshaded;
uniform sampler2D sky_map : filter_linear_mipmap;
void fragment(){
	vec3 v=(INV_VIEW_MATRIX*vec4(reflect(-VIEW,NORMAL),0.)).xyz;
	vec2 st=vec2(fract(atan(v.z,v.x)*.39+.51),clamp(.978-v.y,.04,.99));
	vec3 blue=textureLod(sky_map,st,1.).rgb;
	float fresnel=pow(1.-abs(dot(NORMAL,VIEW)),2.);
	ALBEDO=mix(vec3(.032,.219,.346),blue,smoothstep(-.37,.345,v.y));
	ALPHA=.135+.57*fresnel;
}
