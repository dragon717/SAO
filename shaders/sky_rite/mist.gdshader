shader_type spatial;
render_mode cull_front, unshaded, blend_mix, fog_disabled, shadows_disabled, depth_draw_never, depth_test_disabled;
uniform sampler2D field : filter_linear_mipmap, repeat_enable;
uniform float age;
uniform float thickness;
uniform float halo;
void fragment() {
	vec3 eye=normalize((INV_VIEW_MATRIX * vec4(-VIEW,0.)).xyz);
	vec2 p=eye.xz*.46+eye.yy*vec2(.21,.37)+vec2(age*.043,.014*age);
	float n=texture(field,p).r*.65+texture(field,p.yx*1.88+age*.021).r*.35;
	vec3 fog=mix(vec3(.234,.407,.648),vec3(.912,.948,.981),smoothstep(.19,.703,n+.113*eye.y));
	float ink=smoothstep(.0,.63,thickness)*smoothstep(.0,.311,n-.79+thickness*1.1);
	ALBEDO=mix(fog,vec3(.065,.151,.237),halo);
	ALPHA=max(ink,smoothstep(.63,.911,thickness));
}
