shader_type spatial;
render_mode cull_disabled, specular_disabled;
uniform sampler2D joints : filter_nearest, repeat_disable;
uniform sampler2D grain : filter_linear_mipmap,repeat_enable;
uniform int profiles;
uniform float surface;
uniform bool shallow;
uniform float clock;
varying vec3 world;
varying vec3 pigment;
varying float u;
varying float v;
varying float tissue;
varying float level;

vec3 current(vec3 root,float height,float h,float t,vec3 wake){
	vec2 q=root.xz;
	float lift=(1.-exp(-h*4.25))*exp(-.91*(1.-h));
	float phase=.77*t-dot(q,vec2(.111,.054))-.17;
	float second=t*1.073-dot(q,vec2(-.049,.117))+1.221;
	vec2 a=vec2(.86,.34)*sin(phase)+vec2(-.335,.948)*.56*sin(second);
	vec3 water=vec3(a.x,.123*cos(phase),a.y);
	if(shallow) water=water*.152+vec3(.036,.0,.17);
	return vec3(.0,h*height,.0)+water*lift+wake*smoothstep(.031,.61,h);
}
void vertex(){
	int row=int(INSTANCE_CUSTOM.x+.5);
	float height=INSTANCE_CUSTOM.y;
	float phase=INSTANCE_CUSTOM.z*6.283185;
	float width=shallow?.16:1.;
	vec3 root=MODEL_MATRIX[3].xyz;
	float h=UV2.x;
	float kind=UV2.y;
	int profile=(row*5+int(max(kind,0.)))%profiles;
	vec4 push=texelFetch(joints,ivec2(0,profiles+row),0);
	float t=mix(clock,0.,push.a);
	vec3 centre=current(root,height,h,t,push.xyz);
	float sway=sin(14.*h+phase)*.25+.098*sin(29.*h+phase);
	float bent=smoothstep(.78,1.,h);
	vec2 coil=vec2(sin(phase),cos(phase));
	if(!shallow){
		centre.xz+=h*coil*(.88+.56*sin(h*3.57+phase)+sway)+bent*bent*vec2(1.96,.74);
		centre.y-=bent*bent*1.39;
	}
	float a=VERTEX.x+phase;
	vec3 outwards=vec3(cos(a),0.,sin(a));
	vec3 side=vec3(-outwards.z,0.,outwards.x);
	float len=VERTEX.y*(shallow?.287:1.826)*(.82+.24*INSTANCE_CUSTOM.w);
	float green=INSTANCE_CUSTOM.w;
	vec3 n=NORMAL;
	if(kind< -1.5){
		float angle=UV.y*6.283185;
		n=side*cos(angle)+vec3(0.,sin(angle),0.);
		centre+=outwards*(.017+UV.x*.184)+vec3(.0,.076*UV.x,0.);
		centre+=n*(.008+.043*sin(3.14159*UV.x));
		pigment=vec3(.46,.31,.038);
		tissue=.91;
	} else if(kind<-.5){
		centre+=NORMAL*width*(.043-.024*h);
		pigment=mix(vec3(.089,.115,.009),vec3(.356,.291,.064),h);
		tissue=.79;
	} else {
		int k=clamp(int(VERTEX.z),0,8);
		vec4 joint=texelFetch(joints,ivec2(k,profile),0);
		if(fract(VERTEX.z)>.01){
			vec4 a0=texelFetch(joints,ivec2(max(0,k-1),profile),0);
			vec4 a2=texelFetch(joints,ivec2(min(8,k+1),profile),0);
			vec4 a3=texelFetch(joints,ivec2(min(8,k+2),profile),0);
			joint=(9.*(joint+a2)-a0-a3)*.0625;
		}
		if(push.a>.5){
			// Ice binds leaves to a stable rest frame.
			joint=mix(joint,vec4(UV.x,.18*sin(UV.x*3.14),0.,0.),push.a);
		}
		float w=2.*UV.y-1.;
		float spread=pow(max(.0,sin(3.14159*pow(UV.x,.92))),.72);
		float roll=joint.w+.51*sin(phase+UV.x*4.71+t)+.52*sin(1.77*kind+phase);
		vec3 across=side*cos(roll)+vec3(0.,sin(roll),0.);
		vec3 up=normalize(cross(across,outwards));
		vec3 vector=outwards*joint.x+vec3(.0,joint.y,.0)+side*joint.z;
		vector+=side*(.12*sin(kind+UV.x*6.91)*UV.x);
		if(!shallow) centre+=outwards*.20+vec3(.0,.076,0.);
		float wave=sin(UV.x*31.+t*1.61+phase);
		float edge=spread*.143*len;
		centre+=vector*len+across*edge*w*(1.+.179*wave)+up*w*w*edge*(.29+.36*wave);
		n=normalize(up-across*(w*.58+wave*.16)-outwards*joint.y);
		pigment=mix(vec3(.023,.069,.001),vec3(.318,.264,.011),green);
		if(shallow) pigment=mix(vec3(.043,.126,.032),vec3(.174,.329,.051),green);
		tissue=.5;
	}
	u=UV.x;
	v=UV.y;
	world=root+centre;
	world.y=min(surface-.064,world.y);
	level=clamp(1.-(surface-world.y)*.053,0.,1.);
	// Position is assembled in world space so the current has one phase
	// across adjacent plants. Only the local mesh basis needs undoing.
	VERTEX=transpose(mat3(MODEL_MATRIX))*(world-root);
	NORMAL=transpose(mat3(MODEL_MATRIX))*n;
}
void fragment(){
	vec3 n=FRONT_FACING?NORMAL:-NORMAL;
	NORMAL=n;
	vec2 p=world.xz+world.y*vec2(-.31,.11);
	float ribbon=texture(grain,vec2(u*2.43+.37*world.y,v*.52)).r;
	float g=texture(grain,p*.09+vec2(.01*clock,-.017*clock)).r;
	float caustic=1.-smoothstep(.005,.061,abs(g-.53+.035*ribbon));
	float ridge=1.-smoothstep(.012,.064,abs(v-.5));
	float speckle=.64+.56*ribbon+.146*ridge;
	float rim=pow(1.-max(.0,dot(n,VIEW)),1.83);
	float gold=pow(level,1.38);
	vec3 colour=pigment*speckle*mix(vec3(.078,.37,.21),vec3(1.06,1.27,.61),gold);
	vec3 glow=mix(vec3(.012,.061,.026),vec3(.263,.246,.011),gold);
	if(shallow) glow=vec3(.031,.081,.017);
	ALBEDO=colour*(.8+.51*caustic);
	EMISSION=colour*(.084+caustic*(.13+.31*gold))+.18*glow*(.27+rim);
	ROUGHNESS=.59;
}
void light(){
	float facing=dot(NORMAL,LIGHT);
	float diffuse=.26+.83*max(facing,0.);
	float wash=(1.-tissue)*max(-facing,.0);
	DIFFUSE_LIGHT+=ATTENUATION*LIGHT_COLOR*(vec3(diffuse)+vec3(2.13,1.57,.38)*wash)/PI;
}
