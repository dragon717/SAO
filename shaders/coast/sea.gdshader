shader_type spatial;
render_mode cull_disabled, unshaded, shadows_disabled, fog_disabled, depth_draw_never;
uniform sampler2D sky_map : filter_linear_mipmap, repeat_disable;
uniform sampler2D foam : filter_linear_mipmap, repeat_enable;
uniform sampler2D spans : filter_nearest, repeat_disable;
uniform sampler2D bathymetry : filter_linear,repeat_disable;
uniform vec2 chart_start;
uniform vec2 chart_size;
uniform float clock;
uniform float breeze=.74;
uniform float sunset=0.;
uniform float train_at;
uniform float extent;
uniform vec4 impact;
varying vec3 sea;
varying vec2 tilt;
varying float shock;
vec3 wave(vec2 p, vec2 v,float k,float a,float t){
	float phase=dot(p,v)*k+sqrt(k*9.81)*clock+t;
	float slope=-a*k*sin(phase);
	return vec3(slope*v.x,a*cos(phase),slope*v.y);
}
void vertex() {
	vec2 p=(MODEL_MATRIX*vec4(VERTEX,1.)).xz;
	vec3 w=wave(p,vec2(.8,-.6),.49,.108,.5)
		+wave(p,vec2(.17,.985),1.44,.063,1.27)
		+wave(p,vec2(-.91,.416),2.92,.039,2.17);
	vec2 delta=p-impact.xy;
	float f=length(delta)-impact.z*4.;
	shock=impact.w*exp(-.68*f*f)*sin(f*3.91);
	VERTEX.y+=breeze*w.y+shock;
	tilt=breeze*w.xz+.61*shock*normalize(delta+.001);
	sea=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
vec3 sky(vec3 r) {
	vec2 coord=vec2(fract(.45+atan(r.x,-r.z+.0001)*.36),clamp(.97-asin(clamp(r.y,.0,.9))*1.36,.0,.98));
	vec3 sky_colour=textureLod(sky_map,coord,1.).rgb;
	vec3 peach=mix(vec3(1.,.51,.164),vec3(.26,.197,.386),smoothstep(.0,.73,r.y));
	return mix(sky_colour,peach,sunset*.88);
}
void fragment(){
	vec3 to_eye=normalize(INV_VIEW_MATRIX[3].xyz-sea);
	vec2 p=sea.xz;
	float dist=distance(sea,INV_VIEW_MATRIX[3].xyz);
	vec2 uv=p*.033;
	float t=clock*.041*breeze;
	vec2 fold=vec2(texture(foam,uv*vec2(1.,2.98)+vec2(.49,-.83)*t).r,
		texture(foam,uv.yx*vec2(2.19,1.53)+vec2(.31,1.22)*t).r)-.5;
	float lace=texture(foam,uv*vec2(2.76,8.2)+t*1.76+.054*fold).r;
	vec2 detail=fold*.343+(lace-.53)*.073;
	vec2 gradient=tilt*.43+detail*mix(1.,.24,smoothstep(12.,124.,dist));
	vec3 n=normalize(vec3(gradient.x,1.,gradient.y));
	vec3 reflected=reflect(-to_eye,n);
	float nv=clamp(dot(n,to_eye),.0,1.);
	float reef=texture(foam,uv*.42+fold*.12).r;
	float bight=smoothstep(.32,.764,reef+.22*(1.-smoothstep(18.,49.,length(p-vec2(-6.,-2.)))));
	// Physical bed clearance in metres. Stable under MSAA, stereo and
	// glass compositing, even where the depth buffer contains only sky.
	vec2 bed=(p+vec2(42.,35.)) / vec2(62.4,87.6);
	float behind=24.;
	if(all(greaterThanEqual(bed,vec2(0.))) && all(lessThan(bed,vec2(1.)))){
		float height=textureLod(bathymetry,(bed*vec2(104.,146.)+.5)/vec2(105.,147.),0.).r;
		behind=clamp((sea.y-height)/max(.21,nv),0.,24.);
		float offshore=smoothstep(.81,1.,length((p-vec2(-11.,9.))/vec2(26.,38.)));
		behind+=offshore*10.;
	}
	float shore=(1.-smoothstep(.12,1.97,behind));
	vec3 teal=mix(vec3(.006,.099,.259),vec3(.002,.367,.544),bight);
	teal=mix(teal,vec3(.014,.712,.661),max(.63*shore,bight*bight*.72));
	float caustic=1.-smoothstep(.004,.054,abs(.482-reef+.052*lace+fold.g*.25));
	teal+=vec3(.071,.242,.149)*(caustic*caustic*.63*bight+fold.y*.72);
	float f=.034+.81*pow(1.-nv,3.9);
	vec3 c=mix(teal,sky(reflected)*vec3(.731,.86,.973),min(.91,f+.11));
	c=mix(c,c*vec3(.9,.46,.55)+vec3(.104,.017,.027),sunset*.76);
	vec4 cell=textureLod(spans,(p-chart_start)/chart_size,0.);
	vec2 local=p-cell.rg;
	float pier=length(local*vec2(.74,1.))-.99;
	float white=(1.-smoothstep(.019,.385,abs(pier+.32*fold.x+.145*sin(3.*clock+p.x))))*.92;
	white+=(1.-smoothstep(.018,.083,abs(pier-.59-.29*fold.y-.18*sin(clock*2.1+p.y))))*smoothstep(.39,.61,lace);
	white+=.76*(1.-smoothstep(.02,.642,abs(behind-.37)))*smoothstep(.25,.69,lace);
	float wake=abs(cell.a-train_at);
	wake=1.-smoothstep(10.,16.,min(wake,abs(extent-wake)));
	// Stretch reflections of the deck and two cars along the same perturbed ray.
	vec2 reach=reflected.xz/max(.075,reflected.y);
	vec4 mirrored=textureLod(spans,(p+reach*4.29-chart_start)/chart_size,0.);
	float bridge=1.-smoothstep(2.23,3.79,mirrored.b+fold.x*2.);
	float post=1.-smoothstep(.2,1.8,length(local+reach*clamp(-dot(local,reach)/max(.00001,dot(reach,reach)),0.,3.4)));
	c*=1.-.23*(1.-smoothstep(1.65,4.11,cell.b+fold.x*1.6));
	c=mix(c,vec3(.028,.116,.173)+vec3(.031,.135,.191)*wake,bridge*min(.86,f+.32));
	c=mix(c,vec3(.325,.427,.412),post*.49);
	vec3 sun=normalize(mix(vec3(-.46,.34,-.79),vec3(-.41,.12,-.91),sunset));
	float point=clamp(dot(sun,reflected),0.,1.);
	c+=mix(vec3(1.,1.,.862),vec3(1.,.456,.087),sunset)*(2.2*pow(point,602.)+.29*pow(point,55.));
	float fleck=smoothstep(.682,.795,lace+fold.x*.139)*(.29+.28*bight);
	c+=vec3(.741,.873,.96)*(fleck*.73+.4*abs(shock));
	c=mix(c,vec3(.803,.984,.98),clamp(white*.97+.046*abs(shock),0.,1.));
	c=mix(c,mix(vec3(.42,.71,.88),vec3(.851,.386,.139),sunset),smoothstep(84.,326.,dist)*.88);
	ALBEDO=c;
	ALPHA=mix(.56,.983,smoothstep(.04,4.15,behind))*(.73+.27*smoothstep(.0,.128,behind));
}
