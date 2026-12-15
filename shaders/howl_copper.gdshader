shader_type spatial;
varying vec3 object_pos;
void vertex(){object_pos=VERTEX;}
float speckle(vec3 p){
	vec3 k=fract(floor(p)*vec3(.1731,.1529,.2041));
	k+=dot(k,k.zxy+33.33);
	return fract((k.x+k.y)*k.z);
}
void fragment(){
	vec3 p=object_pos*vec3(1.,2.,1.);
	float grit=speckle(p*83.);
	float ox=speckle(p*16.+.7*grit);
	float stripe=speckle(vec3(floor(p.y*90.)));
	vec3 c=COLOR.rgb*(.76+.16*grit+.19*ox+.09*stripe);
	ALBEDO=mix(c,vec3(.25,.27,.21),.18*smoothstep(.74,1.,ox));
	ROUGHNESS=.47;
	METALLIC=.48;
}
