// x,y,z = unit vector toward the sun. w < 0 restores the original style.
uniform vec4 voyage_light=vec4(0.,1.,0.,-1.);
uniform vec2 voyage_weather=vec2(0.);
float cloud_pattern(vec3 wp){
	vec2 uv=wp.xz+vec2(.0,wp.y)*.16;
	float t=voyage_weather.x;
	float v=.48*sin(.34*t+.07*uv.x)+.37*sin(.523*t-.095*uv.y)+.15;
	return 1.-.34*smoothstep(.42,.98,v);
}
vec3 field_palette(vec3 color,vec3 at){
	float light=cloud_pattern(at);
	float dusk=voyage_weather.y;
	vec3 direct=mix(vec3(1.13,1.25,.934),vec3(1.07,.916,1.02),dusk);
	vec3 ambient=mix(vec3(.31,.707,1.02),vec3(.4,.362,.875),dusk);
	vec3 wash=mix(ambient,direct,smoothstep(.637,.973,light));
	return color*wash;
}
