shader_type spatial;
render_mode unshaded, cull_back, fog_disabled, shadows_disabled;
uniform float age;
uniform int kind;
uniform float rise;
uniform float gild;
uniform float amount;
uniform float size;
varying float shade;
varying float seed;
void vertex(){
	vec4 p=INSTANCE_CUSTOM;
	float t=fract(p.x+age*(.099+.057*p.z));
	float a=p.y*6.2831853;
	vec3 target=vec3(cos(a),0.,sin(a));
	float scale=.034+.082*p.w*p.w;
	if(kind==0) {
		float u=clamp(rise*1.37-p.x*.38,0.,1.);
		float r=mix(48.*sqrt(p.z)+.8,1.64+pow(p.z,1.45)*9.,smoothstep(.0,.93,u));
		float y=mix(-20.-r*r*.0043,5.4-p.z*11.+sin(a*5.23)*1.32,u);
		float curve=a+u*.59+age*.082;
		target=vec3(cos(curve)*r,y+.19*sin(5.*age+22.*p.x),sin(curve)*r);
		scale*=.58+1.18*p.w;
		float gap=distance(CAMERA_POSITION_WORLD,(MODEL_MATRIX*vec4(target,1.)).xyz);
		scale*=smoothstep(.71,3.55,gap);
		scale*=smoothstep(.0,.17,u);
	} else if(kind==1){
		float ang=a+2.3*age+t*2.2;
		target=vec3(cos(ang)*(.45+1.3*p.z),-1.+t*4.73,sin(ang)*(.45+1.3*p.z));
		scale*=.46*sin(t*3.14159);
	} else {
		t=fract(p.x+age*(1.86+.8*p.z));
		target=target*sqrt(p.z)*10.8+vec3(t*.54,7.8*(1.-t),0.);
		scale*=.22;
		VERTEX.y*=9.;
	}
	VERTEX=(VERTEX*scale*amount+target)*size;
	shade=clamp(dot(NORMAL,normalize(vec3(.3,.77,.44))),0.,1.);
	seed=p.x;
}
void fragment(){
	vec3 n=normalize(NORMAL);
	float f=max(0.,dot(VIEW,n));
	float edge=pow(1.-f,1.34);
	float gleam=smoothstep(.76,.89,shade);
	float iridescence=.5+.5*sin(f*18.+age+seed);
	vec3 blue=mix(vec3(.025,.206,.538),vec3(.073,.85,1.),shade);
	blue+=vec3(.74,.274,.65)*iridescence*edge;
	vec3 amber=mix(vec3(.701,.142,.003),vec3(1.,.779,.042),shade);
	ALBEDO=mix(blue,amber,gild)+vec3(1.11,1.21,1.26)*(gleam+.91*edge+.43*smoothstep(.86,1.,-n.y));
}
