shader_type spatial;
#include "res://shaders/element_optics.gdshaderinc"
uniform int paint_style=0;
uniform sampler2D surface_map : filter_linear, repeat_disable;
varying vec3 world;
varying float frost;
varying float porosity;

uniform sampler2D atlas : source_color, filter_linear_mipmap, repeat_disable;
uniform vec4 base : source_color = vec4(1.);
uniform int surface_kind = 0;
varying vec3 local_p;varying vec3 local_n;
void vertex(){world=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;local_p=VERTEX;local_n=NORMAL;}
void fragment(){
	vec3 n=abs(normalize(local_n));
	vec2 uv=n.y>max(n.x,n.z) ? local_p.xz : (n.z>n.x ? local_p.xy : local_p.zy);
	uv*=surface_kind==1 ? vec2(.73,.48) : vec2(.67);
	vec2 cell=surface_kind==1 ? vec2(1.,0.) : (surface_kind==2 ? vec2(0.,1.) : vec2(0.));
	vec3 tex=textureGrad(atlas,cell*.5+.012+fract(uv)*.476,dFdx(uv)*.476,dFdy(uv)*.476).rgb;
	float relief=dot(tex,vec3(.2126,.7152,.0722));
	vec3 c=base.rgb*clamp(.49+relief*(surface_kind==1 ? 4.8 : 1.22),.48,1.38);
	if(surface_kind==2){
		vec2 tiles=local_p.zx*vec2(3.6,3.3);
		tiles.x+=mod(floor(tiles.y),2.)*.5;
		vec2 joints=fract(tiles);float seam=min(min(joints.x,1.-joints.x),min(joints.y,1.-joints.y));
		c*=mix(.72,1.0,smoothstep(.012,.055,seam));
	}
	vec3 dx=dFdx(VERTEX),dy=dFdy(VERTEX);
	vec3 tangent=cross(dy,NORMAL),bitangent=cross(NORMAL,dx);
	float det=dot(dx,tangent);
	if(abs(det)>.0000001){
		NORMAL=normalize(abs(det)*NORMAL-sign(det)*.016*(dFdx(relief)*tangent+dFdy(relief)*bitangent));
	}
	vec3 raw=texture(surface_map,(world.xz+64.)/128.).rgb;
	float exposure=1.-smoothstep(1.35,3.8,world.y);
	vec4 effect=vec4(raw*exposure,1.);
	frost=effect.y;
	porosity=clamp(relief*.37,0.,.27);
	ALBEDO=c;
	if(dot(effect.xyz,vec3(1.))>.001){
		float grain=mineral(local_p);
		ALBEDO=element_tint(c,effect,grain);
		EMISSION=element_glow(effect,grain)*.54;
	}
	ROUGHNESS=.83+.12*relief-frost*.41;SPECULAR=.21;
}

void light(){
	float lambert=max(.0,dot(NORMAL,LIGHT));
	vec3 lit=vec3(lambert);
	if(LIGHT_IS_DIRECTIONAL || frost>.01){
		vec3 response=film_response(NORMAL,LIGHT,VIEW,max(porosity,frost));
		float shade=smoothstep(.08,.33,response.x);
		float band=mix(.09+.65*shade,response.x,paint_style==0?.45:(paint_style==1?.68:.97));
		lit=mix(lit,vec3(band)+response.y*vec3(.18,.38,.52),.32+.61*frost);
		SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*(frost*.21+.024)*response.z;
	}
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*lit/PI;
}
