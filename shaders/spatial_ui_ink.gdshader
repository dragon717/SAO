shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_always;

uniform sampler2D ui_texture : source_color, filter_linear, repeat_disable;

void fragment() {
	vec4 ink = texture(ui_texture, UV);
	if (ink.a < 0.015) { discard; }
	// The transparent canvas accumulates premultiplied color. Undo it for mix blending.
	ALBEDO = clamp(ink.rgb / max(ink.a, 0.015), vec3(0.0), vec3(1.0));
	ALPHA = ink.a;
}
