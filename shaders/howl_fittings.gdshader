shader_type spatial;
render_mode cull_disabled,diffuse_lambert_wrap,specular_schlick_ggx;
uniform float dusk;
uniform float signal;
uniform float door_light;
uniform bool well=false;
varying vec3 point;
void vertex(){ point=VERTEX; }
float fleck(vec3 p){
	vec3 c=fract(p*.1241);
	c+=dot(c,c.zxy+33.33);
	return fract((c.x+c.y)*c.z);
}
void fragment(){
	int finish=int(COLOR.a*16.);
	bool metal=finish==3 || finish==4;
	bool glaze=finish==5;
	bool glow=finish==10;
	vec3 surface=COLOR.rgb;
	float grain=fleck(floor(point*86.));
	vec3 p=point*(metal?4.:9.);
	float age=sin(p.x*6.+1.7*sin(p.z*2.))+cos(p.z*4.+cos(p.y*7.))+sin(p.y*1.84);
	float stain=smoothstep(1.,2.9,age+.24*grain);
	float cut=sin(134.*point.y+7.*sin(point.x*6.)+3.*point.z);
	float scratch=.052*grain+(metal?.018:.045)*cut;
	vec3 albedo=mix(surface,surface*vec3(.57,.94,.88),stain)*(.964+scratch);
	float facing=1.-clamp(dot(NORMAL,VIEW),0.,1.);
	float hull=1.-smoothstep(-4.278,-2.884,point.y);
	albedo*=mix(vec3(1.),vec3(.924,.898,.866),hull);
	ALBEDO=albedo;
	METALLIC=metal?mix(.38,.075,hull):.0;
	ROUGHNESS=glaze?.182:min(.961,(metal?.393:.691)+.25*stain+.034*grain+.344*hull);
	SPECULAR=.46-.35*hull;
	float keel=1.-smoothstep(-7.54,-6.,point.y);
	EMISSION=albedo*mix(vec3(.286,.424,.736),vec3(.414,.273,.513),dusk)*(.53+.36*keel);
	EMISSION+=vec3(.041,.032,.021)*pow(facing,3.)*(metal?1.:.34);
	if(well){
		ALBEDO=albedo*.76;
		ROUGHNESS=metal?.617:.868;
		EMISSION=albedo*vec3(.515,.372,.285)+vec3(.019,.012,.009);
	}
	if(glow)EMISSION+=vec3(1.,.492,.124)*(1.539+dusk*1.08+keel*.411*door_light)+vec3(.192,.849,1.)*signal*3.;
	if(glaze)EMISSION+=mix(vec3(.056,.177,.235),vec3(1.67,.58,.15),dusk)+vec3(.141,.796,1.196)*signal;
}
