shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, blend_premul_alpha, shadows_disabled;
#include "res://shaders/small_magic/noise.gdshaderinc"
#include "res://shaders/combustion.gdshaderinc"
uniform sampler2D climate : filter_linear,repeat_enable;
uniform float clock;
uniform float phase;
uniform float lift[8];
uniform vec2 touch_uv;
varying vec2 along;
varying flat vec3 air;

void vertex(){
	vec4 r=INSTANCE_CUSTOM;
	vec4 s=textureLod(climate,r.xy,0.);
	float density=step(.003,length(MODEL_MATRIX[2].xyz))*smoothstep(.09+.283*r.z,.743+.156*r.z,s.r);
	float energy=density*(1.-s.g)*(1.-s.b)*(1.-.58*s.a);
	float pulse=.77+.15*sin(clock*13.76+21.*r.w)+.086*cos(clock*19.41+15.3*r.z);
	vec3 tip=MODEL_MATRIX[3].xyz+MODEL_MATRIX[2].xyz*(.95-.64*s.a);
	float seed=19.*r.z+11.*r.w;
	float h=UV.y;
	vec3 span=vec3(cos(seed),0.,sin(seed));
	if(VERTEX.z>.45) span=vec3(-span.z,0.,span.x);
	float height=(.135+.292*r.w)*pulse*energy;
	vec3 plume=vec3(.076*sin(seed+clock*5.8),height,.031*cos(seed*1.7+clock*4.));
	vec3 q=tip+span*(UV.x*2.-1.)*(.044+.051*r.z)*density;
	q+=h*vec3(plume.x*h,plume.y,plume.z*h);
	q.xz+=h*h*height*vec2(.18+.081*sin(phase*3.),.086);
	along=vec2(UV.x*2.-1.,h);
	air=vec3(energy,seed,density);
	POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(q,1.);
}
void fragment(){
	float y=along.y;
	float phase_up=5.83*clock+air.y;
	float curl=aNoise(vec2(along.x*.756+air.y,3.27*y-phase_up))-.5;
	float x=along.x+1.065*y*curl;
	float shred=aNoise(vec2(x*2.15+phase_up*.083,5.16*y-phase_up*1.67));
	float d=.91-.64*y-abs(x)-.44*y*y+(shred-.61)*(.29+.97*y)+.41*curl;
	float density=smoothstep(-.11,.352,d)*(1.-smoothstep(.68,1.,y));
	float heat=clamp(.248+.76*d+.126*shred-.31*y,.0,1.)*air.x;
	float a=density*air.z*smoothstep(.01,.2,air.x)*smoothstep(.0,.084,y);
	if(a<.006)discard;
	ALBEDO=combustion(heat)*a;
	ALPHA=a*.89;
}
