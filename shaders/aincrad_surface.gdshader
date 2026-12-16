shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;

// Each face carries its own texture-array layer. UV2 stores metal fraction and roughness.
// The radiometric tint is square-root encoded for 8-bit vertex colours.
uniform sampler2DArray stone : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2DArray relief : filter_linear_mipmap, repeat_enable;
uniform float world_time;
uniform int kind = 0;
uniform float normal_scale = .82;
uniform float erosion = 1.;
uniform float roughness_gain = 1.;
uniform ivec2 roof_maps=ivec2(-1);
uniform ivec4 lime_maps=ivec4(-1);
uniform int iron_map=-1;
uniform vec3 aging=vec3(0.);
varying flat float kiln;
uniform float transmission = .18;
uniform float portal_gain = 1.;
uniform int orchard_index=-1;
uniform int wicker_index=-1;
uniform int copper_index=-1;
uniform int bulb_index=-1;
uniform bool mobile = false;
varying flat float surface_layer;
varying vec3 pigment;
varying vec3 metric_position;
varying float lightness;
float grain(vec2 v) {
	vec2 i=floor(v), q=fract(v); q=q*q*(3.-2.*q);
	vec4 p=dot(i,vec2(142.8,61.7))+vec4(0.,142.8,61.7,204.5);
	vec4 a=fract(sin(p)*4301.67);
	return mix(mix(a.x,a.y,q.x),mix(a.z,a.w,q.x),q.y);
}
void vertex() {
	surface_layer=floor(COLOR.a*255.+.5);
	pigment=COLOR.rgb*COLOR.rgb*2.;
	vec3 p=VERTEX;
	vec3 world=(MODEL_MATRIX*vec4(p,1.)).xyz;
	lightness=1.;
	kiln=fract(sin(dot(MODEL_MATRIX[3].xz,vec2(15.721,37.931)))*1579.292);
	if(kind==1) {
		float wind=world_time*1.63+world.x*.79+world.z*.77;
		float strength=smoothstep(.3,3.85,p.y);
		p.x+=strength*(.053*sin(wind)+.017*cos(2.37*wind));
		p.y+=strength*.019*cos(1.77*wind);
		pigment*=INSTANCE_CUSTOM.rgb;
	} else if(kind==2) {
		float seed=dot(MODEL_MATRIX[3].xz,vec2(.61,.331));
		float rate=INSTANCE_CUSTOM.a;
		float step_phase=world_time*(5.01+.41*sin(seed))+seed;
		float moving=step(.015,rate);
		float u=world_time*rate*.62+seed;
		float gait=sin(step_phase)*moving;
		float lf=smoothstep(-.056,.056,p.x)*2.-1.;
		float hip=1.-smoothstep(.08,.98,p.y);
		float sleeves=smoothstep(.17,.33,abs(p.x))*smoothstep(.65,.853,p.y)*(1.-smoothstep(.93,1.43,p.y));
		p.z+=gait*lf*(hip*.16-.117*sleeves);
		p.y+=.087*max(.0,lf*cos(step_phase))*hip*moving;
		p.y+=smoothstep(.37,1.,p.y)*(.006*sin(u)+.018*gait*gait);
		p.x+=.015*sin(step_phase)*smoothstep(.3,1.,p.y);
		float turn=3.14159265*smoothstep(-.31,.31,-cos(u))*moving;
		p.xz=mat2(vec2(cos(turn),sin(turn)),vec2(-sin(turn),cos(turn)))*p.xz;
		NORMAL.xz=mat2(vec2(cos(turn),sin(turn)),vec2(-sin(turn),cos(turn)))*NORMAL.xz;
		p.z+=sin(u)*2.13*moving;
		pigment*=mix(INSTANCE_CUSTOM.rgb,vec3(1.),.72*smoothstep(1.41,1.61,p.y));
	} else if(kind==3) {
		float w=.37*sin(world_time*1.68+world.z*.39+world.x*.916+UV.y*4.6);
		p.y+=.055*w*UV.y;
		p.z+=.51*w*UV.y;
		vec2 uv=(UV-vec2(.5,.44))*vec2(1.,2.93);
		float rim=1.-smoothstep(.008,.019,abs(length(uv)-.28));
		float stripe=1.-smoothstep(.008,.016,abs(abs(uv.x)-.43));
		float crest=1.-smoothstep(.009,.027,abs(abs(uv.x)*2.53+abs(uv.y)-.5));
		pigment=mix(pigment,vec3(.56,.29,.071),max(rim,max(stripe,crest)));
	} else if(kind==4) {
		float w=sin(world_time*1.23+p.x*2.9+world.z*.63);
		p.y+=.061*w*sin(UV.y*1.7);
	} else if(kind==5) {
		float t=world_time*.103;
		p.xz=mat2(vec2(cos(t),sin(t)),vec2(-sin(t),cos(t)))*p.xz;
		NORMAL.xz=mat2(vec2(cos(t),sin(t)),vec2(-sin(t),cos(t)))*NORMAL.xz;
		p.y+=.081*sin(world_time);
		lightness=p.y;
	} else if(kind==7) {
		float t=-world_time*(.426+.072*fract(MODEL_MATRIX[3].x*.473));
		mat2 wind=mat2(vec2(cos(t),sin(t)),vec2(-sin(t),cos(t)));
		p.xy=wind*p.xy;
		NORMAL.xy=wind*NORMAL.xy;
	}
	VERTEX=p;
	metric_position=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment() {
	vec3 wp=metric_position;
	vec3 tc=vec3(UV,surface_layer);
	vec4 d=texture(stone,tc);
	vec3 rg=texture(relief,tc).rgb;
	float meters=distance(CAMERA_POSITION_WORLD,wp);
	// For leaf cards the interpolated normal can already have been flipped
	// by the two-sided renderer. The visible hemisphere is defined by VIEW.
	vec3 N=normalize(NORMAL);
	if(dot(N,VIEW)<0.)N=-N;
	vec3 dp1=dFdx(VERTEX),dp2=dFdy(VERTEX);
	vec2 dt1=dFdx(UV),dt2=dFdy(UV);
	if(d.a<.33)discard;
	if(CAMERA_VISIBLE_LAYERS==524288u && wp.y<2.996)discard;
	vec3 color=d.rgb*pigment;
	float micro=grain(wp.xz*.61+wp.y*.215);
	float macro=grain(wp.xz*.128);
	float weather=mix(1.,mix(.8,1.06,.69*macro+.31*micro),erosion);
	if(kind==0) {
		color*=weather*mix(1.-.35*erosion,1.,smoothstep(.0,1.14,wp.y+micro*.76));
	}
	float rough=clamp(rg.b*UV2.y*roughness_gain,.16,.986);
	if(kind==0) {
		int index=int(surface_layer);
		if(any(equal(roof_maps,ivec2(index)))) {
			// The seed belongs to the whole roof, not an individual triangle.
			vec3 batch=mix(vec3(.61,.59,.57),vec3(1.27,1.12,.92),kiln);
			float lichen=smoothstep(.55,.77,micro*.48+macro*.52);
			color*=mix(vec3(1.),batch,aging.x);
			color=mix(color,color*vec3(.449,.626,.488)+vec3(.012,.026,.009),lichen*aging.x);
		} else if(index==iron_map || (UV2.x>.56 && UV2.x<=1.)) {
			float drip=grain(wp.xz*2.73+wp.y*.281);
			float oxide=smoothstep(.495,.741,drip*.53+micro*.23+macro*.24)*aging.y;
			color=mix(color,color*vec3(1.69,.82,.61)+vec3(.029,.008,.002),oxide);
			rough=mix(rough,.74,oxide);
		} else if(wp.y<2. && any(equal(lime_maps,ivec4(index)))) {
			float foot=1.-smoothstep(.03,.29+.48*micro+1.11*macro,wp.y);
			float damp=foot*aging.z*smoothstep(.34,.62,micro*.51+macro*.49);
			color=mix(color,color*vec3(.283,.431,.227)+vec3(.014,.023,.006),damp);
			rough=mix(rough,.39,.57*damp);
		}
	}
	if(kind==8) {
		int id=int(surface_layer);
		// Local metres keep millimetre-scale grain out of the 334 m world offset.
		vec3 detail=wp-vec3(64.157,.982,337.31);
		float points=grain(detail.xz*421.+detail.y*244.);
		float band=grain(detail.xz*27.1+detail.y*34.37);
		float pock=grain(detail.xy*193.+detail.z*61.);
		if(id==copper_index){
			float clean=smoothstep(.103,.981,band*.51+pock*.264+.172*points+.131*micro);
			color=mix(vec3(.116,.031,.008),vec3(.719,.327,.066),clean);
			color*=.719+.39*points;
			rough=clamp(.537-.191*clean+.112*pock,.284,.771);
		}
		if(id==orchard_index || id==bulb_index){
			float fleck=smoothstep(.711,.95,points)*.469;
			color=mix(color,vec3(.334,.146,.044),fleck);
			color*=.719+.429*band+.252*pock;
			if(id==orchard_index)color=mix(color,vec3(.39,.161,.019)*pigment,smoothstep(.536,.98,band)*.31);
			rough=clamp(.44+.19*band+.11*points+(id==bulb_index?.092:.0),.38,.81);
		}
		if(id==wicker_index){
			float reed=grain(vec2(wp.x*.716+wp.z,wp.y*83.2));
			color*=vec3(1.374,1.02,.757)*mix(.71,1.21,reed);
			rough=max(rough,.652);
		}
	}
	if(kind==6) {
		float wet=1.-smoothstep(.33,.56,micro*.77+macro*.23);
		color*=weather*mix(1.,.61,wet);
		rough=mix(rough,.238,wet);
	}
	if(surface_layer>.5 && meters<(mobile?22.:65.) && kind!=1 && kind!=2) {
		vec3 cot1=cross(dp2,N), cot2=cross(N,dp1);
		vec3 T=cot1*dt1.x+cot2*dt2.x;
		vec3 B=cot1*dt1.y+cot2*dt2.y;
		float f=inversesqrt(max(1.e-10,max(dot(T,T),dot(B,B))));
		float strength=kind==8?(int(surface_layer)==copper_index?.167:.579):1.;
		vec2 v=(rg.rg*2.-1.)*vec2(normal_scale,-normal_scale)*strength;
		N=normalize(N*sqrt(max(.119,1.-dot(v,v)))+f*(T*v.x+B*v.y));
	}
	float nv=dot(VIEW,N);
	if(nv<.018)N=normalize(N+VIEW*(.018-nv));
	NORMAL=N;
	ALBEDO=color;
	METALLIC=UV2.x>1.?0.:UV2.x;
	ROUGHNESS=rough;
	if(kind==1)BACKLIGHT=transmission*color;
	if(UV2.x>1.)EMISSION=(UV2.x-1.)*color;
	if(kind==5) {
		float f=pow(1.-clamp(dot(VIEW,N),.01,1.),2.);
		float rim=exp(-9.*abs(lightness));
		float shimmer=.69+.28*sin(world_time*.82+wp.x*.81+wp.z*.75);
		vec3 tint=mix(vec3(.016,.163,.279),vec3(.211,.737,.98),smoothstep(-1.71,.19,lightness));
		ALBEDO=tint*.62;
		METALLIC=.66;
		ROUGHNESS=.114;
		EMISSION=portal_gain*(tint*(.35*shimmer+.13*micro+f*1.26)+vec3(.52,.826,1.)*rim*1.56);
	}
}

