shader_type spatial;
render_mode cull_disabled,diffuse_lambert,ambient_light_disabled;
#include "res://shaders/howl_lightfield.gdshaderinc"
#include "res://shaders/howl_linen.gdshaderinc"
uniform float evening=0.;
instance uniform float exposed_wood=0.;
varying vec3 stain;
varying float kind;
void vertex(){
	displace_cloth(VERTEX,NORMAL);
	kind=floor(COLOR.a*96.);
	stain=COLOR.rgb;
}
void fragment(){
	int k=int(kind+.5);
	vec3 c=stain;
	if(k==9){
		float mark=abs(fract(UV.x*9.)-.5);
		c=mix(vec3(.269,.049,.032),vec3(.596,.481,.341),smoothstep(.235,.252,mark));
	}
	float grain=.071*sin(UV.y*86.+sin(UV.x*3.1)*1.73)+.022*sin(UV.y*118.+cos(UV.x*9.5)*4.47);
	if(k==1){
		float brush=sin(31.*UV.y+sin(UV.x*7.4)*2.117);
		float wash=.849+.091*brush+grain;
		c*=wash;
		c=mix(c,c*vec3(1.15,1.306,1.481)+vec3(.026,.021,.013),exposed_wood);
		c=mix(c,vec3(.049,.066,.063),.092*exposed_wood*smoothstep(.67,.898,brush));
	}
	if(k==38)c*=vec3(.76,.841,.893);
	if(k>=32)c*=.773;
	float edge=pow(1.-abs(dot(VIEW,NORMAL)),2.);
	c=balanced_dye(c,.799);
	ALBEDO=c*vec3(.877,.93,.937);
	METALLIC=(k==3||k==4)?.32:0.;
	ROUGHNESS=k==3?.472:.832;
	SPECULAR=.173;
	EMISSION=sky_fill(c,normalize(mat3(INV_VIEW_MATRIX)*NORMAL))+vec3(.018,.018,.021)*edge;
	if(k==10)EMISSION+=vec3(.9,.42,.18)*(1.1+evening);
}
