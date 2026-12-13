shader_type sky;
uniform sampler2D mural : filter_linear_mipmap, repeat_disable;
uniform bool linear_output=false;
uniform float maritime=0.;
uniform float clearing=0.;
uniform float stratosphere=0.;
uniform float evening=0.;
uniform float eclipse=0.;
uniform vec3 spell_filter=vec3(.49,.43,.69);

void sky(){
	float h=clamp(EYEDIR.y,0.,1.);
	float angle=atan(EYEDIR.x,-EYEDIR.z+.00001);
	// Repeat three arcs with a short crossfade, flatten gently at the zenith.
	float s=fract(.47+angle*.47746483);
	float y=clamp(.976-asin(h)*1.24+.062*EYEDIR.x,0.,1.);
	vec3 day=textureLod(mural,vec2(.86*s,y),.3).rgb;
	if(s<.16){
		vec3 other=textureLod(mural,vec2(.86*(s+1.),y),.3).rgb;
		day=mix(other,day,smoothstep(.0,.16,s));
	}
	day=mix(day,vec3(.042,.24,.60),smoothstep(.56,.84,h));
	float cloud=smoothstep(.16,.86,day.r);
	vec3 rose=mix(vec3(1.,.66,.46),vec3(.19,.14,.44),smoothstep(.0,.65,h));
	rose=mix(rose,mix(vec3(.55,.34,.54),vec3(1.,.85,.68),smoothstep(.51,.99,day.r)),cloud*.88);
	vec3 clear=mix(day,rose,evening);
	clear=mix(vec3(.75,.86,.93),clear,smoothstep(-.18,.045,EYEDIR.y));
	float star=length(normalize(vec3(.21,.365,-1.))-EYEDIR);
	clear+=evening*vec3(1.,.92,.65)*(exp(-star*48.)+.96*(1.-smoothstep(.004,.006,star)));
	vec3 fresh=mix(vec3(.752,.908,.997),vec3(.043,.357,.798),smoothstep(-.038,.39,h));
	fresh=mix(fresh,vec3(.029,.136,.451),smoothstep(.37,.97,h));
	fresh=mix(fresh,rose,evening*.72);
	clear=mix(clear,fresh,clearing*smoothstep(-.015,.027,h));
	if(maritime>.0){
		vec3 line=mix(vec3(.819,.939,.997),vec3(.938,.702,.431),evening);
		clear=mix(line,clear,smoothstep(-.016,.168,EYEDIR.y));
		clear+=vec3(1.,.69,.317)*evening*exp(-44.*distance(EYEDIR,normalize(vec3(-.41,.115,-.91))));
	}
	if(stratosphere>.0){
		vec3 night=mix(vec3(.002,.013,.081),vec3(.306,.435,.68),1.-smoothstep(-.73,.09,EYEDIR.y));
		night+=vec3(.78,.715,.697)*exp(-18.*abs(EYEDIR.y+.56));
		vec3 stars=floor(EYEDIR*308.);
		float marker=fract(sin(dot(stars,vec3(17.1,45.71,36.19)))*1730.21);
		float light=smoothstep(.9992,.99999,marker);
		night+=light*vec3(.55,.63,.7)*smoothstep(-.46,.33,EYEDIR.y);
		clear=mix(clear,night,stratosphere);
	}
	if(linear_output){ clear=pow(max(clear,vec3(0.)),vec3(2.2)); }
	COLOR=mix(clear,clear*spell_filter+spell_filter*.035,eclipse);
}
