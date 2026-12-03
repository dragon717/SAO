// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, blend_mix;
#include "res://shaders/small_magic/noise.gdshaderinc"
uniform float uNow;
uniform float uOn;
uniform float uFire;
uniform float uFlash;
uniform float uGrown;
const vec3 uSunCol = vec3(1.22,1.063,0.787), uSkyCol = vec3(0.145,0.207,0.72);
void fragment(){vec2 vC=UV*2.0-1.0; float r=length(vC);
if (r > 1.0) discard;
  // arms of it wind in toward the middle, and the whole turns
  float a = atan(vC.y, vC.x) - uNow * 0.3 + r * 5.0;
  vec2 cs = vec2(cos(a), sin(a));
  float n = aNoise3(vec3(cs * 1.5, r * 5.0)) * 0.5 + aNoise3(vec3(cs * 3.4 + 3.0, r * 11.0 - uNow * 0.12)) * 0.3 + aNoise(vC * 13.0 + uNow * 0.06) * 0.2;
  // thick in the middle, torn at the rim; it grows outward as it gathers
  float reach = uGrown * 1.05, cover = smoothstep(0.0, 0.14, n + (reach - r) * 1.6 - 0.45);
  // slate, darker in its folds, paler where it thins; lit from below by fire, and from within
  vec3 c = mix(vec3(0.07, 0.09, 0.16), vec3(0.2, 0.25, 0.36), smoothstep(0.36, 0.54, n));
  c = mix(c, vec3(0.42, 0.47, 0.57), smoothstep(0.56, 0.74, n));
  c *= uSunCol * 0.6 + uSkyCol * 0.6;
  c += vec3(1.9, 0.6, 0.1) * uFire * (1.0 - smoothstep(0.0, 0.55, r)) * (0.3 + 0.7 * n);
  c += vec3(0.9, 1.0, 1.7) * uFlash * smoothstep(0.4, 0.8, n) * (1.0 - r) * 1.6;
  float alpha = cover * (1.0 - smoothstep(0.85, 1.0, r)) * uOn;
  if (alpha < 0.01) discard;
  ALBEDO=c; ALPHA=alpha;
}
