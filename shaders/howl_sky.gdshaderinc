// The angular sky is evaluated identically for the visible camera and the
// sky radiance pass. The cloud brushwork belongs to the supplied project.
uniform float voyage=0.;
uniform vec3 day_rail=vec3(0.,.24,-.97077);
uniform float sun_factor=1.;
uniform float afterglow=0.;
uniform float midnight=0.;
float stardust(vec2 uv,float t){
	vec2 cell=floor(uv);
	float seed=fract(sin(dot(cell,vec2(42.71,7.31)))*41644.7);
	vec2 pin=fract(uv)-vec2(.23+.53*fract(seed*396.1),.17+.69*fract(seed*211.1));
	float radius=.021+.112*pow(fract(seed*73.71),5.);
	return smoothstep(.935,.985,seed)*(1.-smoothstep(.0,radius+.036,length(pin)))*(.819+.181*cos(t*.93+seed*51.));
}

float trail_ribbon(vec3 d,vec3 normal,float thin,float progress){
	float h=abs(dot(d,normalize(normal)));
	return (1.-smoothstep(thin*.34,thin*1.9,h))*smoothstep(.052,.229,d.y)*
		smoothstep(-.7,.12,progress)*(1.-smoothstep(.37,.96,progress));
}
vec3 late_summer(vec3 v,float phase,vec3 facing,vec3 reference,float cover){
	float h=max(v.y,0.);
	float polar=atan(-v.x,-v.z+.00001);
	float dot_sun=clamp(dot(facing,v),-1.,1.);
	float opposite=pow(clamp(.5-.5*dot_sun,.0,1.),2.);
	float distance_to_sun=length(v-facing);
	float dusk=afterglow;
	float haze=exp(-h*7.);
	float up=smoothstep(.0,.65,h);
	vec3 blue=mix(vec3(.095,.652,1.224),vec3(.008,.106,.683),smoothstep(.018,.53,h));
	blue=mix(blue,vec3(.006,.044,.343),smoothstep(.42,1.,h));
	blue+=vec3(.70,.48,.31)*haze;
	vec3 coral=mix(vec3(.718,.087,.209),vec3(.078,.032,.278),smoothstep(.005,.459,h));
	coral=mix(coral,vec3(.015,.03,.185),smoothstep(.3,.811,h));
	coral+=haze*vec3(1.06,.51,.136)*(1.-opposite);
	vec3 sky=mix(blue,coral,dusk);
	float twilight=smoothstep(.224,.711,h)*(1.-smoothstep(.749,1.,h));
	sky+=vec3(.015,.034,.071)*twilight;
	// Two moving angular frequencies keep distant wisps and nearer cumulus
	// apart. No billboards or substitutes for the landscape / windows.
	float angle=asin(clamp(h,0.,1.));
	float x=.323+polar*.63661977+phase*.00189;
	vec2 tuv=vec2(1.-abs(mod(x,2.)-1.),1.-clamp(angle*1.272+.029,0.,1.));
	vec3 body=textureLod(castle_clouds,tuv,.08).rgb;
	float wash=clamp(body.r-.077*(1.-body.g),0.,1.);
	float opacity=smoothstep(.105,.719,wash)*smoothstep(.0,.089,h)*(1.-smoothstep(.605,.875,h));
	float height_light=clamp(.09+1.08*body.r-.116*body.b,0.,1.);
	float rim=smoothstep(.403,.831,height_light);
	float backsplash=pow(max(0.,dot_sun),8.);
	vec3 soft=mix(vec3(.212,.407,.813),vec3(.08,.047,.222),dusk);
	vec3 lit=mix(vec3(1.92,1.795,1.714),vec3(2.345,.653,.327),dusk);
	vec3 brush=mix(soft,lit,rim)*(.534+.652*body.g);
	brush+=vec3(.417,.271,.194)*pow(max(0.,body.r),5.)*(1.+backsplash*2.);
	brush=mix(brush,brush*vec3(1.045,.92,1.36),dusk*opposite);
	sky=mix(sky,brush,opacity);
	sky+=vec3(.012,.025,.046)*up*reference;
	float fine=trail_ribbon(v,vec3(.273,1.,.383+phase*.00046),.00114,v.x);
	float fine2=trail_ribbon(v,vec3(-.41,1.,-.238+phase*.00034),.00081,-v.z);
	sky+=mix(vec3(.83,.916,1.02),vec3(1.,.529,.32),dusk)*(fine*.44+fine2*.29)*(1.-opacity*.88);
	// Sun and silver lining are co-located with the directional light.
	vec3 radiance=mix(vec3(1.,.803,.566),vec3(1.,.483,.209),dusk);
	float clear_path=1.-.76*opacity*(1.-rim*.55);
	float disc=1.-smoothstep(.012,.015,distance_to_sun);
	float light=disc*14.0+4.62*exp(-distance_to_sun*19.)+1.04*exp(-distance_to_sun*4.81);
	sky+=radiance*sun_factor*(light*clear_path+.22*backsplash);
	float band=smoothstep(-.05,.035,v.y);
	sky=mix(mix(vec3(.534,.816,1.),vec3(.911,.312,.273),dusk),sky,band);
	sky=mix(sky,vec3(.263,.427,.587)*(.587+.427*body.g),cover*.82);
	if(midnight>.0001){
		vec3 moon=mix(vec3(.016,.019,.082),vec3(.119,.208,.393),exp(-3.9*h));
		vec3 stars=vec3(.796,.884,1.34)*stardust(vec2(polar*161.4,angle*171.8),phase);
		stars+=vec3(1.7,1.186,.86)*stardust(vec2(polar*63.,angle*69.6)-21.,phase*.861);
		moon+=stars*smoothstep(.05,.33,h);
		vec3 cloud_moon=mix(vec3(.013,.029,.074),vec3(.187,.296,.563),rim)*(.47+body.g*.59);
		moon=mix(moon,cloud_moon,opacity*.83);
		float radius=distance(v,facing);
		moon+=vec3(.628,.812,1.)*pow(max(dot_sun,.0),20.)*.289;
		moon+=vec3(1.35,1.53,1.84)*(1.-smoothstep(.021,.0226,radius))*(1.-.36*opacity);
		sky=mix(sky,moon*(1.-.623*cover),midnight);
	}
	return sky;
}
