shader_type spatial;
uniform bool gold=false;
varying vec3 local_pos;
void vertex(){local_pos=VERTEX;}
void fragment(){
	float brush=fract(sin(dot(floor(local_pos*vec3(210.,67.,210.)),vec3(1.97,3.43,7.12)))*321.7);
	float stain=.5+.25*cos(local_pos.y*8.+4.*local_pos.z)+.25*sin(local_pos.z*12.+local_pos.x*11.-local_pos.y*8.);
	vec3 n=normalize(mat3(INV_VIEW_MATRIX)*NORMAL);
	vec3 r=reflect(-normalize(mat3(INV_VIEW_MATRIX)*VIEW),n);
	vec3 plate=gold?vec3(.62,.307,.07):vec3(.183,.258,.33);
	ALBEDO=plate*(.82+.16*brush+.16*stain);
	ROUGHNESS=.235+.084*brush+.109*stain;
	METALLIC=.68;
	EMISSION=plate*mix(vec3(.19,.17,.133),vec3(.56,.67,.82),smoothstep(-.07,.2,r.y));
}
