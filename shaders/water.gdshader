shader_type spatial;
#include "res://shaders/howl_weather.gdshaderinc"
render_mode cull_disabled, specular_disabled;
#include "res://shaders/stream_light.gdshaderinc"
uniform sampler2D field : filter_nearest, repeat_disable;
uniform sampler2D bank_contact : filter_linear_mipmap, repeat_disable;
uniform sampler2D heights : filter_linear, repeat_disable;
uniform float evening=0.;
varying vec3 wp;
varying vec2 slope;
varying float swell;
varying float wake;

void vertex(){
	wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
	vec2 dx=vec2(1./33.,0.),dz=vec2(0.,1./641.);
	wake=textureLod(heights,UV,0.).r;
	vec2 wave_slope=vec2(textureLod(heights,UV+dx,0.).r-textureLod(heights,UV-dx,0.).r,
		textureLod(heights,UV+dz,0.).r-textureLod(heights,UV-dz,0.).r)*2.5;
	float a=dot(wp.xz,vec2(1.9,4.7))-world_time*2.37;
	float b=dot(wp.xz,vec2(-3.8,6.1))-world_time*1.79;
	float c=dot(wp.xz,vec2(4.3,1.05))+world_time*1.53;
	swell=.011*sin(a)+.008*sin(b)+.005*sin(c);
	slope=wave_slope+.011*cos(a)*vec2(1.9,4.7)+.008*cos(b)*vec2(-3.8,6.1)+.005*cos(c)*vec2(4.3,1.05);
	float movement=smoothstep(0.,.31,UV2.y)*(1.-textureLod(field,(wp.xz+64.)/128.,0.).g);
	VERTEX.y+=(swell+wake)*movement;
}
void fragment(){
	vec2 p=wp.xz;
	float ice=texture(field,(p+64.)/128.).g;
	float d=max(0.,UV2.x+wake+swell);
	vec2 rock=texture(bank_contact,vec2((p.x-5.)/16.,(p.y+64.)/128.)).rg;
	float a=dot(p,vec2(1.42,12.9))+sin(p.x*4.7+world_time*.87)-world_time*2.3;
	a+=.6*sin(p.y*8.+p.x*3.2-world_time*1.6)+.24*sin(p.x*11.9-world_time);
	float b=dot(p,vec2(-3.7,8.1))-world_time*2.07;
	vec2 sl=slope+.017*vec2(cos(a*.63)+sin(b),cos(a)+cos(b));
	vec3 n=normalize(vec3(-sl.x,1.,-sl.y));
	NORMAL=normalize((VIEW_MATRIX*vec4(mix(n,vec3(0.,1.,0.),ice),0.)).xyz);
	float f=pow(1.-clamp(dot(NORMAL,VIEW),0.,1.),3.);
	vec3 shallow=vec3(.46,.75,.34);
	vec3 mid=vec3(.026,.51,.46);
	vec3 deep=vec3(.006,.168,.232);
	vec3 water=mix(mix(shallow,mid,smoothstep(.02,.34,d)),deep,smoothstep(.28,.93,d));
	float lace=light_lace(p);
	water+=vec3(.11,.24,.19)*lace*(1.-smoothstep(.31,.95,d));
	vec3 sky=mix(vec3(.37,.77,.96),vec3(.93,.57,.55),evening);
	water=mix(water,sky,(.058+.57*f)*(.85+.15*sin(a)));
	water*=1.-rock.r*.35;
	// Short discontinuous strokes on the lee of wavelets and on moving fronts.
	float flicker=.5+.5*sin(p.x*4.1+sin(p.y*3.9)+world_time*.88);
	float gate=smoothstep(.62,.92,cos(b)*.57+flicker*.57);
	float fw=max(.045,fwidth(a));
	float stroke=(1.-smoothstep(.03,.18+fw*.57,abs(sin(a))))*gate*(1.-smoothstep(.22,.94,fw));
	float swell_line=(1.-smoothstep(.0008,.0041,abs(swell-.013)))*smoothstep(.52,.87,flicker);
	float crest=smoothstep(.005,.021,wake)*(.44+.56*flicker)+smoothstep(.113,.23,length(slope));
	float strand=.115+.042*sin(4.*p.y+world_time*1.5)+.045*sin(p.y*2.1-world_time);
	strand+=.024*sin(p.y*9.-world_time*1.9)+.081*rock.g;
	float wash=(1.-smoothstep(.009,.034,abs(UV2.y-strand)))*(.45+.29*sin(b*.35)+.25*lace);
	float lip=(1.-smoothstep(.03,.18,abs(rock.g-.34)))*(.5+.25*sin(a)+.25*sin(b));
	float froth=clamp(wash+.66*stroke+.34*swell_line+.95*crest+.43*lip,0.,1.);
	float mist=(1.-smoothstep(.02,.47,UV2.y))*(.61+.26*sin(p.y*2.7+world_time*.35));
	vec3 frost=mix(vec3(.39,.7,.86),vec3(.92,1.,1.),smoothstep(.39,.74,lace));
	ALBEDO=mix(mix(water,vec3(.74,.95,.94),froth),frost,ice);
	ROUGHNESS=mix(.22,.36,ice);
	EMISSION=(vec3(.62,.86,.98)*froth*.34+mist*vec3(.12,.18,.16)+sky*(.022+.21*f+.064*evening))*(1.-ice);
	if(voyage_light.w>=0.){
		vec3 incident=normalize(mat3(INV_VIEW_MATRIX)*(-VIEW));
		vec3 mirror=reflect(incident,n);
		float glint=max(.0,dot(mirror,voyage_light.xyz));
		float salt=clamp(.38+.8*stroke+2.4*abs(swell),.0,1.);
		vec3 spectrum=mix(vec3(.031,.297,.407),vec3(.347,.14,.341),voyage_weather.y);
		vec3 dazzle=mix(vec3(2.61,2.47,1.99),vec3(2.841,1.246,.48),voyage_weather.y);
		EMISSION+=(1.-ice)*(.563*spectrum+dazzle*voyage_light.w*(.44*pow(glint,34.)+5.*pow(glint,518.))*salt);
	}
	float veil=.22+.48*smoothstep(.01,.98,d)+.28*f+.16*mist;
	ALPHA=mix(clamp(veil+.77*froth,.19,.97),.995,ice);
}
