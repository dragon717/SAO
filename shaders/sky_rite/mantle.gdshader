shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled;
uniform float time_flow;
uniform float recoil;
uniform float float_up;
uniform float canopy;
uniform float streamer;
varying float weave;
varying float lightness;
varying float across;
void vertex(){
	float u=UV.y;
	float w=UV.x*2.-1.;
	float s=u*u*(3.-2.*u);
	float t=time_flow*3.67-4.27*u;
	float height=canopy;
	float b=sin(PI*u);
	vec3 p;
	float pleat=cos(w*12.5-t*.27+.9*u);
	float billow=.14*sin(8.*u-1.43*t);
	// A travelling fold moves from the shoulder over the long free edge.
	if(streamer<.5) {
		float radial=.229+.361*sin(u*PI)-.091*s;
		float lateral=sin(t*.64+1.6*u);
		vec3 path=vec3(-.55*s-.61*b+.31*s*lateral,
			-.68*u+height*(.76+float_up*.56)*u+1.22*recoil*s,
			-.11-u*.47-b*.73+.31*s*sin(t));
		float turn=.12-.47*b+sin(t+u*2.3)*u;
		path.x-=s*.49*(1.-height);
		path.y+=billow*u+u*u*w*.23+.18*recoil*b;
		p=path+radial*w*vec3(cos(turn),sin(turn)*.67,sin(turn)*.47);
		p.z+=u*(.37*w*w+.122*pleat);
		p.y+=u*(.058*pleat+.091*cos(5.1*w+u));
		lightness=.45+.27*pleat+.26*sin(w*5.5+u*3.87-t*.33);
	}else{
		float length_scale=1.4+.89*height;
		float width=.057*(1.-.57*u)+.012*sin(t*1.2);
		p=vec3(.129+.424*sin(t*.76-1.1*u)*u+.46*sin(PI*u)*height,
				u*length_scale*(.45+.41*recoil+.23*float_up)-b*.314,
				-.076-.69*u+.43*sin(t*.72)*u);
		p.x+=w*width;
		p.z+=w*width*sin(4.*u+t);
		p.y+=.24*sin(t*1.16)*s;
		lightness=.22+.23*pleat+.43*abs(sin(t));
	}
	weave=pleat;
	across=abs(w);
	VERTEX=p;
}
void fragment(){
	float wash=smoothstep(.27,.33,lightness);
	float lit=smoothstep(.65,.72,lightness);
	vec3 wool=mix(vec3(.064,.111,.213),vec3(.314,.448,.556),wash);
	wool=mix(wool,vec3(.844,.884,.827),lit);
	wool+=vec3(.086,.09,.113)*weave;
	float edge=max(across,smoothstep(.853,1.,UV.y));
	float seam=smoothstep(.82,.851,edge);
	wool=mix(wool,vec3(.029,.291,.331),seam);
	wool=mix(wool,vec3(.9,.637,.213),smoothstep(.877,.892,edge)*(1.-smoothstep(.93,.95,edge)));
	wool=mix(wool,vec3(.014,.025,.072),smoothstep(.966,.99,edge));
	if(streamer>.5) wool=mix(vec3(.019,.063,.129),vec3(.024,.346,.438),wash*.74);
	ALBEDO=wool;
}
