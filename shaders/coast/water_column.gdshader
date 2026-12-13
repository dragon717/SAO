shader_type spatial;
render_mode cull_front, unshaded, fog_disabled, shadows_disabled;
void fragment(){
	vec3 p=normalize((INV_VIEW_MATRIX*vec4(-VIEW,.0)).xyz);
	vec3 hue=mix(vec3(.0013,.012,.022),vec3(.006,.126,.151),smoothstep(-.56,.38,p.y));
	hue+=vec3(.004,.19,.151)*smoothstep(.28,.83,p.y);
	ALBEDO=hue;
}
