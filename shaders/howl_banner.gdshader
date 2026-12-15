shader_type spatial;
render_mode cull_disabled;
uniform float seconds;
uniform float gust;
void vertex(){
	float u=UV.x;
	VERTEX=vec3(-3.*u,.67*(.5-UV.y)*(1.-.85*u)+.18*u*sin(u*6.-seconds*5.),.33*u*sin(u*9.-seconds*6.));
	VERTEX.z+=gust*u*.45*sin(8.*u-seconds*15.);
	VERTEX.y+=gust*u*(.27+.17*cos(u*6.-seconds*11.));
	NORMAL=normalize(vec3(.33*sin(u*9.-seconds*6.)+2.97*u*cos(u*9.-seconds*6.),0.,3.));
}
void fragment(){
	ALBEDO=vec3(.745,.044,.017);
	ROUGHNESS=.87;
}
