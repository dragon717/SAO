shader_type spatial;
uniform sampler2D field:filter_linear_mipmap,repeat_enable;
varying vec3 p;
varying vec3 tint;
varying vec3 coordinate;
void vertex() {
	p=VERTEX;
	tint=COLOR.rgb;
	coordinate=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	vec2 wood=vec2(p.x+.21*p.y,p.z);
	float a=texture(field,wood*vec2(.714,.191)).r;
	float warp=texture(field,wood*vec2(2.3,.32)+a*.09).r;
	float lines=cos(151.*wood.x+warp*3.12+a*9.7);
	float fiber=texture(field,wood*vec2(4.27,.31)+vec2(.126*a,.29*warp)).r;
	float knot=sin(34.*length(wood*vec2(4.,1.5)-.37)+12.*warp);
	float pores=.894+.22*lines+.061*knot+.247*(fiber-.43);
	vec3 mat=mix(tint,tint*vec3(1.21,.96,.71),warp);
	ALBEDO=mat*mix(pores,.96,smoothstep(.004,.079,length(fwidth(p))));
	float window=.66+.29*cos(coordinate.x*1.95+coordinate.z*.27+2.06*coordinate.y);
	EMISSION=ALBEDO*(.13+.16*window);
	ROUGHNESS=.47;
	SPECULAR=.24;
}
