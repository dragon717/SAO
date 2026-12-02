shader_type spatial;
render_mode specular_schlick_ggx;
uniform sampler2D strata : source_color, filter_linear_mipmap, repeat_disable;
uniform sampler2D field : filter_nearest, repeat_disable;
varying vec3 world_pos;
void vertex(){ world_pos=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz; }
void fragment(){
	vec2 p=world_pos.xz;
	float radius=length(p);
	float ring=floor(radius/.93);
	float count=max(8.,floor((ring+.5)*4.));
	vec2 tile=vec2(fract((atan(p.y,p.x)/6.283185+.5)*count+mod(ring,2.)*.5),fract(radius/.93));
	vec2 edge=min(tile,1.-tile);
	float joint=smoothstep(.006,.036,min(edge.x,edge.y));
	float grain=sin(dot(p,vec2(49.7,28.2)))*sin(p.y*32.)*.019;
	vec3 stone=mix(vec3(.43,.47,.48),vec3(.78,.77,.68),joint)+grain;
	float inlay=1.-smoothstep(.025,.065,min(abs(radius-3.5),abs(radius-9.3)));
	vec3 mineral=textureGrad(strata,vec2(.012)+fract(p*.61)*.476,dFdx(p)*.29,dFdy(p)*.29).rgb;
	stone*=.8+.37*dot(mineral,vec3(.21,.72,.07));
	stone=mix(stone,vec3(.51,.40,.22),inlay*.85);
	vec3 state=texture(field,(p+vec2(64.))/128.).rgb;
	ALBEDO=mix(mix(stone,vec3(.21,.17,.20),state.r*.84),vec3(.58,.83,.9),state.g*.8);
	ROUGHNESS=.76;
}
void light(){
	float h=dot(NORMAL,LIGHT)*.5+.5;
	float band=smoothstep(.39,.63,h);
	DIFFUSE_LIGHT+=ATTENUATION*LIGHT_COLOR*mix(vec3(.15,.20,.30),vec3(.94,.90,.78),band)/3.141593;
}
