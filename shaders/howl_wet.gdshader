shader_type spatial;
render_mode cull_disabled,depth_draw_never;
uniform bool amber=false;
void fragment(){
	float f=pow(1.-abs(dot(NORMAL,VIEW)),2.);
	vec3 rim=amber?vec3(1.,.56,.166):vec3(.828,.948,1.);
	vec3 body=amber?vec3(.402,.087,.012):vec3(.327,.698,.864);
	ALBEDO=mix(body,rim,f*.85);
	ROUGHNESS=.108;
	SPECULAR=.81;
	ALPHA=(amber?.774:.259)+f*(amber?.191:.532);
	EMISSION=rim*(.048+.411*f);
}
