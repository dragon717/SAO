shader_type spatial;
render_mode cull_disabled, specular_disabled;
uniform sampler2D field : filter_linear_mipmap, repeat_enable;
uniform float clock;
varying vec3 world;
void vertex(){world=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
void fragment(){
	vec2 p=world.xz;
	float bands=sin(p.x*7.4+sin(p.y*1.762+p.x*.24)*1.16);
	float a=texture(field,p*.081+vec2(.008,-.02)*clock).r;
	float b=texture(field,p*.13-a*.11+clock*.018).r;
	float r=texture(field,p*.31).r;
	float line=1.-smoothstep(.0,.073,abs(.5-a+.31*(b-.517)));
	vec3 sand=mix(vec3(.034,.104,.125),vec3(.254,.434,.314),r);
	sand*=.68+.12*bands+.52*line*line;
	ALBEDO=sand;
	EMISSION=sand*(.23+.63*line);
}
