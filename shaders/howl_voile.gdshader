shader_type spatial;
render_mode blend_mix, cull_back, depth_draw_never, ambient_light_disabled, diffuse_burley, specular_schlick_ggx;
#include "res://shaders/howl_linen.gdshaderinc"
uniform float dusk=0.;
uniform float night=0.;
varying vec2 cloth_uv;
varying vec2 cloth_size;
varying float selvedge;
void vertex(){
	cloth_size=1./max(vec2(.0001),vec2(length(warp_axis.xyz),length(weft_axis.xyz)));
	cloth_uv=vec2(dot(warp_axis,vec4(VERTEX,1.)),dot(weft_axis,vec4(VERTEX,1.)));
	selvedge=step(28.75,floor(COLOR.a*96.));
	displace_cloth(VERTEX,NORMAL);
}
float edging(float x,float w){
	float aa=max(.00024,fwidth(x)*.61);
	return 1.-smoothstep(w-aa,w+aa,abs(x));
}
float leaf(vec2 uv,vec2 axis,vec2 radius){
	vec2 st=vec2(dot(uv,axis),dot(uv,vec2(-axis.y,axis.x)))/radius;
	return 1.-smoothstep(.81,1.18,dot(st,st));
}
void fragment(){
	// Gold thread runs in metres, keeping the repeat size at every window.
	vec2 uv=cloth_uv;
	vec2 st=cloth_size*uv;
	vec2 gap=min(st,cloth_size-st);
	float trim=edging(gap.x-.012,.0036)+edging(gap.x-.029,.0016);
	float hem=cloth_size.y-st.y;
	float binding=edging(hem-.028,.006)+edging(hem-.043,.0013)+edging(hem-.155,.003);
	float scallop=.086+.022*cos(st.x*TAU/.171);
	float vine=edging(hem-scallop,.0021);
	vec2 c=vec2(mod(st.x+.0855,.171)-.0855,hem-.106);
	float goldbud=leaf(c-vec2(0.,.013),vec2(0.,1.),vec2(.014,.0057));
	goldbud+=leaf(vec2(abs(c.x)-.013,c.y-.008),vec2(.747,.664),vec2(.015,.005));
	goldbud+=leaf(vec2(abs(c.x)-.045,c.y+.013),vec2(.747,.664),vec2(.012,.0048));
	// A fine vertical chain of leaves down the two leading edges.
	vec2 border=vec2(gap.x-.047,mod(st.y,.143)-.0715);
	float arc=.0051*sin(st.y*TAU/.143);
	float braid=edging(border.x-arc,.00146)+leaf(border-vec2(.009,.006),vec2(.52,.854),vec2(.015,.004));
	float gold=clamp(max(selvedge,trim+binding+goldbud+vine+braid),.0,1.);
	float view_cos=abs(dot(normalize(NORMAL),normalize(VIEW)));
	float rim=pow(1.-view_cos,1.72);
	vec2 freq=st*vec2(498.,411.);
	vec2 woven=cos(TAU*freq)*exp(-3.7*fwidth(freq));
	float veil=.5+.5*sin(uv.x*TAU*6.+sin(uv.y*6.)*.21);
	float thread=.95+.027*(woven.x+woven.y);
	vec3 pearl=mix(vec3(1.01,.978,.908),vec3(1.0,.851,.747),dusk*.57);
	pearl=mix(pearl,vec3(.822,.831,.904),night*.55);
	vec3 silk=pearl*(.892+.083*veil+.211*rim)*thread;
	vec3 gilt=mix(vec3(.756,.351,.056),vec3(1.16,.764,.274),.51+.33*rim+.16*veil);
	ALBEDO=mix(silk*.63,gilt,gold);
	EMISSION=mix(silk*(.416+.097*rim+.108*veil-.146*dusk-.119*night),gilt*(.189+.133*rim),gold);
	ROUGHNESS=mix(.851,.389,gold);
	METALLIC=.42*gold;
	BACKLIGHT=pearl*(1.-gold)*.347;
	SPECULAR=mix(.176,.61,gold);
	ALPHA=mix(clamp(.419+.214*rim+.076*veil+.099*night+.06*(woven.x+woven.y),.30,.79),.967,gold);
}
