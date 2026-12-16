shader_type spatial;
render_mode unshaded, fog_disabled, depth_draw_never, depth_test_disabled, cull_disabled, shadows_disabled;
// Active on exterior decks only. Reconstruct the sightline for the current eye and
// stop integration at the real opaque depth, including the ledge, tower and player.
uniform sampler2D zbuffer : hint_depth_texture, filter_nearest, repeat_disable;
uniform sampler3D water : filter_linear, repeat_disable;
uniform sampler3D vapour : filter_linear, repeat_enable;
uniform float erosion=.32;
uniform float scatter_gain=.861;
uniform float world_time;
uniform float extinction=.236;
uniform float silver=.816;
uniform bool mobile=false;
uniform bool fine_clouds=false;
uniform vec3 origin=vec3(.0,23.,3300.);
uniform vec3 sunlight=vec3(.7405,.328,-.58494);
varying vec2 screen_ndc;

void vertex(){
	POSITION=vec4(VERTEX.xy,1.,1.);
	screen_ndc=VERTEX.xy;
}
float dust(vec2 p){
	vec3 v=fract(p.xyx*.1031);
	v+=dot(v,v.yzx+33.33);
	return fract((v.x+v.y)*v.z);
}
void fragment(){
	float z=textureLod(zbuffer,SCREEN_UV,.0).r;
	vec4 far_eye=INV_PROJECTION_MATRIX*vec4(screen_ndc,z,1.);
	vec3 ro=INV_VIEW_MATRIX[3].xyz-origin;
	vec3 direction=normalize((INV_VIEW_MATRIX*vec4(far_eye.xyz,0.)).xyz);
	float mu=clamp(dot(direction,sunlight),-.999,.999);
	float g=silver/pow(1.184-.86*mu,1.5);
	vec3 drift=vec3(87.*sin(world_time*.00210345),1.51*sin(world_time*.007947),-53.*sin(world_time*.000698113));
	vec3 start=ro-drift;
	vec3 inv=1./(max(abs(direction),vec3(.000006))*sign(direction+vec3(.0000001)));
	vec3 a=(vec3(-480.,-105.,-480.)-start)*inv;
	vec3 b=(vec3(480.,145.,480.)-start)*inv;
	vec3 low=min(a,b);
	vec3 high=max(a,b);
	float t=max(.045,max(low.x,max(low.y,low.z)));
	float end_t=min(min(high.x,min(high.y,high.z)),length(far_eye.xyz)/max(.00001,far_eye.w));
	float step_width=mobile?7.42:3.81;
	if(fine_clouds)step_width=mobile?5.46:3.32;
	float jitter=dust(FRAGCOORD.xy);
	t+=jitter*step_width*(fine_clouds?.26:.42);
	float visible=1.;
	vec3 light=vec3(.0);
	vec3 mist=mix(vec3(.37,.562,.785),vec3(.98,.743,.562),pow(max(mu,0.),3.6));
	for(int i=0;i<139;i++){
		if(t>=end_t||visible<.009)break;
		vec3 position=start+direction*t;
		vec3 uv=vec3(position.x,-position.z,position.y)/vec3(960.,960.,250.)+vec3(.5,.5,.42);
		vec4 cell=textureLod(water,uv,.0);
		float step_m=step_width*mix(.79,1.33,smoothstep(136.,460.,t));
		if(cell.r<.007){ t+=step_m*1.46;continue; }
		vec3 p=vec3(position.x,-position.z,position.y);
		vec3 swirl=textureLod(vapour,p*.023+world_time*vec3(.0011,-.00084,.00137),.0).rgb;
		cell=textureLod(water,uv+(swirl-.5)*vec3(6.7/960.,6.4/960.,5.1/250.),.0);
		vec3 froth=textureLod(vapour,p*.069+swirl.yxz*.117,.0).rgb;
		float lost=dot(abs(froth-.5),vec3(.73,.31,.46));
		if(!mobile && t<396.)lost+=.632*(textureLod(vapour,p*.218+froth.bgr*.247,.0).r-.49);
		float density=max(.0,cell.r-.011-erosion*max(.0,lost))*smoothstep(.006,.126,cell.r);
		density=smoothstep(.0,.461,density)*.367+density*.629;
		float opacity=1.-exp(-extinction*density*min(step_m,max(.0,end_t-t)));
		vec3 sky=vec3(.251,.416,.652)*(.33+.79*cell.w);
		vec3 sun=vec3(1.692,1.18,.655)*(.32*cell.b+cell.g*g);
		if(fine_clouds){
			sky*=vec3(.69,.92,1.14);
			sun*=vec3(1.18,1.045,.92);
		}
		vec3 radiance=mix((sky+sun)*scatter_gain,mist,1.-exp(-t*.00120));
		light+=visible*opacity*radiance;
		visible*=1.-opacity;
		t+=step_m;
	}
	ALBEDO=light/max(.000001,1.-visible);
	ALPHA=1.-visible;
}
