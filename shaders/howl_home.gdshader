shader_type spatial;
render_mode cull_disabled, ambient_light_disabled;
uniform sampler2D incoming : filter_linear,repeat_disable;
uniform sampler2DArray surfaces : source_color,filter_linear_mipmap_anisotropic,repeat_enable;
uniform bool carriage=false;
instance uniform float paper_id=0.;
uniform mat4 to_room;
varying vec3 cabin_pos;
uniform float in_shaft=0.;
uniform float bedside=1.;
uniform float flow=0.;
uniform vec3 skylight=vec3(.94,.90,.80);
uniform float lamps=1.;
uniform float flame=.82;
uniform float evening=0.;
uniform float seconds=0.;
varying vec3 dye;
varying vec3 p;
varying float family;
varying vec4 irradiance;
float hash(vec2 p0){
	vec3 q=fract(vec3(p0.xyx)*vec3(.1093,.1099,.1397));
	q+=dot(q,q.zxy+33.33);
	return fract((q.x+q.y)*q.z);
}
float noise2(vec2 xy){
	vec2 f=fract(xy),i=floor(xy);f=f*f*(3.-2.*f);
	return mix(mix(hash(i),hash(i+vec2(1.,0.)),f.x),mix(hash(i+vec2(0.,1.)),hash(i+1.),f.x),f.y);
}
float band(float x,float a,float w){
	float aa=max(.0005,min(.04,fwidth(x)));
	return 1.-smoothstep(w-aa,w+aa,abs(x-a));
}
float motif(vec2 d,float petals){
	float theta=atan(d.y,d.x+.00001);
	float petal=.285+.076*cos(theta*petals);
	return 1.-smoothstep(petal-.017,petal+.017,length(d));
}
vec3 carpet(vec2 st,bool round_border){
	vec2 q=st*2.-1.;
	float side=max(abs(q.x),abs(q.y));
	float angle=atan(q.y,q.x+.00001);
	float dist=round_border?length(q):side;
	float around=round_border?angle/TAU:abs(q.x)>abs(q.y)?q.y*.22:q.x*.22;
	vec3 wine=vec3(.315,.044,.035),cream=vec3(.82,.489,.202),ink=vec3(.029,.091,.091);
	vec3 c=wine;
	float phase=abs(fract(around*36.)-.5);
	c=mix(c,ink,band(dist,.783,.08));
	c=mix(c,cream,band(dist,.783,.046*(1.-smoothstep(.02,.405,phase))));
	c=mix(c,cream,band(dist,.647,.011)+band(dist,.895,.018)+band(dist,.975,.011));
	c=mix(c,ink,band(dist,.943,.017));
	if(round_border){
		c=mix(c,cream,band(dist,.548+.052*cos(18.*angle),.018)+band(dist,.19,.022));
		c=mix(c,ink,band(dist,.332,.084));
		c=mix(c,cream,motif(q*1.51,10.)*.76);
		c=mix(c,ink,motif(q*2.2,10.));
		c=mix(c,cream,motif(q*3.46,7.));
	}else{
		vec2 cell=fract(q*4.5)-.5;
		float cross0=band(cell.x,0.,.024)*band(cell.y,0.,.137)+band(cell.y,0.,.024)*band(cell.x,0.,.137);
		c=mix(c,cream,min(1.,cross0)*.78*(1.-smoothstep(.61,.68,dist)));
	}
	return c;
}
#include "res://shaders/howl_reflection.gdshaderinc"
#include "res://shaders/howl_linen.gdshaderinc"
uniform sampler2D resting_delta : filter_linear,repeat_disable;
instance uniform float cloth_row=-1.;
void vertex(){
	if (cloth_row>=0.){
		vec2 px=clamp(UV,vec2(0.),vec2(1.))*vec2(8.,24.)+vec2(.5,cloth_row+.5);
		vec2 size=vec2(textureSize(resting_delta,0));
		VERTEX+=textureLod(resting_delta,px/size,0.).xyz;
		vec3 bend=textureLod(resting_delta,(px+vec2(9.,0.))/size,0.).xyz;
		vec3 expected=cloth_row<.5?vec3(0.,.4,1.):(cloth_row<25.?vec3(.8,.6,0.):vec3(0.,1.,sign(UV.y-.5)));
		NORMAL=normalize(NORMAL+bend*(dot(NORMAL,expected)<0.?-1.:1.));
	}else{
		displace_cloth(VERTEX,NORMAL);
	}
	dye=COLOR.rgb;
	family=floor(COLOR.a*96.);
	irradiance=CUSTOM0;
	p=VERTEX;
	cabin_pos=(to_room*MODEL_MATRIX*vec4(p,1.)).xyz;
}
void fragment(){
	vec2 st=UV;
	int k=int(floor(family+.5));
	vec3 c=dye;
	vec3 glow=vec3(0.);
	float rough=.69;
	float metal=0.;
	float small=exp(-max(length(dFdx(st)),length(dFdy(st)))*55.);
	float grain=noise2(st*vec2(17.,11.));
	float velvet=0.;
	if(k>=32){
		vec2 sample_uv=st;
		if(k==48 || k==50 || k==46)sample_uv.y=1.-sample_uv.y;
		float pigment_layer=float(k-32+9);
		if(k==46 && paper_id>1.5) {
			if(mod(paper_id,2.)<.5)sample_uv.x=1.-sample_uv.x;
			if(paper_id==3.)pigment_layer=27.;
			if(paper_id==5.)pigment_layer=22.;
			c*=mix(vec3(.99,.941,.825),vec3(.944,.97,1.),fract(paper_id*.685));
		}
		c*=texture(surfaces,vec3(sample_uv,pigment_layer)).rgb;
		rough=.89;
		if(k<=40){
			velvet=.147;
			c*=.94+.08*grain;
			if(k==32||k==33||k==39)c*=.82;
		}else if(k<=43){
			rough=.26;
		}else if(k==44){
			c*=.8+.26*grain+.09*sin(st.y*69.+grain*3.);
			rough=.49;
		}else if(k==49){
			float sun=step(4.,p.y)*step(p.y,5.27)*step(1.94,p.x)*step(p.x,2.86)*step(.215,p.z);
			glow=c*mix(1.,bedside,sun)*1.91;
			rough=.36;
		}
	}else if(k==1){
		vec2 v=st*vec2(1.35,12.);
		float swirl=noise2(v*.72);
		float grit=noise2(v*vec2(4.,5.)+swirl*2.);
		float stripe=sin(v.y*21.+sin(v.x*2.7)+swirl*26.+grit*1.8);
		c*=.69+.33*swirl+.22*grit+small*(.071*stripe-.031);
		vec2 timber=st*vec2(.57,1.04);
		timber.y+=.009*sin(timber.x*5.5+v.y);
		vec3 varnish=texture(surfaces,vec3(timber,0.)).rgb;
		c*=mix(vec3(1.),varnish/vec3(.343,.216,.109),.69);
		c*=texture(surfaces,vec3(st*vec2(.64,.81),8.)).rgb*1.32;
		rough=.54+.26*grit;
	}else if(k==2){
		float blot=noise2(st*1.7);
		float daub=noise2(st*5.+grain*.21);
		c*=vec3(.76+.29*blot+.19*daub+.069*grain);
		vec3 lime=texture(surfaces,vec3(st*.80,2.)).rgb;
		c*=mix(vec3(1.),lime/vec3(.681,.611,.370),.73);
		rough=.92;
	}else if(k==3 || k==4){
		float edge=noise2(st*vec2(58.,11.));
		vec3 patina=texture(surfaces,vec3(st*.91,7.)).rgb;
		c*=(.89+.23*grain+.14*edge)*patina;
		c=mix(c,vec3(.071,.154,.112),.156*smoothstep(.50,.78,grain)*smoothstep(.27,.81,edge));
		metal=k==3?.54:.46;
		rough=(k==3?.289:.43)+.1*edge;
		glow+=c*(.068+.06*grain);
	}else if(k==5 || k==16){
		rough=k==5?.22:.13;
		c*=.96+.07*grain;
		if(k==16){
			vec2 impact=p.xz-vec2(-4.182,-3.842);
			float dist=length(impact);
			float splash=flow*(1.-smoothstep(.07,.81,dist));
			float spread=0.;
			for(int j=0;j<5;j++){
				float a=float(j)*2.394;
				vec2 d=impact+vec2(cos(a),sin(a))*(.053+float(j)*.023);
				float front=length(d);
				float ripple=sin(front*(68.+float(j)*3.)-seconds*(8.6+float(j)*.74)+grain*1.44);
				spread+=ripple*(1.-smoothstep(.0,.634,front));
			}
			float waves=spread*.49+sin(dist*69.-seconds*10.3+grain*1.5)*.217;
			c*=.81+.11*sin(seconds*2.6+st.y*27.+sin(st.x*39.))+.21*splash*waves;
			glow+=vec3(.88,.913,.808)*(.149*smoothstep(.531,1.27,waves)*splash+.048);
			c+=splash*(1.-smoothstep(.092,.272,dist))*.67;
		}
	}else if(k==6 || k==7 || k==8 || k==9 || k==12 || k==14 || k==15 || k==18){
		if(k==7||k==18)c=carpet(st,k==7);
		if(k==8){
			vec2 q=st*vec2(5.,6.);
			q.x+=floor(q.y)*.5;
			vec2 d=fract(q)-.5;
			float twirl=sin(6.28*d.y);
			float vine=band(d.x,.19*twirl,.018)*.87;
			c=mix(c,vec3(.194,.228,.085),vine);
			c=mix(c,vec3(.171,.304,.099),motif((d-vec2(.2,.24))*2.7,2.));
			c=mix(c,vec3(.543,.075,.064),motif(d*1.63,6.));
			c=mix(c,vec3(.904,.57,.183),motif(d*4.53,5.));
		}
		if(k==9)c=mix(c,vec3(.478,.047,.059),step(.51,fract(st.x*9.)));
		if(k==12)c*=.9+.12*sin(132.*length(st-.5)*TAU)+.048*grain;
		if(k==15){
			float r=abs(st.x-.5);
			c=mix(c,vec3(.075,.188,.19),band(r,.371,.016)+band(r,.412,.005));
			c=mix(c,vec3(.425,.11,.074),band(r,.327,.008)+band(r,.455,.009));
		}
		float weave=sin(st.x*588.+grain*1.5)+sin(st.y*564.);
		c*=.92+.117*grain+.048*small*weave;
		rough=.95;
		velvet=k==14?.32:.15;
	}else if(k==10){
		float nightlight=step(4.,p.y)*step(p.y,5.27)*step(1.94,p.x)*step(p.x,2.86)*step(.215,p.z);
		glow=c*(1.19+.72*flame)*mix(1.,bedside,nightlight);
	}else if(k==11){
		vec2 seam=abs(fract(st*vec2(5.,5.))-.5);
		c*=.87+.19*grain;
		c=mix(c,vec3(.32,.25,.18),smoothstep(.465,.502,max(seam.x,seam.y)));
		rough=.28;
	}else if(k==19){
		vec3 stone=texture(surfaces,vec3(st,1.)).rgb;
		c*=stone*1.73*(.91+.22*noise2(st*6.));
		c*=1.-.39*smoothstep(.69,1.63,p.y)*(1.-smoothstep(.15,.95,abs(p.x-.44)));
		rough=.96;
	}else if(k==20){
		vec4 ash=texture(surfaces,vec3(st,3.));
		if(ash.a<.38)discard;
		c*=ash.rgb*3.5;
		rough=.97;
	}else if(k==21){
		c*=texture(surfaces,vec3(st,4.)).rgb;
		glow=texture(surfaces,vec3(st,5.)).rgb*vec3(2.05,.56,.14)*flame;
		rough=.96;
	}else if(k==22){
		c*=texture(surfaces,vec3(st,6.)).rgb*1.5;
		rough=.99;
	}else if(k==23){
		glow=vec3(.172,.015,.003)*flame;
	}else if(k==24){
		float toasted=noise2(st*7.+grain*.127);
		float crust=noise2(st*vec2(162.,136.));
		c*=.77+.29*toasted+.196*grain+.123*crust;
		c*=1.-.26*smoothstep(.65,.87,crust);
		rough=.97;
	}else if(k==28){
		c*=.86+.124*grain;
		rough=.47;
	}else if(k==26||k==27){
		float crumb=noise2(st*vec2(39.,33.));
		float pore=smoothstep(.6,.88,noise2(st*vec2(26.,53.)+.36*crumb));
		c*=k==26?(.977+.13*grain-.28*pore):(.914+.102*grain-.104*pore);
		rough=k==26?.914:.63;
		glow=c*vec3(.053,.041,.017);
	}else if(k==25){
		vec2 sc=(p.zy-vec2(-3.88,5.284));
		float wet=flow*(.45+.55*noise2(sc*7.+grain*.25));
		c=mix(c*vec3(.63,.71,.74),vec3(.721,.861,.801),wet);
		glow+=vec3(.04,.06,.088)+.041*smoothstep(.67,.91,sin((sc.x-sc.y*.29)*12.));
		rough=.13+wet*.47;
	}else if(k==13){
		c*=.87+.21*grain;
		rough=.59;
	}
	// Glaze in the shadow family before adding the little practical lights.
	// The bake stores indirect transport, not camera-space colour.
	float albedo_y=dot(c,vec3(.272,.66,.068));
	c=mix(vec3(albedo_y),c,.826);
	float upstairs=smoothstep(3.19,3.624,cabin_pos.y);
	float alcove=(1.-smoothstep(-3.51,-.74,cabin_pos.x))*smoothstep(-5.78,-3.73,cabin_pos.z);
	float hatch=smoothstep(-.65,.61,cabin_pos.z);
	float facing=clamp(abs(dot(NORMAL,VIEW)),0.,1.);
	float fold=pow(1.-facing,3.);
	vec4 lightmap=UV2.x<0.?irradiance:texture(incoming,UV2);
	lightmap*=lightmap;
	if(carriage){
		float warm=mix(.036,.154,in_shaft);
		float cabin=mix(.141,.035,in_shaft);
		lightmap=vec4(.774,cabin,warm,0.);
	}
	float ao=max(.084,lightmap.r);
	vec3 indirect=vec3(.091,.107,.169)*ao;
	indirect+=skylight*lightmap.g*2.929;
	float bedZone=step(3.43,p.y)*step(0.,p.z)*step(-1.99,p.x);
	indirect+=vec3(1.,.636,.337)*lightmap.b*1.436*lamps*mix(1.,.14+.86*bedside,bedZone);
	indirect+=vec3(1.,.285,.069)*lightmap.a*3.252*flame;
	indirect*=mix(vec3(1.),vec3(.85,.72,.76),evening);
	if(k==3||k==4){
		vec3 ray=reflect(-normalize(mat3(INV_VIEW_MATRIX)*VIEW),normalize(mat3(INV_VIEW_MATRIX)*NORMAL));
		indirect*=.76;
		indirect+=vec3(.93,.79,.58)*(.09+.14*fold+.26*pow(max(0.,1.-abs(ray.y-.19)),9.))*ao;
	}
	if(!carriage && (k==3||k==4||k==5||k==16||k==25||k==41||k==42||k==43||k==1)){
		vec3 ray=reflect(-normalize(mat3(INV_VIEW_MATRIX)*VIEW),normalize(mat3(INV_VIEW_MATRIX)*NORMAL));
		vec3 eye_ray=normalize(mat3(to_room)*ray);
		float pane=reflected_openings(cabin_pos,eye_ray,rough);
		float finish=k==1?.014:((k==3||k==4)?.259:(k==16?.356:.113));
		vec3 reflected=mix(vec3(.759,.887,1.073),vec3(1.023,.679,.491),evening);
		glow+=reflected*finish*pane*(.395+fold*1.63)*(.12+.88*ao);
	}
	float gain=carriage?.979:mix(.918+.369*alcove+.163*hatch,.643,upstairs);
	if (cloth_row>=0.){
		vec2 thread=st*vec2(186.,319.);
		vec2 weave=sin(TAU*thread)*exp(-3.*fwidth(thread));
		c*=.962+.038*grain+.045*(weave.x+weave.y);
		if(cloth_row<.5)c*=mix(vec3(.59,.66,.65),vec3(1.),smoothstep(4.065,4.13,cabin_pos.y));
		rough=.93;
		velvet=.21;
	}
	c*=vec3(.964,.991,1.035)*gain;
	ALBEDO=c*(.334+.666*ao);
	indirect*=.47+.53*ao;
	AO=ao;
	ROUGHNESS=rough;
	METALLIC=metal;
	SPECULAR=.36;
	BACKLIGHT=c*(k==13?.15:.0);
	vec3 lift_dark=vec3(.0061,.0073,.0141)*(.762+.238*ao);
	EMISSION=lift_dark+glow*.84+c*(indirect+velvet*fold*.29*ao);
}
void light(){
	float nl=max(0.,dot(NORMAL,LIGHT));
	float h=max(0.,dot(normalize(VIEW+LIGHT),NORMAL));
	float edge=pow(1.-clamp(dot(NORMAL,VIEW),0.,1.),4.);
	float lambert=mix(nl,.8*smoothstep(.07,.32,nl)+.2*nl,.24);
	float gloss=clamp(1.-ROUGHNESS,.0,1.);
	float highlight=pow(h,mix(295.,9.,ROUGHNESS))*(.018+.56*gloss*gloss+edge*.045);
	float glint=pow(h,347.)*smoothstep(.53,.84,gloss)*1.24;
	highlight+=glint;
	DIFFUSE_LIGHT+=ATTENUATION*LIGHT_COLOR*lambert*(LIGHT_IS_DIRECTIONAL?1.811:.425)/PI;
	SPECULAR_LIGHT+=ATTENUATION*LIGHT_COLOR*highlight*nl;
}
