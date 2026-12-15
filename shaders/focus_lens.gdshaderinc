// Raised, optically shallow capsule. Keep the text and the click surface fixed.
uniform sampler2D world_image : hint_screen_texture, repeat_disable, filter_linear_mipmap;
uniform vec2 extent;
uniform float elevation;
uniform float presence;
uniform vec2 pointer;
uniform bool light_face;
uniform bool mixed_room;
const vec2 pad=vec2(11.,14.);

vec4 focus_at(vec2 uv,vec2 screen,vec2 pixel,vec2 view){
	vec2 p=(uv*2.-1.)*(extent+pad);
	vec2 dx=dFdx(p),dy=dFdy(p);
	mat2 to_pixel=inverse(mat2(dx,dy));
	float aa=clamp(.52*length(vec2(length(dx),length(dy))),.58,2.2);
	float radius=extent.y;
	// Long elliptic ends and a gently crowned upper face.
	float end=min(extent.x,radius*1.38);
	vec2 cap=vec2(end,radius);
	float stem=extent.x-end;
	vec2 q=vec2(p.x-clamp(p.x,-stem,stem),p.y)/cap;
	float r=length(q);
	float d=(r-1.)*radius;
	float cover=1.-smoothstep(-aa,aa,d);
	vec2 below=vec2(q.x,q.y-(1.45+4.8*elevation)/radius);
	float drop=exp(-max(0.,(length(below)-1.)*radius)/(1.6+3.4*elevation));
	if(cover<.001){
		return vec4(.025,.062,.096,drop*presence*(.095+.23*elevation));
	}
	vec2 n=q/max(r,.001);
	float curve=sqrt(max(0.,1.-r*r));
	float shoulder=pow(min(1.,r),2.6);
	vec2 refraction=(p*.018+n*shoulder*(1.8+2.3*elevation)-view*1.3);
	vec2 sample_uv=screen-(to_pixel*refraction)*pixel;
	vec3 through=textureLod(world_image,sample_uv,1.12+curve*1.58).rgb;
	#ifdef SPATIAL_FOCUS
	through=sqrt(max(through,vec3(0.)));
	#endif
	through=clamp(through,vec3(0.),vec3(1.));
	vec2 light=normalize(vec2(-.35,-1.)+view*.53+pointer*vec2(.58,.31));
	float facing=dot(n,light);
	float rim=1.-smoothstep(.12,aa+1.,abs(d+1.03));
	float caustic=pow(max(0.,-facing),4.)*exp(-abs(d+3.)*.52);
	float reflection=pow(max(0.,facing),3.)*(.65+.35*cos(4.1*p.x/extent.x-pointer.x*3.));
	float sheen=smoothstep(.15,1.,-q.y)*(.15+.15*reflection);
	float bloom=exp(-length((p/extent-pointer)*vec2(2.4,.8))*1.73);
	vec3 sky=light_face?vec3(.88,.973,1.):vec3(.069,.19,.253);
	vec3 color=mix(through,sky,mixed_room?.86:(light_face?.56:.73));
	color*=1.-shoulder*.28;
	color+=vec3(.8,.946,1.)*(rim*(.126+.56*reflection)+.28*caustic+sheen+.105*bloom);
	float alpha=mix(.35,.67,elevation)+.27*rim+.15*shoulder;
	if(mixed_room)alpha*=.76;
	#ifdef SPATIAL_FOCUS
	color*=color;
	#endif
	return vec4(color,cover*min(1.,alpha)*presence);
}
