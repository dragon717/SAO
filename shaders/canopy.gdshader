shader_type spatial;
varying vec3 wp;varying vec3 local_normal;varying vec3 tint;
float hash(vec3 p){return fract(sin(dot(p,vec3(27.19,41.94,89.35)))*3456.72);}
float noise3(vec3 p){
	vec3 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
	return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),u.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),u.x),u.y),
	mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),u.x),mix(hash(i+vec3(0,1,1)),hash(i+1.),u.x),u.y),u.z);
}
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;local_normal=NORMAL;tint=COLOR.rgb;VERTEX+=NORMAL*(noise3(wp*1.6)-.5)*.19;
	VERTEX.xz+=vec2(.028,.014)*sin(wp.z*.49+wp.x*.31+TIME*1.3)*smoothstep(-.5,.77,local_normal.y);}
void fragment(){
	float l=noise3(wp*1.23)*.58+noise3(wp*3.2)*.29+noise3(wp*8.1)*.13;
	vec3 leaf=tint*mix(.64,1.07,smoothstep(.22,.72,l));
	ALBEDO=mix(leaf,vec3(.50,.62,.27),smoothstep(.55,.76,l)*smoothstep(-.3,.8,local_normal.y)*.45);
	BACKLIGHT=ALBEDO*.19;ROUGHNESS=.96;SPECULAR=.14;
}
