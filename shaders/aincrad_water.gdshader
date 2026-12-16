shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;
// A wave packet is stored as horizontal centre, age and displacement. No shader TIME:
// the wave phase, reflections and reeds all stop and rewind with the first floor.
uniform float world_time;
uniform sampler2D reflection_buffer:source_color,filter_linear,repeat_disable;
uniform bool use_reflection=false;
uniform float wind_chop=1.;
uniform vec4 deep:source_color=vec4(.09,.209,.219,1.);
uniform vec4 shoal:source_color=vec4(.45,.431,.329,1.);
// Same 14 gravity and capillary modes as the feature shot. k.y changes sign in Y-up.
const vec4 WAVES[14]=vec4[14](
	vec4(-0.3498236,1.7862625,1.1034451,0.0102015),
	vec4(1.6045976,-1.5657302,3.3519829,0.0104005),
	vec4(3.4886027,-1.2713805,1.0251046,0.0137396),
	vec4(4.3788020,0.5619414,4.9923280,0.0091037),
	vec4(5.8856828,1.5016734,4.0658664,0.0120299),
	vec4(7.5798719,-3.0726069,2.7664075,0.0082391),
	vec4(13.2810680,2.0667341,3.7733986,0.0087783),
	vec4(14.6276902,-11.4533709,4.9530584,0.0114267),
	vec4(17.3130499,16.8617483,2.5518089,0.0076300),
	vec4(30.2129032,12.5382982,1.1944783,0.0079440),
	vec4(26.5431137,-41.4409723,5.8437992,0.0122571),
	vec4(70.3572510,0.8601150,1.2022525,0.0116426),
	vec4(28.4548519,92.3179419,3.9425555,0.0117840),
	vec4(125.3783706,-58.2262476,3.3189711,0.0085105) );
uniform bool mobile=false;
uniform vec4 fronts[8];
uniform bool disturbed=false;
uniform vec3 sunshine=vec3(.9332,.328,.1462);
varying vec2 coast;
void vertex() {
	coast=(MODEL_MATRIX*vec4(VERTEX,1.)).xz;
}
float fetch_noise(vec2 p){
	vec2 i=floor(p),f=fract(p);
	f=f*f*(3.-2.*f);
	vec4 h=fract(sin(dot(i,vec2(71.61,43.72))+vec4(0.,71.61,43.72,115.33))*12135.17);
	return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y);
}
void fragment(){
	float dist=distance(CAMERA_POSITION_WORLD.xz,coast);
	float column=max(UV.x,.0);
	float fetch=clamp(column*2.73,0.,1.);
	float fade=1.-smoothstep(16.,mobile?66.:175.,dist);
	float t=world_time;
	vec2 v=coast-vec2(904.,-1489.);
	float gust=fetch_noise(v*.084+t*vec2(.049,.031));
	vec2 p=v+.08*(vec2(fetch_noise(v*.83+t*.39),fetch_noise(v*.51+t*.519))-.5);
	vec2 n=vec2(0.);
	// Remove unresolved waves smoothly before undersampling. The ripple clock remains reversible.
	float footprint=max(.00001,max(length(dFdx(p)),length(dFdy(p))));
	for(int i=0;i<14;i++){
		if(mobile && i==8)break;
		vec4 mode=WAVES[i];
		float k=length(mode.xy);
		float omega=sqrt(9.81*k+.000073*k*k*k);
		float phase=dot(p,mode.xy)-omega*t+mode.z;
		float amplitude=mode.w*(1.-smoothstep(1.63,5.817,footprint*k));
		n-=mode.xy*(amplitude/k)*(cos(phase)+.211*cos(phase*2.));
	}
	n*=wind_chop*(.619+1.15*gust);
	if(disturbed && dist<19.){
		for(int i=0;i<8;i++){
			vec4 wave=fronts[i];
			vec2 r=coast-wave.xy;
			float d=length(r);
			float crest=d-.32-wave.z*1.79;
			float pulse=sin(crest*18.)*exp(-6.26*crest*crest);
			n+=r/max(.014,d)*pulse*wave.w*exp(-wave.z*1.24)*.319;
		}
	}
	n*=mix(.41,1.,fetch)*(.43+.57*fade);
	vec3 world_n=normalize(vec3(-n.x,1.,-n.y));
	vec3 eye=normalize((INV_VIEW_MATRIX*vec4(VIEW,0.)).xyz);
	float facing=max(.0,dot(eye,world_n));
	float schlick=.022+.978*pow(1.-facing,5.);
	vec3 reflected=reflect(-eye,world_n);
	float sun=max(.0,dot(normalize(sunshine),reflected));
	vec3 sky=mix(vec3(.361,.489,.576),vec3(.157,.293,.516),smoothstep(.012,.69,reflected.y));
	float heat=smoothstep(.5,.91,sin(coast.x*.009+coast.y*.014)*.53+.5);
	vec3 bed=mix(vec3(.083,.122,.074),shoal.rgb,heat);
	vec3 water=mix(bed,deep.rgb,1.-exp(-1.86*column/max(.34,facing)));
	if(use_reflection){
		vec3 mirrored=mat3(VIEW_MATRIX)*(reflected-reflect(-eye,vec3(0.,1.,0.)));
		vec2 uv=vec2(SCREEN_UV.x,1.-SCREEN_UV.y)+vec2(mirrored.x,mirrored.y)*.316;
		float edge=smoothstep(.0,.027,min(min(uv.x,uv.y),min(1.-uv.x,1.-uv.y)));
		vec3 scene=textureLod(reflection_buffer,uv,.0).rgb;
		sky=mix(sky,scene*1.47,edge);
	}
	ALBEDO=water*(1.-schlick);
	NORMAL=normalize((VIEW_MATRIX*vec4(world_n,0.)).xyz);
	ROUGHNESS=.144;
	SPECULAR=use_reflection?.061:.286;
	EMISSION=sky*schlick*(use_reflection?.89:.64)+vec3(1.,.791,.58)*pow(sun,943.)*2.78;
}
