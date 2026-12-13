shader_type spatial;
uniform vec4 alloy : source_color = vec4(.42,.55,.61,1.);
instance uniform vec4 heraldry : source_color = vec4(.30,.44,.52,1.);
instance uniform float wear : hint_range(0.,1.) = .18;
void fragment(){
	float fleck=smoothstep(.944,.99,sin(UV.x*184.)*cos(UV.y*114.));
	ALBEDO=mix(alloy.rgb,heraldry.rgb,.22)+step(.98,fleck)*wear*.06;
	EMISSION=ALBEDO*vec3(.39,.417,.48);
	METALLIC=.41; ROUGHNESS=.28+wear*.14;
}
void light(){
	float ndl=max(dot(NORMAL,LIGHT),0.);
	float rim=pow(1.-max(dot(NORMAL,VIEW),0.),3.);
	DIFFUSE_LIGHT+=ATTENUATION*LIGHT_COLOR*mix(vec3(.07,.10,.16),vec3(.52,.53,.52),smoothstep(.22,.68,ndl))/3.14159;
	float spec=pow(max(dot(NORMAL,normalize(LIGHT+VIEW)),0.),42.);
	SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*(smoothstep(.12,.72,spec)*.37+rim*.21);
}
