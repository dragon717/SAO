// A bounded flame ramp shared by the three scales of the effect.
// Optical density gates coverage. Heat, not opacity, controls hue.
vec3 combustion(float energy) {
	float h=clamp(energy,0.,1.);
	vec3 ember=vec3(.284,.009,.001);
	vec3 red=vec3(.97,.061,.004);
	vec3 flame=mix(ember,red,smoothstep(.0,.281,h));
	flame=mix(flame,vec3(1.292,.354,.024),smoothstep(.17,.593,h));
	flame=mix(flame,vec3(1.42,.815,.184),smoothstep(.48,.86,h));
	return mix(flame,vec3(1.61,1.29,.75),smoothstep(.804,1.,h));
}
