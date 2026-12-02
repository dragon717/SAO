shader_type spatial;
uniform sampler2D atlas : source_color, filter_linear_mipmap, repeat_disable;
uniform vec4 base : source_color = vec4(1.);
uniform int surface_kind = 0;
varying vec3 local_p;varying vec3 local_n;
void vertex(){local_p=VERTEX;local_n=NORMAL;}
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
	ALBEDO=c;ROUGHNESS=.83+.12*relief;SPECULAR=.21;
}
