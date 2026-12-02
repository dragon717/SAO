shader_type spatial;
render_mode cull_disabled, diffuse_lambert_wrap;
uniform sampler2D field : filter_nearest, repeat_disable;
uniform bool petals = false;
uniform bool bloom_only = false;
varying vec4 tint;varying float height_t;varying vec4 state;varying float meadow_light;
void vertex(){
	vec3 origin=MODEL_MATRIX[3].xyz; state=texture(field,(origin.xz+64.)/128.);
	height_t=clamp(VERTEX.y,0.,1.);
	if(bloom_only) {VERTEX*=state.b;}
	VERTEX.y*=1.-state.r*.985; VERTEX.y*=1.+state.b*.42;
	VERTEX.x+=height_t*height_t*(.085*sin(TIME*1.8+origin.z*.33+origin.x*.48)+.065);
	tint=COLOR;
	meadow_light=.94+.1*sin(origin.x*.63+origin.z*.29)+.07*cos(origin.z*.73-origin.x*.48);
}
void fragment(){
	vec3 c=tint.rgb*mix(.73,1.11,height_t)*meadow_light;
	if(petals){c=mix(vec3(.25,.43,.16),tint.rgb,smoothstep(.64,.79,height_t));}
	ALBEDO=mix(c,vec3(.69,.87,.94),state.g*.84);
	ROUGHNESS=.91;SPECULAR=.13;BACKLIGHT=ALBEDO*.14;
}
