shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled;
#include "res://shaders/shoal_optics.gdshaderinc"
uniform float clock;
varying float longitudinal;
uniform bool snow;
uniform vec3 observer;
varying vec3 dye;
void vertex(){
	vec4 r=INSTANCE_CUSTOM;
	longitudinal=(VERTEX.z+.207)/.445;
	if(snow){
		VERTEX+=vec3(.63*sin(clock*.86+r.x*46.3),.36*cos(clock*.426+r.x*32.),.57*cos(clock*.56+r.y*58.1));
		dye=vec3(.323,.746,.652)*(.41+.61*r.w);
	} else {
		float t=clock*(.17+.036*r.w)+r.x*6.283185;
		vec3 p=vec3(4.65*sin(t),-15.8+r.y*12.+.87*sin(.69*clock+15.*r.x),3.43*cos(t)+r.z*4.-5.4);
		vec3 delta=p-observer;
		float frightened=1.-smoothstep(.16,3.,length(delta));
		p+=normalize(delta+.0001)*frightened*1.64;
		VERTEX.x+=.051*sin(clock*(10.+14.*frightened)+r.w*24.+VERTEX.z*16.)*smoothstep(.002,.204,VERTEX.z);
		float s=sin(t-1.570796),c=cos(t-1.570796);
		VERTEX.xz=mat2(vec2(c,-s),vec2(s,c))*VERTEX.xz;
		NORMAL.xz=mat2(vec2(c,-s),vec2(s,c))*NORMAL.xz;
		float stripe=.7+.3*cos(VERTEX.z*65.);
		VERTEX=VERTEX*(.59+1.06*r.w)+p;

		dye=mix(vec3(.495,.763,.881),vec3(1.12,.774,.276),r.z);
		dye*=COLOR.rgb*(.41+.47*stripe+.52*r.y);
	}
}
void fragment(){
	ALBEDO=dye;
	if(!snow){
		vec3 sun=normalize((VIEW_MATRIX*vec4(-.38,.82,.434,0.)).xyz);
		vec3 plate=plating(NORMAL,VIEW,sun,longitudinal);
		ALBEDO=dye*(.756+.348*plate.x)+pearl_light(plate)*.29;
	}
}
