shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;
#include "res://shaders/aincrad_prism.gdshaderinc"

// Facets are in local Y-up metres. The six photographs are actual square views
// of the in-game court, taken at the crystal's centre without the stone present.
uniform sampler2DArray court : source_color,filter_linear_mipmap,repeat_disable;
uniform float world_time;
uniform float index_of_refraction=1.576;
uniform vec3 absorption=vec3(1.056,.271,.123);
uniform float portal_gain=.889;
uniform float radiance_gain=2.36;
uniform vec3 sunlight=vec3(.93328,.32803,.14621);
uniform vec3 daylight=vec3(1.);
uniform bool mobile=false;
uniform bool luminous=false;
varying vec3 point;
varying vec3 cut_normal;
varying flat vec3 axis_x;
varying flat vec3 axis_z;
void vertex(){
	point=VERTEX;
	cut_normal=NORMAL;
	axis_x=normalize(MODEL_MATRIX[0].xyz);
	axis_z=normalize(MODEL_MATRIX[2].xyz);
}
vec3 outside(vec3 local,float spread){
	vec3 d=axis_x*local.x+vec3(0.,local.y,0.)+axis_z*local.z;
	vec3 q=abs(d);
	vec3 uvw;
	if(q.x>=max(q.y,q.z)){
		uvw=d.x>.0?vec3(d.z,-d.y,0.):vec3(-d.z,-d.y,1.);
		uvw.xy/=q.x;
	}else if(q.y>=q.z){
		uvw=d.y>.0?vec3(d.x,-d.z,2.):vec3(d.x,d.z,3.);
		uvw.xy/=q.y;
	}else{
		uvw=d.z<.0?vec3(d.x,-d.y,4.):vec3(-d.x,-d.y,5.);
		uvw.xy/=q.z;
	}
	uvw.xy=uvw.xy*.5+.5;
	vec3 sky=textureLod(court,uvw,spread).rgb*radiance_gain;
	sky+=vec3(1.,.846,.691)*pow(max(0.,dot(d,sunlight)),921.)*15.2;
	return sky*daylight;
}
float fresnel(float n,float mu){
	float r=(n-1.)/(n+1.);
	return r*r+(1.-r*r)*pow(1.-clamp(mu,.0,1.),5.);
}
void fragment(){
	vec3 eye=(INV_VIEW_MATRIX*vec4(VIEW,0.)).xyz;
	vec3 incident=-normalize(vec3(dot(eye,axis_x),eye.y,dot(eye,axis_z)));
	vec3 n=normalize(cut_normal);
	vec3 ray=refract(incident,n,1./index_of_refraction);
	float f=fresnel(index_of_refraction,-dot(n,incident));
	vec3 radiance=f*outside(reflect(incident,n),.67);
	vec3 energy=vec3(1.-f);
	vec3 from=point;
	float motion=.97+.03*sin(world_time*1.036);
	for(int step_id=0;step_id<5;step_id++){
		if(mobile && step_id>=2)break;
		float distance_m=7.;
		vec3 normal=-ray;
		for(int i=0;i<FACETS;i++){
			vec4 plane=CUT[i];
			float cosine=dot(plane.xyz,ray);
			float t=(plane.w-dot(from,plane.xyz))/max(.000001,cosine);
			if(t>.00031 && t<distance_m && cosine>.00001){
				distance_m=t;
				normal=-plane.xyz;
			}
		}
		if(distance_m>6.)break;
		vec3 next_point=from+ray*distance_m;
		vec3 transmission=exp(-absorption*distance_m);
		float k=.67+.33*sin(dot(next_point,vec3(.91,4.27,2.11))+sin(point.x*6.41));
		radiance+=energy*vec3(.092,.545,.621)*(.09+.08*k)*(1.-exp(-distance_m*.87))*motion;
		energy*=transmission;
		vec3 sky=refract(ray,normal,index_of_refraction);
		if(dot(sky,sky)>.5){
			float edge=fresnel(index_of_refraction,-dot(normal,sky));
			radiance+=energy*outside(sky,1.16)*(1.-edge)*vec3(.463,.856,1.);
			energy*=edge;
			if(energy.z<.057)break;
		}
		from=next_point;
		ray=reflect(ray,normal);
	}
	float girdle=exp(-23.6*abs(point.y));
	if(luminous){
		// Light scattered near the centre and along the inner facets of the moving stone.
		float rim=pow(1.-abs(dot(n,incident)),2.);
		float vein=pow(abs(sin(point.y*3.2+dot(point.xz,vec2(.87,1.3))+world_time*.48)),14.);
		float core=exp(-1.48*length(point.xz))*(.9+.1*sin(world_time*1.036));
		radiance*=vec3(.68,1.22,1.94);
		radiance+=daylight*(vec3(.03,.82,1.92)*(core+.47*rim+.16*vein)+vec3(.35,1.37,1.92)*girdle);
	}
	ALBEDO=vec3(.006,.027,.045);
	METALLIC=.13;
	ROUGHNESS=.101;
	SPECULAR=.34;
	EMISSION=portal_gain*(radiance+vec3(.129,.685,.751)*(.216*girdle+.037));
}

