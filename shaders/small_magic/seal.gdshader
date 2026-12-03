// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
#include "res://shaders/small_magic/sigil.gdshaderinc"

instance uniform float sides = 8.0;
instance uniform float turn = 0.0;
instance uniform float written = 1.0;
instance uniform float strength = 1.0;
instance uniform float white = 0.0;
instance uniform float inner_cut = 0.0;
instance uniform vec3 hue = vec3(2.8, 0.6, 0.1);
void fragment() {
    vec2 c = (UV * 2.0 - 1.0) * vec2(1.0, -1.0);
    float r = length(c);
    if (r > 1.0 || r < inner_cut || written <= 0.0) discard;
    float ink = sigil(c, sides, turn, written, max(length(fwidth(c)), 0.0001));
    vec3 tint = mix(hue, vec3(3.4, 3.0, 2.5), white);
    ALBEDO = tint * min(ink, 1.6) + vec3(1.6, 1.3, 0.9) * max(ink - 0.8, 0.0);
    ALBEDO += tint * (0.16 * exp(-((r - 0.94)*(r - 0.94)) * 400.0) + 0.045 * (1.0-r)) * smoothstep(0.0, 0.3, written);
    ALPHA = strength;
}
