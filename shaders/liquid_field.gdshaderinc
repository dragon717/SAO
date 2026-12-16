// All distances use the shared 1280 x 720 layout, independent of the XR eye texture size.
uniform int pane_count=0;
uniform vec4 pane_bounds[32];
uniform vec4 pane_style[32]; // radius, raised selection, focus, caution
uniform int text_count=0;
uniform vec4 text_bounds[40];
uniform float thickness : hint_range(0.0,1.0)=0.78;
uniform bool smoked=false;
uniform bool dark_type=false;
uniform int switch_count=0;
uniform vec4 switch_bounds[10]; // centre, travel and focus in the shared layout
uniform int grip_count=0;
uniform vec4 grip_bounds[4]; // center xy, half length and cylinder radius
uniform vec4 flow_box=vec4(0.);
uniform float rail_flow : hint_range(0.0,1.0)=0.0;
uniform vec2 focus_point=vec2(-10000.0);
uniform vec2 drift=vec2(0.);
uniform vec4 rail_force=vec4(0.); // pane center, fingertip force in design pixels
uniform vec4 rail_wave=vec4(0.); // contact point, normalized age, active
uniform vec2 rail_wave_center=vec2(0.);

// A small directional push flexes one edge while the opposite edge gives.
float rail_edge_offset(vec2 p,vec2 center){
	float force=length(rail_force.zw);
	if(force<.01 || distance(center,rail_force.xy)>.5){ return 0.; }
	vec2 local=p-center;
	float facing=dot(local/max(1.,length(local)),rail_force.zw/force);
	return force*(max(0.,facing)*max(0.,facing)-.24*max(0.,-facing));
}

float rail_ring(vec2 p){
	if(rail_wave.w<.5 || distance(p,rail_wave_center)>32.){ return 0.; }
	float age=rail_wave.z;
	float radius=mix(3.,57.,1.-pow(1.-age,1.3));
	float band=(distance(p,rail_wave.xy)-radius)/2.1;
	float ring=exp(-band*band);
	return ring*(1.-age)*(1.-smoothstep(26.,32.,distance(p,rail_wave_center)));
}

float rounded_box(vec2 p,vec2 half_size,float r){
	vec2 q=abs(p)-half_size+r;
	return length(max(q,vec2(0.0)))+min(max(q.x,q.y),0.0)-r;
}
// Soften the background just below the type. The letters cast their own shadow.
float under_letters(vec2 p){
	float d=40.;
	for(int i=0;i<text_count;i++){
		vec4 b=text_bounds[i];
		vec2 q=abs(p-b.xy);
		if(q.x>b.z+38. || q.y>b.w+38.){ continue; }
		d=min(d,rounded_box(p-b.xy,b.zw+vec2(5.,1.),min(14.,b.w)));
	}
	return 1.-smoothstep(-6.,32.,d);
}
// x signed distance, y available radius, zw selection and caution. Smooth
// union first, then derive one optical surface with no seams inside bridges.
vec4 glass_field(vec2 p,out vec2 lip){
	vec2 nearest=vec2(10000.,1.);
	lip=nearest;
	vec2 tint=vec2(0.);
	float zone=1.-smoothstep(-4.,12.,rounded_box(p-flow_box.xy,flow_box.zw,0.));
	float k=mix(4.5,52.,rail_flow*zone);
	float glint=exp(-length(p-focus_point)*.022);
	for(int i=0;i<pane_count;i++){
		vec4 b=pane_bounds[i];
		vec2 delta=p-b.xy;
		if(any(greaterThan(abs(delta),b.zw+vec2(24.+k)))){continue;}
		vec4 s=pane_style[i];
		float d=rounded_box(delta,b.zw,s.x)-s.z*glint*1.8-rail_edge_offset(p,b.xy);
		// Keep the raised rim of a button that lies inside a larger pane.
		if(abs(d)<abs(lip.x))lip=vec2(d,min(b.z,b.w));
		float t=clamp(.5+.5*(nearest.x-d)/k,0.,1.);
		nearest=mix(nearest,vec2(d,min(b.z,b.w)),t);
		nearest.x-=t*(1.-t)*k;
		tint=max(tint,s.yw*(1.-smoothstep(-1.,1.,d)));
	}
	return vec4(nearest,tint);
}

