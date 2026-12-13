shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled;
#include "res://shaders/shoal_optics.gdshaderinc"
uniform sampler2D field : filter_linear_mipmap, repeat_enable;
uniform vec4 spine[53];
uniform vec4 axis[53];
uniform bool swimmer=true;
uniform float age;
uniform float gold;
uniform float brightness=1.;
varying float flow;

void vertex(){
	if(swimmer){
		int i=int(round(UV.x*52.));
		vec3 at=spine[i].xyz;
		vec3 along=normalize(spine[min(i+1,52)].xyz-spine[max(i-1,0)].xyz);
		vec3 across=axis[i].xyz;
		vec3 up=normalize(cross(along,across));
		float a=UV.y*6.2831853+axis[i].w;
		float fan=.12*sin(5.*a+age*7.+UV.x*32.);
		float fin=pow(max(0.,sin(a)),18.)*(.33+.27*sin(72.*UV.x-age*12.));
		vec3 n=across*cos(a)+up*sin(a);
		VERTEX=at+n*spine[i].w*(1.+fan+fin)+along*fin*.19;
		NORMAL=n;
	}
	flow=swimmer?UV.x*4.:VERTEX.z*.28;
}
void fragment(){
	vec3 n=normalize(NORMAL);
	float edge=1.-abs(dot(VIEW,n));
	vec3 light_dir=normalize((VIEW_MATRIX*vec4(-.42,.74,.32,0.)).xyz);
	float faced=dot(n,light_dir);
	vec3 scales=plating(n,VIEW,light_dir,swimmer?UV.x:.45);
	vec2 s=vec2(flow-age*.89,UV.y*1.36+flow*.42);
	float n1=texture(field,s).r;
	float n2=texture(field,s*vec2(.67,2.2)+.09*age+n1*.25).r;
	float scale=smoothstep(.348,.42,n1*.59+n2*.41+.071*faced);
	vec3 cool=mix(vec3(.024,.135,.426),vec3(.802,.147,.006),gold);
	vec3 warm=mix(vec3(.035,.59,.855),vec3(1.03,.572,.015),gold);
	vec3 crest=mix(vec3(.741,1.,1.17),vec3(1.45,1.25,.293),gold);
	vec3 base=mix(cool,warm,scale);
	float stroke=smoothstep(.547,.584,n2+.058*faced);
	float highlight=1.-smoothstep(.006,.039,abs(.534-n1-.031*sin(6.28*s.x)));
	base=mix(base,crest,max(stroke,.89*highlight));
	base+=pow(edge,3.)*vec3(1.22,1.05,.79);
	ALBEDO=(base*(.926+.097*scales.x)+pearl_light(scales)*.26)*brightness;
}
