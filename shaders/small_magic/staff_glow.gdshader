// Small Magic v2.2.1 src/staff.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
instance uniform vec4 tint : source_color = vec4(.35,.83,1.,1.);
instance uniform float uPower = 1.0;
instance uniform float radius = .13;
void vertex(){
	vec4 mv=MODELVIEW_MATRIX[3];
	mv.xy+=VERTEX.xy*radius*length(MODEL_MATRIX[0].xyz);
	POSITION=PROJECTION_MATRIX*mv;
}
void fragment(){
	float r=length(UV*2.-1.);
	ALBEDO=tint.rgb*uPower*(exp(-r*r*7.)*.5+exp(-r*r*60.)*.6)*(1.-smoothstep(.8,1.,r));
	ALPHA=1.;
}