struct Lens {
	vec2 offset;
	vec3 shine;
	vec3 tint;
	float gloss;
	float fog;
	float edge;
	float alpha;
	float shadow;
	float grip;
	float contact;
	float scatter;
	vec4 switch_glass;
};
// One continuous optical surface. The grip adds a convex ridge to the
// top face, with a small pocket of shade where the glass meets the pane.
void grip_profile(vec2 p,vec2 view_shift,mat2 jacobian,float aa,inout Lens lens){
	for(int i=0;i<grip_count;i++){
		vec4 bounds=grip_bounds[i];
		vec2 local=p-bounds.xy;
		if(abs(local.x)>bounds.z+6.||abs(local.y)>bounds.w+9.){continue;}
		vec2 q=local-vec2(clamp(local.x,bounds.w-bounds.z,bounds.z-bounds.w),0.);
		float r=length(q)/bounds.w;
		float dist=(r-1.)*bounds.w;
		float surface=1.-smoothstep(-aa,aa,dist);
		float shadow=length(q-vec2(.35,1.85))-bounds.w;
		lens.contact=max(lens.contact,.5*exp(-max(shadow,0.)*.49)*(1.-surface));
		vec2 n=q/max(.001,length(q));
		float h=sqrt(max(0.,1.-r*r));
		// A converging lens and a small parallax shift under the moving eye.
		vec2 refract_px=-n*min(1.,r)*bounds.w*(.75+.72*h)+view_shift*2.8;
		lens.offset=mix(lens.offset,lens.offset*.48+jacobian*refract_px,surface);
		float spark=exp(-length(focus_point-p)*.041);
		float spec=pow(max(dot(n,normalize(vec2(-.31,-.95)+view_shift*.32)),0.),3.);
		float rim=exp(-abs(dist+.94)/max(.54,aa));
		lens.shine*=1.-surface;
		lens.shine+=vec3(.86,.96,1.)*surface*(.11*h+rim*(.19+.56*spec)+.28*spark);
		lens.grip=surface;
	}
}
// A tinted capsule below a free moving convex lens. Both use this eye's screen Jacobian.
void switch_profile(vec2 p,vec2 view_shift,mat2 jacobian,float aa,inout Lens g){
	for(int i=0;i<switch_count;i++){
		vec4 b=switch_bounds[i];
		vec2 q=p-b.xy;
		if(abs(q.x)>33.||abs(q.y)>22.)continue;
		vec2 wall=q-vec2(clamp(q.x,-12.,12.),0.);
		float groove=length(wall)-14.;
		float rail=1.-smoothstep(-aa,aa,groove);
		float speed=4.*b.z*(1.-b.z);
		vec2 local=q-vec2(mix(-12.,12.,b.z),0.);
		local.x/=1.+.22*speed;
		float radius=12.+b.w+speed;
		float r=length(local);
		float d=r-radius;
		float cap=1.-smoothstep(-aa,aa,d);
		vec2 n=local/max(.001,r);
		float height=sqrt(max(0.,1.-r*r/(radius*radius)));
		vec2 top=normalize(vec2(-.39,-.92)+view_shift*.35);
		vec2 rim=wall/max(.001,length(wall));
		float reflectance=pow(max(.0,dot(n,top)),3.);
		float glass_edge=exp(-abs(d+1.15)/max(.84,aa));
		float lip=exp(-abs(groove+.85)/max(.87,aa));
		float spot=exp(-.063*dot(local-top*7.,local-top*7.));
		vec2 bend=-local*(.31+.43*thickness)*(.69+height)+view_shift*2.4;
		g.offset=mix(g.offset,jacobian*(-rim*lip*(2.+3.*thickness)),rail);
		g.offset=mix(g.offset,jacobian*bend,cap);
		g.scatter*=1.-.86*cap;
		g.edge=max(g.edge,.73*glass_edge);
		vec3 track=mix(vec3(.17,.225,.29),vec3(.0,.63,.53),b.z);
		g.switch_glass=vec4(mix(track,vec3(.83,.96,1.),cap),rail*mix(.69,.36,cap));
		g.shine+=vec3(.83,.95,1.)*(lip*(.23-.18*dot(rim,top))*(1.-cap)
			+cap*(.08*height+glass_edge*(.34+.52*reflectance)+.57*spot+.10*b.w));
		g.contact=max(g.contact,(1.-cap)*.54*exp(-abs(length(local-vec2(.5,2.))-radius)*.56));
		break;
	}
}

