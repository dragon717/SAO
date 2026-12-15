shader_type spatial;
render_mode cull_disabled,unshaded,fog_disabled;
uniform sampler2D inside_view : filter_linear, repeat_disable;
uniform float arch=0.;
uniform float evening=0.;
uniform float transmission=0.;
uniform vec2 coverage=vec2(1.);
uniform bool door=false;
void fragment(){
	vec2 q=vec2(1.-UV.x,UV.y);
	if(q.y<arch*(1.-sqrt(max(0.,1.-4.*(q.x-.5)*(q.x-.5)))))discard;
	float edge=min(min(q.x,1.-q.x),min(q.y,1.-q.y));
	float cloud=smoothstep(.09,.938,1.-q.y+.047*sin(13.*q.x));
	vec3 dark=mix(vec3(.012,.023,.039),vec3(.051,.077,.088),cloud);
	vec3 lamp=vec3(.69,.291,.095)*(.63+.341*q.y);
	vec3 fallback=door?vec3(.042,.019,.012):mix(dark,lamp,evening);
	vec3 view=fallback;
	if(transmission>.001)view=texture(inside_view,vec2(.5)+(q-vec2(.5))*coverage).rgb;
	vec3 light=mix(fallback,view,transmission);
	ALBEDO=light*(.4+.6*smoothstep(.0,.036,edge));
}
