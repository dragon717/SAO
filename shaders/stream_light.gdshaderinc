// Native world coordinates keep the pattern stable between eyes and cameras.
uniform sampler2D caustic : repeat_enable, filter_linear_mipmap;
uniform float world_time=0.;
float light_lace(vec2 p){
	vec2 drift=vec2(.014,-.057)*world_time;
	vec2 uv=p*.251;
	vec2 refract_wave=.011*vec2(sin(p.y*3.+world_time),cos(p.x*3.5+world_time*.8));
	float a=texture(caustic,uv+drift+refract_wave).r;
	float b=texture(caustic,uv.yx*1.39-drift.yx*.58-refract_wave).r;
	return a*(.47+b*1.65)+b*.22;
}