// Derive slopes in the local layout. Project displacement back into this eye's
// image using its own Jacobian, even with a tilted or hand-anchored panel.
Lens lens_at(vec2 p,vec4 f,vec2 lip,vec2 view_shift){
	float inset=step(5.,lip.x-f.x)*(1.-smoothstep(0.,3.,lip.x))*(1.-rail_flow);
	float d=mix(f.x,lip.x,inset);
	mat2 design_per_pixel=mat2(dFdx(p),dFdy(p));
	mat2 pixels_per_design=inverse(design_per_pixel);
	vec2 gradient=transpose(pixels_per_design)*vec2(dFdx(d),dFdy(d));
	vec2 n=gradient/max(.0001,length(gradient));
	float aa=clamp(.64*length(vec2(dFdx(d),dFdy(d))),.52,2.3);
	float wide=min(mix(f.y*.92,lip.y*.54,inset),mix(7.,31.,thickness));
	float x=clamp(1.+d/max(1.,wide),0.,1.);
	// Rounded meniscus. Snell's law with a glass-like refractive index.
	float si=x*x*(2.-x)*.985;
	float ci=sqrt(max(.001,1.-si*si));
	float st=si/1.46;
	float ct=sqrt(1.-st*st);
	float bend=(si*ct-ci*st)/(ci*ct+si*st);
	float sag=(.43+.57*ci)*min(mix(f.y*.85,lip.y*.58,inset),5.+thickness*25.);
	float contact=rail_ring(p);
	vec2 ripple=normalize(p-rail_wave.xy+vec2(.0001))*contact*3.3;
	vec2 focus=focus_point-p;
	float hover=exp(-dot(focus,focus)*.00045);
	vec2 shift=-n*bend*sag*.94+ripple+focus*hover*.09+drift*(.14+si*.86);
	Lens g;
	g.offset=pixels_per_design*(shift+view_shift*si*(.6+thickness*1.2));
	g.alpha=1.-smoothstep(-aa,aa,f.x);
	g.edge=si;
	float rim=1.-smoothstep(.0,aa+.64,abs(d+.8));
	float inner=exp(-abs(d+3.4+3.9*thickness)/max(1.6,aa));
	float ref=pow(1.-ci,3.);
	vec2 light=normalize(vec2(-.42,-.9)+view_shift*.33+hover*focus*.022);
	float lit=dot(n,light);
	float highlight=pow(max(lit,0.),3.);
	float kicker=pow(max(-lit,0.),5.);
	float roll=sin(p.x*.016+p.y*.019+dot(shift,n)*.018+view_shift.x*2.7);
	// Refraction gives the lens its outline. A reflection only appears on
	// the part of the lip facing the light, with a faint opposing caustic.
	float glint=(highlight+.44*kicker)*smoothstep(-.68,.96,roll);
	g.shine=vec3(.90,.97,1.)*(rim*(.072+.255*glint+.09*highlight)+inner*.082*kicker);
	g.shine+=vec3(.69,.87,1.)*(.048*si*highlight+.22*contact+.053*hover);
	g.shine*=1.-.44*inset;
	g.gloss=.009+ref*.12+si*highlight*.046+.016*hover;
	g.tint=mix(mix(vec3(.81,.92,.96),vec3(.97,.995,1.),f.z),vec3(1.,.23,.18),f.w);
	g.fog=.014+.008*thickness+.085*f.z+.27*f.w;
	g.shadow=(.065+.18*max(n.y,0.))*exp(-max(0.,f.x)*.20);
	g.scatter=smoothstep(12.,114.,f.y)*(1.-.78*si);
	g.grip=0.;
	g.contact=0.;
	g.switch_glass=vec4(0.);
	grip_profile(p,view_shift,pixels_per_design,aa,g);
	switch_profile(p,view_shift,pixels_per_design,aa,g);
	return g;
}
