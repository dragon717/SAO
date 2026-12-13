shader_type spatial;
render_mode cull_disabled,skip_vertex_transform;
#include "res://shaders/painted_fibre.gdshaderinc"
uniform sampler2D climate : filter_linear,repeat_enable;
uniform bool use_thaw_network=true;
uniform int layer=0;
uniform float clock=0.;
uniform float phase=0.;
uniform float lift[8];
uniform vec2 touch_uv=vec2(.5,.45);
varying vec3 platelet;
varying vec3 smooth_fibre;
varying float wet_film;
varying vec3 pigment;
varying vec3 comb;
varying vec4 sample_at_root;
varying float leading;
varying float root_seed;

void vertex(){
	vec4 data=INSTANCE_CUSTOM;
	vec4 s=textureLod(climate,data.xy,0.);
	sample_at_root=s;
	root_seed=data.z;
	float h=clamp(VERTEX.z,0.,1.);
	float wet=max(s.y,s.z);
	float frost=s.z;
	float wave=sin(phase*1.7+data.x*11.+data.y*4.8);
	float singe=s.w*smoothstep(.01,.17,data.z);
	vec3 axis=normalize(MODEL_MATRIX[2].xyz);
	vec3 up=normalize(MODEL_MATRIX[1].xyz);
	vec3 right=normalize(MODEL_MATRIX[0].xyz);
	vec3 root=MODEL_MATRIX[3].xyz;
	float u=clamp(data.y*7.,0.,6.9999);
	int j=int(floor(u));
	float near_u=abs(data.x-touch_uv.x);
	float contact=1.-smoothstep(.0,.36,min(near_u,1.-near_u));
	float pressure=mix(lift[j],lift[j+1],fract(u))*(.23+.77*contact);
	float breath=.026*sin(phase*2.5+data.y*1.8);
	float angle=(pressure*.84+breath)*(.79+.24*data.z)*(1.-.83*wet)*(1.-singe*.66);
	float cs=cos(angle),sn=sin(angle);
	vec3 pivot=axis*cs+up*sn;
	vec3 out_normal=normalize(.52*pivot+.852*(up*cs-axis*sn));
	platelet=normalize(mat3(VIEW_MATRIX)*(out_normal+right*(data.w-.5)*.23));
	wet_film=wet;
	float distance_m=length(MODELVIEW_MATRIX[3].xyz);
	vec3 delta;
	if(layer<=1){
		// Only the outer ends converge when wet. Rime arrests motion.
		float bind=1.-(.78*wet)*smoothstep(.09,.97,h);
		float curl=singe*h*h;
		float extent=layer==0?1.-smoothstep(2.85,4.38,distance_m):1.-smoothstep(8.,12.7,distance_m);
		float amp=(1.-smoothstep(.44,.88,frost))*(.05+.065*data.w);
		vec2 fan=VERTEX.xy*bind+vec2(amp*wave+.32*curl,.35*curl)*h;
		float len=VERTEX.z*(1.-.72*singe)*(1.-.16*wet);
		delta=(MODEL_MATRIX[0].xyz*fan.x+MODEL_MATRIX[1].xyz*fan.y+pivot*length(MODEL_MATRIX[2].xyz)*len)*extent;
		delta.y-=wet*h*h*.008*extent;
		delta.y+=.004*h*wave*amp;
		leading=h;
		comb=normalize(mat3(VIEW_MATRIX)*axis);
		// A stable, broad normal shared by a tuft avoids subpixel light flips.
		smooth_fibre=normalize(mat3(VIEW_MATRIX)*normalize(out_normal+right*VERTEX.x*.062));
		NORMAL=smooth_fibre;
		pigment=COLOR.rgb*(.84+.147*data.w)*mix(.79,1.014,h);
		pigment*=1.-.37*wet;
		pigment=mix(pigment,vec3(.064,.038,.027),singe*smoothstep(.25,.95,h));
		pigment=mix(pigment,vec3(.65,.846,.944),frost*h*.57);
	}else{
		// Faceted lenses sit at actual guard hair tips, with a size threshold
		// per bundle. They are not a uniform wash of blue over the animal.
		float amount=step(.003,length(MODEL_MATRIX[2].xyz))*smoothstep(.018+data.z*.39,.28+data.z*.47,frost);
		float radius=(.011+.038*data.w)*amount;
		vec3 tip=pivot*length(MODEL_MATRIX[2].xyz)*(.83-.52*singe);
		delta=tip+vec3(0.,-.008*wet,0.);
		delta+=radius*(right*VERTEX.x+up*VERTEX.y+(axis*.59-vec3(.0,.84,.0))*VERTEX.z);
		leading=amount;
		comb=normalize(mat3(VIEW_MATRIX)*axis);
		NORMAL=normalize(mat3(MODELVIEW_MATRIX)*NORMAL);
		pigment=mix(vec3(.098,.31,.50),vec3(.704,.886,.978),data.w);
	}
	VERTEX=(VIEW_MATRIX*vec4(root+delta,1.)).xyz;
	POSITION=PROJECTION_MATRIX*vec4(VERTEX,1.);
}
void fragment(){
	vec4 s=sample_at_root;
	if(layer<=1) NORMAL=normalize(smooth_fibre);
	if(layer>=2 && leading<.012){discard;}
	ALBEDO=pigment;
	ROUGHNESS=mix(.91,.41,s.y);
	if(layer<=1){
		EMISSION=pigment*vec3(.15,.17,.22)+vec3(.97,.15,.017)*s.x*leading*leading*(.22+root_seed);
	}else{
		EMISSION=pigment*(.27+.48*pow(1.-clamp(abs(dot(NORMAL,VIEW)),0.,1.),2.));
		ROUGHNESS=.16;
	}
}
void light(){
	float nl=dot(NORMAL,LIGHT);
	if(layer<=1){
		float bright=paint_band(nl);
		DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*mix(vec3(.18,.15,.28),vec3(.91,.86,.79),bright)/PI;
		if(LIGHT_IS_DIRECTIONAL){
			vec3 f=fibre_light(normalize(comb),NORMAL,LIGHT,VIEW,sample_at_root.y,use_thaw_network);
			// A wet mammal gets a low-saturation glint, never a hummingbird's
			// saturated throat. Tip motion changes both the normal and highlight.
			float lobe=pow(max(.0,dot(normalize(platelet),normalize(VIEW+LIGHT))),19.);
			vec3 sheen=vec3(f.x*.018+f.y*.011+f.z*.016)*(.49+.51*leading);
			sheen+=vec3(.67,.81,.93)*wet_film*lobe*.28;
			SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*sheen/(1.+max(sheen.g,sheen.b)*2.);
		}
	}else{
		DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(.35+.52*abs(nl))/PI;
		SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*.77*pow(max(0.,dot(NORMAL,normalize(VIEW+LIGHT))),23.);
	}
}
