shader_type sky;
uniform sampler2D mural : filter_linear_mipmap, repeat_disable;
uniform bool linear_output=false;
uniform bool castle_palette=false;
uniform sampler2D castle_clouds : source_color, filter_linear_mipmap, repeat_disable;
uniform float drift=0.;
uniform float rain_cover=0.;
uniform float maritime=0.;
uniform bool floor_one=false;
uniform bool morning_light=false;
uniform bool outer_shell=false;
uniform vec3 floor_ray=vec3(.9332,.328,.1462);
uniform float clearing=0.;
uniform float stratosphere=0.;
uniform float evening=0.;
uniform float eclipse=0.;
uniform vec3 spell_filter=vec3(.49,.43,.69);

#include "res://shaders/howl_sky.gdshaderinc"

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
	if(castle_palette && stratosphere<.001){
		// HowlsCastle sky.ts uses a mirrored horizontal repeat and bottom-up UVs.
		float a=atan(-EYEDIR.x,-EYEDIR.z+.00001);
		float alt=max(0.,asin(clamp(EYEDIR.y,-1.,1.)));
		float x=.5+(a-.89)*.63662+drift*.00165;
		vec2 uv=vec2(1.-abs(mod(x,2.)-1.),1.-(alt*1.56+.017));
		vec3 c=textureLod(castle_clouds,uv,.25).rgb;
		c=mix(c,vec3(.066,.32,.74),smoothstep(.57,.94,alt));
		c=mix(c,vec3(.56,.78,.90),1.-smoothstep(-.06,.035,EYEDIR.y));
		float lit=smoothstep(.39,1.,c.r);
		float low=exp(-alt*4.);
		vec3 warm=mix(vec3(.205,.24,.55),vec3(1.,.55,.32),low);
		vec3 pink=mix(vec3(.99,.49,.50),vec3(1.,.9,.55),low);
		c=mix(c,mix(warm,pink,lit)*(.4+c.g*.74),evening);
		float radius=distance(EYEDIR,normalize(vec3(-.934,.24,-.36)));
		c+=vec3(1.,.81,.45)*evening*(.8*exp(-radius*4.)+.78*(1.-smoothstep(.026,.029,radius)));
		c=mix(c,vec3(.37,.49,.59)*(.6+.5*c.g),rain_cover*.9);
		clear=mix(c,clear,clearing);
	}
	if(voyage>.001 && stratosphere<.001 && maritime<.001){
		clear=mix(clear,late_summer(EYEDIR,drift,day_rail,clear,rain_cover),voyage*(1.-clearing));
	}
	if(floor_one && stratosphere<.001 && maritime<.001){
		// Looking down over distant walls used to stretch the bottom row
		// of the borrowed sky all across the horizon. Fade through humid air.
		vec3 rim_air=mix(vec3(.61,.717,.807),vec3(.84,.531,.357),evening);
		clear=mix(rim_air,clear,smoothstep(-.022,.127,EYEDIR.y));
		// Project the second storey in world space, so moving towards the rim opens the sky.
		float t=max(.01,100.-POSITION.y)/max(.00001,EYEDIR.y);
		vec2 roof=POSITION.xz+EYEDIR.xz*t-vec2(0.,-4466.);
		float radial=length(roof);
		float fade=(1.-smoothstep(4952.,4958.,radial))*smoothstep(.012,.104,h);
		float a=atan(roof.y,roof.x+.00001);
		float rib=1.-smoothstep(.017,.054,abs(fract(a*98.0394+.5)-.5));
		float ring=1.-smoothstep(.012,.033,abs(fract(radial/55.+.5)-.5));
		float bays=(1.-.113*rib-.121*ring)*(1.-smoothstep(108.,620.,t));
		float sun=max(dot(EYEDIR,floor_ray),0.);
		vec3 low=mix(vec3(.619,.722,.852),vec3(.21,.306,.485),bays);
		low+=.188*clear+.063*bays*(1.-.6*ring-.84*rib);
		low=mix(low,vec3(.53,.318,.345)+.12*clear,evening*.77);
		clear=mix(clear,low,fade*(1.-clearing*.77)*.84);
		if(morning_light){
			// Keep the painted clouds and ornament. Deepen the clear sky with altitude.
			float cloud_cover=smoothstep(.32,.83,clear.r);
			vec3 sky_tone=mix(vec3(.61,.79,.98),vec3(.055,.34,.81),smoothstep(.015,.32,h));
			sky_tone=mix(sky_tone,vec3(.02,.115,.38),smoothstep(.32,.87,h));
			vec3 air=mix(sky_tone,vec3(1.19,1.08,.96),cloud_cover);
			float light_path=pow(sun,7.)*exp(-3.*h);
			air+=vec3(1.,.60,.24)*light_path;
			clear=mix(clear,air,.73*(1.-evening)*(1.-clearing)*smoothstep(-.03,.1,h));
		}
		clear+=vec3(1.,.755,.56)*(.19*pow(sun,38.)+1.22*pow(sun,481.));
	}
	if(outer_shell && stratosphere<.001 && maritime<.001){
		float altitude=EYEDIR.y+clamp((POSITION.y-23.)*.00046,-.12,.115);
		float mu=clamp(dot(EYEDIR,normalize(vec3(.7405,.328,-.58494))),.0,1.);
		float dust=pow(1.-clamp(abs(altitude),.0,1.),4.2);
		vec3 base=mix(vec3(.034,.112,.274),vec3(.027,.077,.192),clamp(POSITION.y*.006,.0,1.));
		vec3 morning=mix(vec3(.415,.592,.795),vec3(1.68,1.15,.72),pow(mu,2.8));
		if(morning_light){
			base*=vec3(.61,1.14,1.56);
			morning=mix(vec3(.16,.48,.97),vec3(1.78,.99,.48),pow(mu,4.));
		}
		clear=mix(base,morning,dust);
		clear=mix(clear,vec3(.708,.762,.794),smoothstep(.0,.3,-altitude));
		clear+=vec3(1.,.774,.421)*(.136*pow(mu,5.)+.66*pow(mu,64.)+2.12*pow(mu,256.)+58.*pow(mu,57333.));
		clear=mix(clear,clear*vec3(.71,.398,.411),evening*.74);
	}
	COLOR=mix(clear,clear*spell_filter+spell_filter*.035,eclipse);
}
