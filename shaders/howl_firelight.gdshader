shader_type spatial;
render_mode unshaded, fog_disabled, depth_draw_never, blend_add, cull_disabled;
void fragment(){
	float r=length(UV-.5)*2.;
	float I=mix(.85,.40,smoothstep(0.,.27,r));
	I=mix(I,.09,smoothstep(.27,.64,r));
	I*=1.-smoothstep(.64,1.,r);
	ALBEDO=mix(vec3(1.,.34,.066),vec3(.72,.06,.011),smoothstep(0.,.68,r));
	ALPHA=I*.37;
}
