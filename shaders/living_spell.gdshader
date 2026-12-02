shader_type spatial;
render_mode cull_disabled;
uniform int element=0; // fire core, corona, frost, air, leaf, lightning
instance uniform float clock_s=0.;
varying vec3 local;
float filaments(vec3 p,float t){
	return sin(p.x*8.+sin(p.z*5.+t)*2.+t)+.56*sin(p.y*14.-t*2.6+p.x*3.)+.23*cos(p.z*24.+t*3.4);
}
void vertex(){
	local=VERTEX;
	if(element<2){
		float ripple=filaments(VERTEX,clock_s*1.6);
		VERTEX+=NORMAL*(.035+.04*float(element))*ripple;
		if(element==1) VERTEX.y+=max(0.,VERTEX.y+.15)*(.15+.14*ripple);
	}
}
void fragment(){
	float rim=pow(1.-clamp(dot(normalize(NORMAL),normalize(VIEW)),0.,1.),2.5);
	if(element<2){
		float flow=filaments(local,clock_s*1.6);
		float vein=pow(max(0.,1.-abs(flow)*1.8),2.);
		vec3 color=mix(vec3(.57,.055,.006),vec3(2.8,.68,.044),smoothstep(-1.1,.64,flow));
		color=mix(color,vec3(3.2,2.1,.66),vein*.85);
		ALBEDO=color*.33; EMISSION=color;
		ALPHA=element==0 ? 1. : smoothstep(-.25,1.1,flow)*(.23+.48*rim);
	}else if(element==2){
		float planes=.5+.5*sin(dot(normalize(NORMAL),vec3(5.,7.,11.)));
		vec3 ice=mix(vec3(.07,.27,.40),vec3(.57,.89,1.),planes*.7+rim*.29);
		ALBEDO=ice; EMISSION=ice*(.13+.58*rim); ROUGHNESS=.16; METALLIC=.28; ALPHA=.90;
	}else if(element==3){
		float w=sin(local.y*23.+clock_s*3.5+atan(local.x,local.z)*3.);
		ALBEDO=vec3(.43,.8,.78); EMISSION=vec3(.14,.55,.56)*(rim+max(0.,w)*.4);
		ALPHA=.05+rim*.58+smoothstep(.67,1.,w)*.16;
	}else if(element==4){
		ALBEDO=mix(vec3(.08,.34,.09),vec3(.65,1.,.32),rim); EMISSION=vec3(.12,.28,.04); ROUGHNESS=.65;
	}else{
		ALBEDO=vec3(.70,.43,1.); EMISSION=vec3(1.25,.63,2.1); ALPHA=.82+.18*sin(clock_s*8.);
	}
}
