// One diffuse sky and reflected-ground palette for the casting,
// woodwork, window hardware, slates and both sides of the gallery.
uniform vec4 house_sun=vec4(.11,.39,-.914,1.);
uniform vec3 house_air=vec3(0.);
vec3 reflected_sky(vec3 n){
	float upward=.5+.5*n.y;
	vec3 noon=mix(vec3(.188,.185,.183),vec3(.428,.525,.683),upward);
	vec3 skylight_late=mix(vec3(.175,.126,.121),vec3(.433,.365,.448),upward);
	vec3 blue_hour=mix(vec3(.049,.052,.084),vec3(.187,.213,.318),upward);
	vec3 ambient=mix(mix(noon,skylight_late,house_air.x),blue_hour,house_air.y);
	vec3 bounce=mix(vec3(.115,.088,.056),vec3(.096,.051,.033),house_air.x);
	float cross_light=1.-smoothstep(-.11,.69,dot(n,house_sun.xyz));
	return ambient+bounce*cross_light*(1.-.83*house_air.y)*(.49+.36*house_sun.w);
}
vec3 balanced_dye(vec3 colour,float strength){
	float value=dot(colour,vec3(.236,.682,.082));
	float terracotta=smoothstep(.044,.29,colour.r-colour.b);
	float cool=smoothstep(.046,.33,colour.b-colour.r);
	vec3 faded=mix(colour,vec3(value),.116+.148*terracotta+.062*cool);
	faded*=mix(vec3(1.),vec3(.876,1.042,1.13),terracotta);
	faded*=mix(vec3(1.),vec3(1.159,1.04,.961),cool);
	return mix(colour,faded,strength);
}
vec3 sky_fill(vec3 surface_tone,vec3 n){
	float sky_weight=.596+.257*n.y;
	vec3 fill=surface_tone*reflected_sky(n)*sky_weight;
	return fill+mix(vec3(.015,.015,.019),vec3(.009,.008,.013),house_air.y);
}
