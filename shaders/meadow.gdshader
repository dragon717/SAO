shader_type spatial;
uniform sampler2D field : filter_nearest, repeat_disable;
varying vec3 wp;
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise2(vec2 p){vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);}
void fragment(){
	float n=noise2(wp.xz*.65)*.48+noise2(wp.xz*.16)*.35+noise2(wp.xz*4.2)*.17;
	float path=min(abs(wp.x-1.8*sin(wp.z*.14)),abs(wp.z+4.+1.35*sin(.26*wp.x)));
	float trail=1.-smoothstep(.82,1.49,path+(n-.5)*1.35);
	float water=abs(wp.x-(13.+2.8*sin(wp.z*.13)));
	vec3 base=mix(vec3(.14,.28,.055),vec3(.44,.62,.15),n);
	base=mix(base,mix(vec3(.44,.29,.15),vec3(.64,.49,.28),n),trail);
	base=mix(vec3(.28,.32,.22),base,smoothstep(2.3,3.4,water));
	vec4 state=texture(field,(wp.xz+64.)/128.);
	base=mix(base,vec3(.083,.064,.052),state.r*.96);
	base=mix(base,vec3(.65,.83,.89),state.g*.86);
	base=mix(base,vec3(.31,.58,.135),state.b*.62);
	ALBEDO=base;ROUGHNESS=.95;
}
