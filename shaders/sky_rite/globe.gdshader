shader_type spatial;
render_mode unshaded, fog_disabled, shadows_disabled;
uniform sampler2D sea : source_color, filter_linear_mipmap_anisotropic, repeat_disable;
uniform sampler2D field : repeat_enable, filter_linear_mipmap;
uniform float age;
uniform float pulse;
uniform float evaporate;
uniform vec3 source;
uniform float force;
uniform float downbeat;
uniform float gild;
uniform float reserve=1.;
varying vec3 local;
void vertex() {
	local=normalize(VERTEX);
}
// Projection onto the polar cap avoids a longitudinal seam over the player.
float density(vec2 p) {
	p+=vec2(age*.0016,-age*.0005);
	vec2 warp=texture(field,p*.57).rr-vec2(.53);
	float n=texture(field,p+warp*.29).r;
	float m=texture(field,1.67*p.yx+vec2(.341,.615)-warp*.22).r;
	float curls=texture(field,p*6.2+vec2(n,m)*.17).r;
	float d=texture(field,p*14.8+vec2(.11,-.79)).r;
	return .50*n+.24*m+.18*curls+.08*d;
}
void fragment() {
	vec3 point=normalize(local);
	float h=max(0.,dot(VIEW,NORMAL));
	vec2 st=point.xz;
	vec2 p=st*1.39;
	vec2 map_uv=.5+st*.68;
	vec3 land=texture(sea,map_uv).rgb;
	float high=texture(field,st*11.).r;
	vec3 light=normalize(vec3(.37,.69,-.57));
	float sun=clamp(.49+.5*dot(light,point),0.,1.);
	land*=.74+.47*sun+.11*high;
	land=mix(land,vec3(.068,.18,.32),.115);
	// The surface wave is a geodesic, in metres, centred on the stroke.
	// Displace the air along its tangent ahead of the crest. The cleared
	// interior cannot fill back in as the noise moves.
	float central_angle=acos(clamp(dot(point,source),-1.,1.));
	float range=central_angle*108.;
	vec3 radial=(point-source)+vec3(.00001);
	vec3 normal=normalize(radial);
	float distortion=texture(field,st*2.93+age*.005).r-.5;
	float front=range+smoothstep(.19,6.,range)*(.46*high+2.38*distortion);
	float from_rim=front-evaporate;
	float approaching=exp(-.106*from_rim*from_rim)*smoothstep(.0,3.1,evaporate);
	float advance=(.94+.51*force)*approaching;
	vec2 swirl=vec2(-normal.z,normal.x);
	vec2 passenger=p-.037*normal.xz*advance+.012*advance*swirl*distortion;
	float thin=density(passenger);
	float shadow=texture(field,passenger+vec2(.016,-.03)).r;
	float track=smoothstep(.0,.42,evaporate)*(1.-smoothstep(-1.82,.136,from_rim));
	float sky=reserve;
	float cloud=smoothstep(.303,.412,thin+(sky-1.)*.162);
	float shelf=smoothstep(.442,.486,thin);
	float cell=smoothstep(.48,.553,thin+.015*high);
	float top=smoothstep(.56,.641,thin);
	float penumbra=.45+.55*smoothstep(.31,.6,shadow);
	float fill=(1.-track)*cloud;
	vec3 atmosphere=mix(vec3(.265,.37,.558),vec3(.56,.696,.819),penumbra);
	atmosphere=mix(atmosphere,vec3(.748,.81,.91),.86*shelf);
	atmosphere=mix(atmosphere,vec3(.947,.966,.987),cell);
	atmosphere+=vec3(.059,.045,.027)*top;
	atmosphere*=.82+.19*sun;
	land*=1.-.58*penumbra*(1.-track);
	// The first instant reveals a cold surface in the cloud shadow. The
	// sunlight catches up behind the wave, making the front readable.
	float late=smoothstep(.16,1.47,downbeat-.012*range);
	land=mix(land*vec3(.32,.364,.427)+vec3(.002,.006,.018),land,late);
	vec3 ground=mix(land,atmosphere,fill);

	float comb=texture(field,vec2(range*.033+downbeat*.032,normal.x*1.51+normal.y+.61*normal.z)).r;
	float pile=approaching*smoothstep(-1.56,.047,from_rim)*(.37+.77*comb);
	ground=mix(ground,vec3(.98,1.04,1.1),min(1.,pile));
	float line=abs(from_rim+.92-.81*comb);
	float surge=exp(-2.98*line)*smoothstep(.0,1.66,evaporate);
	float wake=exp(-.297*abs(from_rim+2.6))*smoothstep(-.89,-.48,-from_rim)*smoothstep(.31,3.14,evaporate);
	ground+=vec3(.178,.721,.999)*(surge*(.49+.69*force)+wake*smoothstep(.44,.69,comb)*.086);
	// A separate drawing of light precedes the clearing. No second camera.
	float gap=abs(front-pulse);
	float ring=(1.-smoothstep(.024,.163,gap))+.57*exp(-2.39*gap);
	float primed=smoothstep(.16,1.23,pulse);
	ground*=1.-vec3(.58,.438,.14)*exp(-.646*gap)*primed;
	ground+=vec3(.17,.73,1.17)*ring*primed*(.21+1.23*high);
	float horizon=pow(1.-h,2.);
	ground=mix(ground,vec3(.33,.52,.828),min(.88,horizon*.96));
	ground+=vec3(.69,.875,1.)*pow(1.-h,9.);
	ground=mix(ground,ground*vec3(1.07,.69,.37)+vec3(.065,.021,.003),gild*.64);
	ALBEDO=ground;
}
