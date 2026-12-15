// Local analytic reflections. The ray starts on the polished surface
// and hits the same plane and crossbars as the corresponding real window.
// The directional colour and its actual shadows still run through light().
float light_pane(vec3 origin,vec3 ray,vec3 axis,vec3 along,vec3 center,vec2 span,float bars,float blur,bool fan){
	float incidence=dot(ray,axis);
	if(incidence<.04)return 0.;
	float t=dot(center-origin,axis)/incidence;
	if(t<.0)return 0.;
	vec3 touch=origin+t*ray-center;
	vec2 hit_uv=vec2(dot(touch,along),touch.y)/span+.5;
	hit_uv.y=1.-hit_uv.y;
	float sigma=.005+blur*.029*min(7.,t);
	float boundary=min(min(hit_uv.x,hit_uv.y),min(1.-hit_uv.x,1.-hit_uv.y));
	float value=smoothstep(-sigma,sigma,boundary);
	if(fan){
		float a=1.-min(1.,abs(2.*hit_uv.x-1.))*min(1.,abs(2.*hit_uv.x-1.));
		value*=smoothstep(-sigma,sigma,hit_uv.y-.23+.23*sqrt(max(0.,a)));
	}
	float stiles=abs(fract(hit_uv.x*bars+.5)-.5)/bars;
	float rail=abs(hit_uv.y-(fan?.592:.47));
	float joint=min(stiles,rail);
	return value*(.18+.82*smoothstep(-sigma,.011+sigma,joint))*(.6+.4*smoothstep(.0,.569,incidence));
}
float reflected_openings(vec3 q,vec3 r,float blur){
	vec3 X=vec3(1.,0.,0.);
	vec3 Z=vec3(0.,0.,1.);
	float b=0.;
	if(q.y<3.35){
		if(q.x<3.092){
			b=light_pane(q,r,-X,-Z,vec3(-5.15,1.8495,-3.0045),vec2(4.026,2.027),4.,blur,false);
			if(q.z>-.741)b+=light_pane(q,r,-X,-Z,vec3(-5.15,1.805,2.4465),vec2(2.626,2.03),3.,blur,true);
		}
	}else if(q.x> -5.903){
		if(q.z>.0){
			if(q.x> -1.99)b=light_pane(q,r,Z,X,vec3(.5,5.27,5.15),vec2(3.58,2.24),4.,blur,true);
			else{
				b=light_pane(q,r,Z,X,vec3(-3.93,5.315,5.15),vec2(2.47,2.01),3.,blur,false);
				b+=light_pane(q,r,-X,-Z,vec3(-5.90,5.295,2.51),vec2(2.32,1.89),3.,blur,false);
			}
		}else if(q.x< -2.701 && q.z< -1.926){
			b=light_pane(q,r,-Z,X,vec3(-4.26,5.31,-5.15),vec2(2.08,1.88),2.,blur,false);
			b+=light_pane(q,r,-X,-Z,vec3(-5.9,5.30,-3.65),vec2(1.56,1.76),2.,blur,false);
		}
	}else b=.45+.405*r.y;
	return min(1.,b);
}
