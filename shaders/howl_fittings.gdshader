shader_type spatial;
render_mode cull_disabled,diffuse_lambert,ambient_light_disabled,specular_schlick_ggx;
#include "res://shaders/howl_lightfield.gdshaderinc"
uniform float dusk;
uniform float door_light;
uniform bool well=false;
instance uniform float compact_lip=0.;
varying vec3 point;
void vertex(){
	point=VERTEX;
	if(compact_lip>.0001){
		float r=max(.1,max(abs(VERTEX.x),abs(VERTEX.z)));
		float ratio=(1.418+.142*(r-1.418))/r;
		vec3 tucked=vec3(VERTEX.x*ratio,-6.932+(VERTEX.y+6.932)*.128,VERTEX.z*ratio);
		VERTEX=mix(VERTEX,tucked,compact_lip);
	}
}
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
	if(glow)EMISSION+=vec3(1.,.492,.124)*(1.539+dusk*1.08+keel*.411*door_light);
	if(glaze)EMISSION+=mix(vec3(.056,.177,.235),vec3(1.67,.58,.15),dusk);
	if(finish==6 || finish==7){
		float tiles=finish==6?1.:0.;
		float flecks=fleck(floor(point*192.));
		float layers=sin(17.2*point.x+5.*sin(8.*point.z)+61.*point.y)+.65*cos(10.*point.y+42.*point.z);
		float brush=sin(186.*point.y+7.*sin(13.*point.x+11.*point.z)+11.*sin(5.*point.y));
		vec3 patina=albedo*vec3(1.027,.951,.902)*(.925+.071*layers+.066*grain+.048*flecks+.038*brush);
		float moss=smoothstep(1.11,1.69,layers+.263*grain)*(.188+.139*grain);
		patina=mix(patina,patina*vec3(.428,.715,.592),moss);
		ALBEDO=patina;
		ROUGHNESS=.91;
		METALLIC=0.;
		SPECULAR=.166;
		EMISSION=patina*mix(vec3(.132,.157,.228),vec3(.228,.13,.13),dusk)+vec3(.044,.031,.017)*facing*facing*tiles;
	}
	if(!well && !glow && !glaze && finish!=14){
		vec3 normal_world=normalize(mat3(INV_VIEW_MATRIX)*NORMAL);
		float age0=finish==6?1.:(finish==7?.856:.482);
		vec3 tone=balanced_dye(ALBEDO,age0);
		ALBEDO=tone*.948;
		EMISSION=sky_fill(tone,normal_world)+vec3(.032,.024,.016)*pow(facing,3.)*(metal?1.:.164);
	}
	if(finish==8){
		ALBEDO=vec3(.147,.247,.293);
		SPECULAR=.22;
		ROUGHNESS=.332;
		EMISSION=mix(vec3(.141,.206,.25),vec3(.684,.34,.114),dusk)+.083*vec3(facing);
	}
	if(finish==14){
		ALBEDO=vec3(0.00004);
		EMISSION=vec3(0.);
		ROUGHNESS=1.;
		SPECULAR=0.;
		METALLIC=0.;
	}
}
