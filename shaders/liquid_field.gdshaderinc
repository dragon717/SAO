// Geometry is expressed in the same 1280 x 720 design coordinates as the input map.
const int MAX_PANES = 32;
uniform int glass_variant = 0;
uniform int pane_count = 0;
uniform vec4 pane_bounds[32]; // center xy, half extent zw
uniform vec4 pane_style[32]; // corner radius, amber accent, focus, unused
uniform vec2 focus_point = vec2(-10000.0);

float rounded_box(vec2 p, vec2 extent, float radius) {
	vec2 q = abs(p) - extent + vec2(radius);
	return length(max(q, vec2(0.0))) + min(max(q.x,q.y),0.0) - radius;
}

vec4 glass_field(vec2 p) {
	float distance_to_union = 10000.0;
	float edge = 0.0;
	float accent = 0.0;
	float focus = 0.0;
	for (int i = 0; i < pane_count; i++) {
		vec4 box = pane_bounds[i];
		vec3 style = pane_style[i].xyz;
		vec2 local = p - box.xy;
		float proximity = exp(-length(p-focus_point)*0.032);
		float d = rounded_box(local,box.zw,style.x) - style.z*proximity*1.6;
		float join = max(5.5-abs(distance_to_union-d),0.0);
		distance_to_union = min(distance_to_union,d)-join*join/22.0;
		edge=max(edge,exp(-abs(d+1.1)*0.91));
		float coverage=1.0-smoothstep(-1.0,1.0,d);
		accent=max(accent,style.y*coverage);
		focus=max(focus,style.z*coverage*proximity);
	}
	return vec4(distance_to_union,edge,accent,focus);
}

float lens_shift(float d){
	float width=glass_variant==2 ? 15. : (glass_variant==1 ? 7. : 9.);
	float depth=glass_variant==2 ? 21. : (glass_variant==1 ? 5. : 10.);
	return exp(-abs(d+width*.38)/width)*depth;
}
vec3 optical_glass(vec3 scene,vec4 field,vec2 normal) {
	float rim=field.y*(.18+.82*max(0.,dot(normal,normalize(vec2(-.46,-.88)))));
	vec3 tint=mix(vec3(.79,.88,.90),vec3(.92,.65,.25),field.z);
	float tint_amount=(glass_variant==1 ? .065 : .018)+field.z*.10;
	return mix(scene,tint,tint_amount)+vec3(.88,.92,.96)*(rim*.43+field.w*.032);
}

vec2 glass_normal(float d) {
	vec2 g=vec2(dFdx(d),dFdy(d));
	return g/max(length(g),.001);
}
