shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_always, fog_disabled;
// Draw over the transparent flame while keeping the physical cauldron,
// wood and all solid room surfaces in the depth test.
uniform float bite;
varying vec3 local;
void vertex(){local=VERTEX;}
void fragment(){
	if(local.y>.108-.191*bite+.007*sin(local.x*101.))discard;
	float edge=pow(1.-abs(dot(NORMAL,VIEW)),2.);
	float grain=fract(sin(dot(floor(local.xz*563.),vec2(37.32,71.789)))*8459.12);
	vec3 shade=mix(vec3(.696,.323,.138),vec3(1.,.845,.609),.5+.5*NORMAL.x);
	shade=mix(shade,vec3(.978,.79,.512),edge*.79);
	if(!FRONT_FACING)shade*=vec3(.946,.726,.668);
	ALBEDO=shade*(.949+.051*grain);
	ALPHA=1.;
}
