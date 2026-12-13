shader_type spatial;
render_mode specular_disabled;
#include "res://shaders/skin_weights.gdshaderinc"
#include "res://shaders/forelock_weights.gdshaderinc"
uniform bool use_thaw_network=true;
uniform int paint_style=0;
instance uniform float tension : instance_index(0) = 0.;
instance uniform vec3 head_side : instance_index(1) = vec3(1.,0.,0.);
instance uniform vec3 head_axis : instance_index(2) = vec3(0.,0.,1.);
uniform vec4 skin : source_color = vec4(.91,.74,.63,1.);
uniform sampler2D shadow_field : filter_linear, repeat_disable;
uniform sampler2D hair_field : filter_linear_mipmap,repeat_disable;
varying vec4 coefficients;
varying vec3 face_right;
varying vec3 face_forward;
varying vec3 face_up;
void vertex(){
	face_right=normalize((MODELVIEW_MATRIX*vec4(head_side,0.)).xyz);
	face_forward=normalize((MODELVIEW_MATRIX*vec4(head_axis,0.)).xyz);
	face_up=normalize(cross(face_forward,face_right));
}
float gaussian(vec2 p) {
	return exp(-dot(p,p));
}
void fragment(){
	// Evaluate the actual orbital, nasal and mental planes in the animated
	// head frame. The broad skylight still reveals form behind a steep fringe.
	vec3 n=vec3(dot(NORMAL,face_right),dot(NORMAL,face_up),dot(NORMAL,face_forward));
	vec2 xy=vec2(UV.x-.5,UV.y);
	vec2 uv=vec2(abs(xy.x),xy.y);
	float front=smoothstep(-.17,.12,n.z);
	float cheek=gaussian((uv-vec2(.252,.351))*vec2(8.,16.));
	float bridge=gaussian((uv-vec2(.0,.345))*vec2(18.,13.));
	float brow=gaussian((uv-vec2(.182,.494))*vec2(7.,28.));
	float socket=gaussian((uv-vec2(.18,.439))*vec2(8.,19.));
	float jaw=smoothstep(.023,.206,UV.y);
	vec3 pigment=skin.rgb*mix(vec3(1.),vec3(1.,.698,.711),cheek*.337);
	pigment*=mix(vec3(.949,.865,.826),vec3(1.),jaw);
	coefficients=texture(hair_field,UV);
	// Indirect occlusion comes from the whole groom. Direct visibility
	// below uses the current light, in the posed head frame.
	float fringe=(1.-smoothstep(.22,.98,coefficients.x))*smoothstep(.234,.524,xy.y);
	float depth_band=1.-smoothstep(.18,.97,coefficients.x);
	float valley=socket*.86+brow*(.89-.66*n.y);
	float ridge=(1.-smoothstep(-.44,.164,n.y-.43*n.x))*.55;
	float alar=1.-smoothstep(-.51,-.18,n.y);
	float turn=1.-smoothstep(.18,.97,n.z);
	vec3 bed=mix(vec3(1.),vec3(.675,.407,.345),
		clamp(front*(.56*fringe+.321*valley+bridge*(ridge*.57+.265*alar)),0.,.92));
	bed*=mix(vec3(1.),vec3(.82,.706,.728),turn*.54);
	pigment*=bed;
	float glint=gaussian((xy-vec2(-.0032,.321))*vec2(64.,79.))*smoothstep(.46,.914,n.z);
	pigment+=glint*vec3(.094,.087,.069);
	float chin=gaussian((uv-vec2(.0,.165))*vec2(15.,81.));
	pigment*=1.-.058*chin;
	float silhouette=abs(dot(NORMAL,VIEW));
	float aa=min(.05,fwidth(silhouette)*.57);
	float contour=1.-smoothstep(.041-aa,.091+aa,silhouette);
	pigment=mix(pigment,pigment*vec3(.18,.116,.16),contour*.7);
	ALBEDO=pigment;
	ROUGHNESS=.89;
	vec3 fill=paint_style==0?vec3(.646,.559,.521):(paint_style==1?vec3(.398,.298,.376):vec3(.31,.259,.233));
	EMISSION=ALBEDO*fill*(1.-.163*depth_band);
}
void light(){
	float side=dot(LIGHT,face_right);
	float angle=acos(clamp(dot(LIGHT,face_forward),-1.,1.))/PI;
	float threshold=texture(shadow_field,vec2(side<0.?1.-UV.x:UV.x,UV.y)).r;
	float lit=smoothstep(angle-.055,angle+.055,threshold);
	float uncovered=1.;
	float facing=dot(LIGHT,face_forward);
	if(use_thaw_network && LIGHT_IS_DIRECTIONAL && facing>-.14){
		vec3 local_light=normalize(vec3(side,dot(LIGHT,face_up),max(.001,facing))+vec3(.000001));
		float clear=forelock_clear(coefficients,local_light);
		float warm=paint_style==0?mix(clear,smoothstep(.29,.77,clear),.5):clear;
		uncovered=mix(1.,warm,smoothstep(-.14,.14,facing)*smoothstep(.19,.375,UV.y));
	}
	float turn=dot(LIGHT,NORMAL);
	float rim=pow(1.-clamp(dot(VIEW,NORMAL),0.,1.),3.)*max(0.,turn);
	vec3 palette=mix(vec3(.35,.32,.43),vec3(.82,.76,.73),lit);
	float grazing=1.-clamp(dot(NORMAL,VIEW),0.,1.);
	float half_angle=sqrt(max(0.,1.-clamp(dot(NORMAL,normalize(VIEW+LIGHT+vec3(.00001))),0.,1.)));
	vec3 response=vec3(max(0.,turn),exp(-10.*turn*turn)*.73,exp(-18.*half_angle*half_angle)*.32);
	if(use_thaw_network){
		response=skin_response(vec4(clamp(.5+.5*turn,0.,1.),half_angle,grazing,tension));
	}
	float relief=mix(.32,.79,float(paint_style==2));
	vec3 tone=palette*(.76+.24*response.x)+response.y*vec3(.14,.056,.038);
	tone=mix(tone,vec3(.26,.25,.36)+vec3(.76,.68,.59)*response.x,relief);
	float backlight=paint_style==1?.68:.28;
	tone*=mix(vec3(.421,.268,.323),vec3(1.),uncovered);
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(tone+rim*backlight)/PI;
	SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*response.z*.065;
}
