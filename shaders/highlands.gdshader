shader_type spatial;
#include "res://shaders/howl_weather.gdshaderinc"
render_mode cull_disabled,specular_disabled;
uniform float evening=0.;
uniform float distance_band=0.;
uniform sampler2D schist : source_color,filter_linear_mipmap,repeat_enable;
varying vec3 wp;
varying vec3 normal_world;
float rock_hash(vec2 p){
	vec3 a=fract(vec3(p.xyx)*vec3(.181,.241,.113));
	a+=dot(a,a.zxy+21.39);
	return fract((a.x+a.y)*a.z);
}
float rock_noise(vec2 p){
	vec2 k=floor(p),u=fract(p);
	u=u*u*(3.-2.*u);
	return mix(mix(rock_hash(k),rock_hash(k+vec2(1.,0.)),u.x),
		mix(rock_hash(k+vec2(0.,1.)),rock_hash(k+1.),u.x),u.y);
}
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
	if(voyage_light.w>=0. && distance_band>.5){
		// Two separate silhouettes read the real ridge normals. Light the
		// shoulders in broken facets, then scatter cooler light in the valleys.
		float twilight=voyage_weather.y;
		float distant=smoothstep(1.,2.,distance_band);
		float ridge=dot(n,voyage_light.xyz);
		vec2 slopes=wp.xz+wp.y*vec2(.394,.193);
		float flank=rock_noise(slopes*.121+vec2(wp.y*.011,-wp.y*.033));
		float gully=rock_noise(slopes*.236+vec2(flank*2.14,.024*wp.y));
		float bank=rock_noise(slopes*.655+gully*2.21);
		float chips=rock_noise(wp.xz*2.01+vec2(wp.y*.78,bank));
		float veining=flank*.39+gully*.37+bank*.17+chips*.07;
		float face=smoothstep(-.221,.229,ridge+.608*(veining-.48)+.1*(rough-.22));
		float crease=smoothstep(.12,.82,rough+.74*bank);
		float summit=smoothstep(6.,37.,wp.y+rough*3.);
		float warm=pow(max(0.,dot(normalize(wp-CAMERA_POSITION_WORLD),voyage_light.xyz)),6.);
		// Windswept blue gullies and snow tongues on ledges, softened in
		// the distance. These masks are stationary in world coordinates.
		float line=wp.y+4.9*n.y+19.*(veining-.5)+2.*(rough-.16)-33.4;
		float snow=smoothstep(-.833,.911,line);
		float drifts=smoothstep(-4.,2.11,line);
		vec3 base=mix(vec3(.009,.060,.143),vec3(.069,.146,.363),distant);
		vec3 kiss=mix(vec3(.068,.247,.226),vec3(.239,.374,.532),summit);
		base=mix(base,mix(vec3(.068,.047,.174),vec3(.147,.101,.307),distant),twilight);
		kiss=mix(kiss,mix(vec3(.249,.146,.282),vec3(.811,.392,.423),summit),twilight);
		float strata=.553+.321*crease+.37*veining;
		vec3 shape=mix(base,kiss,face*cloud_pattern(wp)*(.386+.614*crease))*strata;
		vec3 ice_blue=mix(vec3(.183,.313,.707),vec3(.317,.179,.441),twilight);
		vec3 snowlight=mix(vec3(1.341,1.32,1.13),vec3(1.731,.728,.605),twilight);
		float edge_light=smoothstep(.231,.644,face+.359*veining);
		vec3 glaciers=mix(ice_blue,snowlight,edge_light);
		shape=mix(shape,glaciers*mix(.757,1.,drifts),snow);
		float layer=(1.-smoothstep(1.,39.,wp.y))*(.218+distant*.298);
		vec3 in_air=mix(vec3(.271,.641,1.086),vec3(.563,.282,.583),twilight);
		shape=mix(shape,in_air,layer);
		shape+=warm*vec3(.194,.096,.073)*voyage_light.w;
		ALBEDO=shape*.071;
		EMISSION=shape*.853;
	}else if(voyage_light.w>=0.){
		ALBEDO=field_palette(local,wp);
	}
	ROUGHNESS=.93;
}
