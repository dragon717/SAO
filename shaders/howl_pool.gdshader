shader_type spatial;
render_mode cull_disabled, specular_schlick_ggx, depth_draw_never;
#include "res://shaders/stream_light.gdshaderinc"
#include "res://shaders/howl_reflection.gdshaderinc"
uniform sampler2D heights : filter_linear,repeat_disable;
uniform float step_m=.03125;
uniform vec2 dimensions=vec2(65.,37.);
uniform vec2 tilt;
uniform float evening;
uniform float fill;
uniform float warm;
uniform float strength;
uniform vec3 sun_ray;
varying vec2 local;
varying float edge;
varying float crest;
varying vec2 derivative;
varying vec3 normal_world;

void vertex(){
	local=VERTEX.xz;
	edge=UV2.x;
	vec2 tx=vec2(1./dimensions.x,0.);
	vec2 tz=vec2(0.,1./dimensions.y);
	crest=textureLod(heights,UV,0.).r;
	derivative=vec2(textureLod(heights,UV+tx,0.).r-textureLod(heights,UV-tx,0.).r,
		textureLod(heights,UV+tz,0.).r-textureLod(heights,UV-tz,0.).r)*.5/step_m;
	float boundary=smoothstep(.0,.116,edge);
	float a=dot(local,vec2(19.,7.7))-world_time*2.47;
	float b=dot(local,vec2(3.3,22.5))+world_time*3.09;
	float calm=.0014*sin(a)+.0011*sin(b);
	derivative+=tilt+.0014*cos(a)*vec2(19.,7.7)+.0011*cos(b)*vec2(3.3,22.5);
	float meniscus=.004*exp(-edge*62.);
	VERTEX.y+=fill+dot(tilt,local)+boundary*(crest+calm)+meniscus;
	normal_world=normalize(mat3(MODEL_MATRIX)*vec3(-derivative.x,1.,-derivative.y));
}
void fragment(){
	vec2 wave=local+derivative*.043;
	float lace=light_lace(wave*1.82);
	vec3 eye=normalize(mat3(INV_VIEW_MATRIX)*VIEW);
	vec3 n=normalize(normal_world);
	float f=pow(1.-clamp(dot(n,eye),.0,1.),3.);
	vec3 mirror=reflect(-eye,n);
	NORMAL=normalize((VIEW_MATRIX*vec4(n,0.)).xyz);
	float d=clamp(edge*1.75+crest,0.,1.);
	vec3 aqua=mix(vec3(.263,.756,.704),vec3(.011,.174,.227),sqrt(d));
	aqua=mix(aqua,vec3(.238,.669,.718),.24*warm);
	vec3 sky=mix(vec3(.44,.839,1.),vec3(1.,.58,.458),evening);
	float rim=.005+.014*lace;
	float margin=1.-smoothstep(rim,rim+.021,edge);
	float wavefront=.69*smoothstep(.029,.188,length(derivative))+.57*smoothstep(.004,.019,abs(crest));
	float streak=smoothstep(.038,.097,length(derivative))*(1.-smoothstep(.005,.013,abs(crest)));
	wavefront+=.421*streak;
	float trace=.25+.56*lace+.18*cos(dot(local,vec2(92.,47.))+world_time*1.88);
	float foam=clamp((wavefront+.48*margin)*trace,.0,1.);
	vec3 direction=normalize(transpose(mat3(MODEL_MATRIX))*mirror);
	float pane=reflected_openings(vec3(-4.814+local.x,4.069+crest+fill,-3.825+local.y),direction,.139);
	float sparkle=max(.0,dot(mirror,sun_ray));
	vec3 c=mix(aqua,sky,.093+.691*f);
	c+=vec3(.21,.369,.298)*lace*(1.-d*.79);
	ALBEDO=mix(c,vec3(.865,1.,.949),foam);
	ROUGHNESS=.126+.188*foam;
	SPECULAR=.664;
	EMISSION=sky*(.048+f*.126+(.099+.52*f)*pane)+vec3(.082,.153,.181)*lace+.373*foam
		+strength*vec3(2.271,1.38,.745)*(.401*pow(sparkle,36.)+1.7*pow(sparkle,316.));
	ALPHA=clamp(.314+.36*d+.296*f+.412*foam+.143*margin,.288,.964);
}
