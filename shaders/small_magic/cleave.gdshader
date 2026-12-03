// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, blend_mix;
uniform sampler2D tRunes : filter_linear, repeat_disable;
instance uniform float uT;
instance uniform float uFade = 1.0;
instance uniform float uSeed = 1.0;
instance uniform float uFlare;
instance uniform float uSurge = -1.0;
instance uniform float uCount = 12.0;
void fragment(){vec2 vUv=vec2(UV.x,UV.y*2.0-1.0);float u=vUv.x,a=abs(vUv.y);
float body = mix(0.08, 1.0, smoothstep(0.0, 0.32, u)) * (1.0 - 0.3 * smoothstep(0.94, 1.0, u));
  float aa = a / max(body, 1e-3), ends = smoothstep(0.0, 0.02, u) * smoothstep(1.0, 0.99, u);
  // (bold: a heart of white light a third of its breadth, gold about that, and outside it a rim of shade, so that it
  // is read against a bright day as well as a dark wall. Beads of light run along it toward the staff's point.)
  float heart = 1.0 - smoothstep(0.1, 0.19, aa);
  float shimmer = 0.78 + 0.22 * sin(u * 80.0 - uT * 26.0 + uSeed) * sin(u * 27.0 + uT * 9.0);
  float bead = pow(0.5 + 0.5 * sin(u * 30.0 - uT * 34.0), 10.0);
  float glow = exp(-aa * aa * 5.5) * shimmer;
  vec3 col = mix(vec3(1.0, 0.7, 0.26), vec3(1.0, 0.96, 0.86), heart) * (1.1 + 1.6 * heart + 1.6 * bead * heart);
  float light = max(heart, glow * 0.62), shade = (1.0 - smoothstep(0.5, 1.0, aa)) * 0.6;
  // (let go: a charge runs the length of it. Where it has passed the seam is drawn thin and white hot; at its head it swells.)
  if (uSurge >= 0.0) {
    float behind = step(u, uSurge), head = exp(-(((u-uSurge)/0.06)*((u-uSurge)/0.06)));
    float wire = 1.0 - smoothstep(0.07, 0.13, aa);
    light = mix(light, max(wire, glow * 0.3), behind);
    col = mix(col, vec3(1.0, 0.98, 0.92) * 3.2, behind * wire);
    float lobe = head * exp(-aa * aa * 1.6);
    col += vec3(1.0, 0.92, 0.7) * 3.0 * lobe; light = max(light, lobe);
  }
  col = mix(vec3(0.055, 0.04, 0.12), col, clamp(light * 1.5, 0.0, 1.0));
  float alpha = max(light, shade) * ends;
  if (uFlare > 0.0) {
    // (runes, one after another along it, standing across it)
    float k = u * uCount, g = floor(k) * 5.0 + 3.0 + floor(uSeed);
    vec2 gv = vec2(fract(k) * 1.2 - 0.1, vUv.y * 0.62 + 0.5);
    float rune = (gv.x < 0.0 || gv.x > 1.0 || gv.y < 0.0 || gv.y > 1.0) ? 0.0 : texture(tRunes, (vec2(mod(mod(g, 32.0), 8.0), 3.0 - floor(mod(g, 32.0) / 8.0)) + gv) / vec2(8.0, 4.0)).r;
    rune *= step(u, uFlare * 1.05) * ends;
    col = mix(col, vec3(1.0, 0.95, 0.8) * 2.6, rune);
    alpha = max(alpha * (1.0 + uFlare), rune);
    col *= 1.0 + 0.8 * uFlare;
  }
  ALBEDO=col; ALPHA=min(alpha,1.0)*uFade;
}
