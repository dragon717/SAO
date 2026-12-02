shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_always, blend_add;

// The visionOS compositor treats reverse-Z zero as missing content. Put the virtual
// sky just in front of the far plane without repainting the existing sky color.
void vertex() {
	POSITION = vec4(VERTEX.xy, 0.00000001, 1.0);
}
void fragment() {
	ALBEDO = vec3(0.0);
	ALPHA = 1.0;
}
