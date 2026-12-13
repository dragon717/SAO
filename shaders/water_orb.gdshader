shader_type spatial;
render_mode unshaded,cull_back,depth_draw_never;
uniform sampler2D scene_color: hint_screen_texture,repeat_disable,filter_linear;
instance uniform float age=0.;
instance uniform float stretch=0.;
instance uniform float kick=0.;
varying vec3 center;
void vertex(){
	vec3 p=normalize(VERTEX);
	float quad=(3.*p.y*p.y-1.)*.5;
	float mode=.039*sin(age*7.7)*quad+.019*cos(age*12.+p.x*3.)*p.z;
	VERTEX*=1.+mode+.17*kick*sin(age*13.-p.z*2.)*quad;
	VERTEX.xz*=1.-.23*stretch;
	VERTEX.y*=1.+.41*stretch;
	center=p;
}
void fragment(){
	vec3 n=normalize(NORMAL+vec3(.037*sin(7.*center.y+age*4.),.031*cos(7.*center.x-age*3.),0.));
	float grazing=pow(1.-clamp(dot(n,VIEW),0.,1.),2.1);
	vec3 scene=texture(scene_color,clamp(SCREEN_UV-n.xy*vec2(.028,-.046)*(.72+grazing),vec2(.003),vec2(.997))).rgb;
	float glint=pow(max(.0,dot(n,normalize(vec3(-.5,.63,.68)))),63.);
	float rim=pow(max(.0,dot(n,normalize(vec3(.18,-.81,.55)))),9.);
	ALBEDO=mix(scene*vec3(.64,.93,1.06),vec3(.066,.65,.86),.24+.37*grazing)
		+vec3(.67,.95,1.)*(.51*grazing+glint+.66*rim);
	ALPHA=.73+.25*grazing;
}
