shader_type spatial;
uniform vec4 base : source_color = vec4(1.);
uniform int surface_kind = 0;
varying vec3 local_p;varying vec3 local_n;
float hash(vec3 p){p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
float grain(vec3 p){vec3 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),u.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),u.x),u.y),mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),u.x),mix(hash(i+vec3(0,1,1)),hash(i+1.),u.x),u.y),u.z);}
void vertex(){local_p=VERTEX;local_n=NORMAL;}
void fragment(){
	float broad=grain(local_p*2.6),fine=grain(local_p*18.);
	float detail=broad*.58+fine*.42;
	vec3 c=base.rgb*mix(.82,1.03,detail);
	if(surface_kind==0){c=mix(c,vec3(.32,.37,.24),smoothstep(.50,.81,detail)*.24);}
	if(surface_kind==1){c*=.77+.25*grain(vec3(local_p.x*28.,local_p.y*2.,local_p.z*18.)+broad*.9);}
	if(surface_kind==2){
		vec2 uv=local_p.zx*vec2(3.6,3.3);
		uv.x+=mod(floor(uv.y),2.)*.5;
		vec2 cell=fract(uv);float seam=min(min(cell.x,1.-cell.x),min(cell.y,1.-cell.y));
		c*=mix(.72,1.0,smoothstep(.012,.055,seam));
	}
	ALBEDO=c;ROUGHNESS=.94;SPECULAR=.14;
}
