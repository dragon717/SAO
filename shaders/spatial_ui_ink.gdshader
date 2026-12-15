shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_test_disabled, depth_draw_always;

uniform sampler2D ui_texture : source_color, filter_linear, repeat_disable;

void fragment() {
	vec2 dx=dFdx(UV), dy=dFdy(UV);
	vec4 ink;
	// When one eye pixel spans several canvas texels, resolve coverage
	// before unpremultiplying so thin strokes do not blink in and out.
	if(max(length(dx),length(dy))*720.>1.25){
		vec2 a=.245*(dx+dy), b=.245*(dx-dy);
		ink=.25*(texture(ui_texture,UV+a)+texture(ui_texture,UV-a)
			+texture(ui_texture,UV+b)+texture(ui_texture,UV-b));
		ink.rgb=min(vec3(ink.a),ink.rgb*1.44);
	}else{
		ink=texture(ui_texture,UV);
	}
	if (ink.a < 0.015) { discard; }
	// The transparent canvas accumulates premultiplied color. Undo it for mix blending.
	ALBEDO = clamp(ink.rgb / max(ink.a, 0.015), vec3(0.0), vec3(1.0));
	ALPHA = ink.a;
}
