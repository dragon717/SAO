shader_type spatial;
render_mode cull_disabled,depth_draw_never,blend_mix,unshaded;
uniform float arch=0.;
uniform float evening=0.;
uniform float reveal=0.;
uniform float parting=0.;
void fragment(){
	vec2 xy=UV-.5;
	if(UV.y<arch*(1.-sqrt(max(0.,1.-4.*xy.x*xy.x))))discard;
	vec2 border=min(UV,vec2(1.)-UV);
	float e=1.-smoothstep(.0,.08,min(border.x,border.y));
	vec3 n=normalize(mat3(INV_VIEW_MATRIX)*NORMAL);
	vec3 d=reflect(-normalize(mat3(INV_VIEW_MATRIX)*VIEW),n);
	float sky=smoothstep(-.416,.37,d.y);
	vec3 c=mix(vec3(.142,.202,.218),vec3(.52,.76,.956),sky);
	float skim=smoothstep(.988,1.,sin(3.1*xy.x+5.9*xy.y+d.y*.61));
	vec3 tint=mix(c+skim*.082,vec3(.216,.118,.076),evening*.864);
	float rim=pow(1.-abs(dot(VIEW,NORMAL)),3.);
	ALBEDO=tint*(.982-.163*e)+.06*rim;
	ALPHA=clamp(.64+.113*e+.161*rim-.171*reveal-.307*parting,.077,.88);
}
