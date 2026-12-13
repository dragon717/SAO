shader_type spatial;
render_mode cull_disabled,specular_disabled;
uniform float evening=0.;
uniform float distance_band=0.;
uniform sampler2D schist : source_color,filter_linear_mipmap,repeat_enable;
varying vec3 wp;
varying vec3 normal_world;
void vertex(){wp=VERTEX;normal_world=NORMAL;}
void fragment(){
	vec3 n=normalize(normal_world);
	if(n.y<0.){n=-n;}
	float fleck=sin(wp.x*3.6+wp.z*2.8)+.43*cos(wp.y*8.-wp.x*5.6)+.19*sin(wp.z*20.);
	vec3 blend=pow(abs(n),vec3(4.));
	blend/=max(.001,blend.x+blend.y+blend.z);
	vec3 q=wp*(distance_band>.5?.085:.27);
	vec3 stone=texture(schist,q.zy).rgb*blend.x+texture(schist,q.xz).rgb*blend.y+texture(schist,q.xy).rgb*blend.z;
	float rough=dot(stone,vec3(.28,.63,.09));
	float light=smoothstep(-.1,.48,dot(n,normalize(vec3(-.46,.56,.61)))+.23*(rough-.25));
	vec3 rock=stone*mix(vec3(.51,.64,.85),vec3(1.23,1.17,.98),light);
	float grass=smoothstep(.54,.92,n.y+.074*fleck+rough*.36);
	vec3 moss=mix(vec3(.038,.101,.06),vec3(.29,.49,.091),light)*(.61+rough);
	vec3 local=mix(rock,moss,grass);
	float high=smoothstep(11.,27.,wp.y+fleck+rough*6.);
	vec3 foot=mix(vec3(.032,.096,.13),vec3(.24,.43,.168),light)*(.54+.87*rough);
	vec3 far=mix(foot,mix(vec3(.071,.123,.27),vec3(.34,.4,.53),light)*(.65+rough),high);
	float ice=smoothstep(38.,46.,wp.y+fleck+7.*n.y+3.*rough);
	far=mix(far,mix(vec3(.55,.65,.91),vec3(1.,.99,.88),light),ice);
	float haze=clamp(.24-.011*wp.y+.096*distance_band,.079,.56);
	vec3 tint=mix(vec3(.32,.62,.89),vec3(.89,.38,.39),evening);
	vec3 hill=mix(far,tint,haze);
	ALBEDO=mix(local,hill*.41,step(.5,distance_band));
	EMISSION=hill*(.61-.26*evening)*step(.5,distance_band);
	ROUGHNESS=.93;
}
