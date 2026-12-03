// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
#include "res://shaders/small_magic/sigil.gdshaderinc"
instance uniform float uOn;
instance uniform float uNow;
void fragment(){
    vec2 vUv = vec2(UV.x,1.0-UV.y);
    // three bands of runes going round it, each the other way from the last, fainter the higher
        float I = 1.0 - smoothstep(0.0, 0.012, vUv.y);
        for (int b = 0; b < 3; b++) {
          float fb = float(b), y0 = 0.06 + fb * 0.27, k = vUv.x * (48.0 - fb * 8.0) + uNow * (0.8 + 0.3 * fb) * (mod(fb, 2.0) * 2.0 - 1.0);
          I += sgGlyph(floor(k) * 3.0 + fb * 7.0, vec2(fract(k) * 1.25 - 0.125, (vUv.y - y0) / 0.17)) * (0.6 + 0.4 * sin(uNow * 3.0 + floor(k) * 2.4)) * (1.0 - 0.28 * fb);
          I += (1.0 - smoothstep(0.0, 0.005, abs(vUv.y - y0 + 0.022))) * 0.45 * (1.0 - 0.28 * fb);
        }
        ALBEDO = (vec3(2.6, 0.6, 0.1) * I * pow(clamp(1.0 - vUv.y, 0.0, 1.0), 1.3) * uOn); ALPHA=1.0;
      }
