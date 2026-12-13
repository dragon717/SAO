shader_type spatial;
render_mode cull_disabled, unshaded, depth_draw_never, shadows_disabled;
uniform float age;
uniform float size;
uniform float gold;
uniform sampler2D field : repeat_enable, filter_linear_mipmap;
varying float foam;
varying float along;
varying float life;
void vertex(){
	float a=UV.x*6.283185;
	float s=UV.y;
	float arc=sin(7.*a+.53)+sin(13.*a+1.76)*.67+.55*sin(19.*a-.16);
	float phase=clamp(age*.88-.026*arc,0.,1.);
	float r=size*((.26+phase)*(.81+.12*s)+.047*arc+.08*s*s);
	float splash=max(.0,4.65*phase*(1.-phase));
	float h=.06+s*s*splash*(1.73+1.06*arc+.65*sin(6.*a+3.21));
	h+=s*.32+.13*sin(a*18.+s+age*5.)+sin(s*3.14159)*.69*splash;
	VERTEX=vec3(cos(a)*r,h,sin(a)*r);
	foam=arc;
	along=s;
	life=smoothstep(.0,.061,phase)*(1.-smoothstep(.58,1.,phase));
}
void fragment(){
	float n=texture(field,vec2(UV.x*7.,along*.49-age*.41)).r;
	vec3 sea=mix(vec3(.02,.204,.563),vec3(.87,.305,.013),gold);
	vec3 shallow=mix(vec3(.04,.683,.89),vec3(1.21,.745,.026),gold);
	vec3 white=mix(vec3(.88,1.1,1.3),vec3(1.5,1.37,.6),gold);
	float crest=smoothstep(.53,.58,along*.33+n*.68);
	ALBEDO=mix(mix(sea,shallow,smoothstep(.28,.49,n)),white,crest);
	ALPHA=life*(.45+.41*crest)*smoothstep(.0,.085,along)*smoothstep(.058,.39,n+foam*.084);
}
