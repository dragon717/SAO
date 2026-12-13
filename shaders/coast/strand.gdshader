shader_type spatial;
render_mode specular_disabled;
uniform sampler2D field : filter_linear_mipmap,repeat_enable;
uniform sampler2D changes : filter_linear,repeat_disable;
uniform float tick;
varying vec3 at;
void vertex(){ at=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz; }
void fragment() {
	float n=texture(field,at.xz*.058).r;
	float m=texture(field,at.xz*.56).r;
	float elevation=at.y+.26*n+.16*m;
	vec3 sand=mix(vec3(.415,.321,.196),vec3(.891,.758,.449),n);
	vec3 turf=mix(vec3(.068,.274,.122),vec3(.431,.665,.122),n);
	vec3 surface=mix(sand,turf,smoothstep(-3.45,-2.79,elevation));
	float below=1.-smoothstep(-4.23,-3.96,at.y);
	float web=texture(field,at.xz*.176+.04*tick+.045*n).r;
	surface*=.781+.387*m;
	surface=mix(surface,vec3(.074,.421,.358)*(1.+.711*(1.-smoothstep(.005,.06,abs(.495-web)))),below);
	vec4 state=texture(changes,at.xz/128.+.5);
	surface=mix(surface,vec3(.109,.065,.046),state.r);
	surface=mix(surface,vec3(.348,.863,.944),state.g);
	surface=mix(surface,vec3(.355,.695,.181),state.b);
	ALBEDO=surface;
	EMISSION=surface*below*.38;
}
