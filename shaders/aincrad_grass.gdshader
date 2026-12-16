shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;
uniform sampler2D contours : filter_nearest, repeat_disable;
uniform float world_time;
uniform float backlight_gain=.17;
uniform float wind_gain=1.;
uniform float spacing=.23;
uniform float start_range;
uniform float end_range=14.;
uniform vec3 player;
uniform vec4 gust;
varying vec3 leaf;
varying float softness;

float knot(vec2 p){
	return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));
}
float bed(ivec2 uv){return texelFetch(contours,clamp(uv,ivec2(0),ivec2(640)),0).r;}
float height_at(vec2 p){
	vec2 u=(p-vec2(-5120.,-9600.))*.0625;
	ivec2 i=ivec2(floor(u));
	vec2 d=fract(u);
	float a=bed(i), b=bed(i+ivec2(1,0)), c=bed(i+ivec2(0,1)), e=bed(i+ivec2(1,1));
	return d.x+d.y<1.?a+(b-a)*d.x+(c-a)*d.y:e+(c-e)*(1.-d.x)+(b-e)*(1.-d.y);
}
#include "res://shaders/aincrad_paths.gdshaderinc"
void vertex(){
	// Wrap an evenly sampled square around the viewer. Every occupied cell has a
	// persistent seed, so individual grass roots do not slide when crossing a tile boundary.
	vec2 cell=MODEL_MATRIX[3].xz+floor(player.xz/spacing);
	vec2 random=vec2(knot(cell),knot(cell.yx*vec2(.916,-1.76)+17.533));
	vec2 p=spacing*(cell+random);
	float d=length(p-player.xz);
	float visible=(1.-smoothstep(end_range*.78,end_range,d));
	if(start_range>.01)visible*=smoothstep(start_range*.75,start_range*1.15,d);
	float z=height_at(p);
	visible*=smoothstep(500.,505.,length(p-vec2(.0,534.)));
	visible*=smoothstep(.0,.84,max(abs(p.x)-64.,max(p.y-32.,-64.-p.y)));
	vec2 road=old_road(p);
	float clumps=sin(dot(p,vec2(.467,.51)))+.59*cos(dot(p,vec2(.537,-.933)));
	visible*=smoothstep(1.38,2.63,road.x+random.x*.5-.19+.27*clumps);
	visible*=smoothstep(151.,162.,length(p-vec2(0.,-9302.)));
	visible*=smoothstep(4.81,8.36,abs(p.x)+max(.0,p.y+9060.));
	if(p.x>112. && p.x<3168. && p.y< -1184. && p.y> -3232.)visible*=smoothstep(2.89,3.31,z);
	float patchiness=.489+.227*sin(p.x*.535+p.y*.917)+.142*cos(p.x*.86-p.y*.279)+.069*sin(p.y*2.97+p.x*4.1);
	float height=visible*(.481+.74*random.y+.713*patchiness)*(.979+.162*clumps);
	height*=mix(1.,.469,smoothstep(1.12,1.89,spacing));
	float dry=smoothstep(.21,.78,patchiness-.16*sin(dot(p,vec2(.153,.031))))*.81;
	float theta=6.283*random.x+.32;
	mat2 rot=mat2(vec2(cos(theta),sin(theta)),vec2(-sin(theta),cos(theta)));
	float v=UV.y;
	vec3 stalk=vec3(.0);
	stalk.xz=rot*VERTEX.xz*height;
	stalk.y=VERTEX.y*height;
	float force=.113*sin(p.x*.848-p.y*.615-world_time*1.56)+.049*sin(p.x*2.76+1.731*p.y-world_time*2.39);
	vec2 off=p-player.xz;
	vec2 foot=off/max(d,.026)*(1.-smoothstep(.091,.479,d))*.179;
	vec2 from_gust=p-gust.xy;
	float space=length(from_gust);
	vec2 pulse=from_gust/max(.08,space)*gust.w*(1.-smoothstep(.0,max(.015,gust.z),space));
	stalk.xz+=(vec2(.061+force,force*.28)*wind_gain+foot+pulse*.36)*height*v*v;
	stalk.y-=length(foot)*v*height*.46;
	VERTEX=vec3(p.x-cell.x+floor(player.x/spacing),z-.054,p.y-cell.y+floor(player.z/spacing))+stalk;
	NORMAL=normalize(vec3(force,.87,.19));
	leaf=mix(vec3(.057,.168,.026),vec3(.316,.327,.09),dry)*(.633+.59*random.x);
	leaf*=mix(.211,1.03,v);
	softness=v;
}
void fragment(){
	ALBEDO=leaf;
	ROUGHNESS=.907;
	SPECULAR=.213;
	BACKLIGHT=leaf*backlight_gain*softness;
	EMISSION=leaf*(.13+.076*softness);
}
