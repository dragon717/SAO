// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_premul_alpha;
#include "res://shaders/small_magic/sigil.gdshaderinc"
instance uniform float uOn = 1.0;
instance uniform float uWritten = 1.0;
instance uniform float uHands;
instance uniform float uSpin;
instance uniform float uGold;
instance uniform float uRipple;
instance uniform float uReal;
float hsh(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float nz(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(hsh(i), hsh(i + vec2(1.0, 0.0)), f.x), mix(hsh(i + vec2(0.0, 1.0)), hsh(i + vec2(1.0, 1.0)), f.x), f.y); }
float hand(vec2 c, float ang, float len, float w, float px) {
  vec2 d = vec2(cos(ang), sin(ang)); float along = dot(c, d), across = abs(dot(c, vec2(-d.y, d.x))), u = along / len;
  // a blade, with a lozenge near its point, a bar across it, and a ring for its tail
  float hw = w * (0.5 - 0.3 * clamp(u, 0.0, 1.0)) + w * 2.2 * max(0.0, 1.0 - abs(u - 0.74) / 0.09);
  float I = sgLine(across, hw, px) * step(0.0, along) * step(along, len);
  I = max(I, sgLine(abs(along - len * 0.52), w * 0.35, px) * step(across, w * 2.6));
  return max(I, sgLine(abs(length(c + d * len * 0.1) - w * 2.4), w * 0.4, px));
}
void fragment() {
  vec2 vC = (UV * 2.0 - 1.0) * vec2(1.0,-1.0);
    float r0 = length(vC);
  if (r0 > 1.0) discard;
  float a = atan(vC.y, vC.x), px = length(fwidth(vC)), I = 0.0;
  // (drawn by a hand, not turned on a lathe: its rings waver a little)
  float r = r0 + (nz(vec2(a * 9.0, 1.7)) - 0.5) * 0.007 + (nz(vec2(a * 31.0, 5.3)) - 0.5) * 0.003;
  // the rim: a heavy ring and a fine one, with the minutes between
  I += sgLine(abs(r - 0.985), 0.008, px) + sgLine(abs(r - 0.952), 0.004, px);
  float m60 = abs(fract(a / TAU * 60.0) - 0.5) * r * TAU / 60.0, m12 = abs(fract(a / TAU * 12.0) - 0.5) * r * TAU / 12.0;
  I += 0.8 * sgLine(m60, 0.0028, px) * step(0.93, r) * step(r, 0.952) + sgLine(m12, 0.007, px) * step(0.918, r) * step(r, 0.975);
  // a line of small script inside the rim, creeping the other way
  float angle_script = a - uSpin * 0.6, ks = floor(angle_script / TAU * 72.0), os = angle_script - (ks + 0.5) / 72.0 * TAU;
  I += 0.85 * sgGlyph(ks * 7.0 + 1.0, vec2(r * sin(os) / 0.05 * 0.5 + 0.5, (r * cos(os) - 0.868) / 0.045)) * step(0.865, r) * step(r, 0.916);
  I += 0.7 * sgLine(abs(r - 0.86), 0.0028, px);
  // the hours: twelve runes, each in a ring of its own, on a broken ring
  float ar = a + uSpin, k = floor(ar / TAU * 12.0), off = ar - (k + 0.5) / 12.0 * TAU;
  vec2 hc = vec2(r * sin(off), r * cos(off) - 0.772); float hd = length(hc);
  I += 1.15 * sgGlyph(k * 5.0 + 3.0, vec2(hc.x / 0.1 * 0.5 + 0.5, hc.y / 0.12 + 0.5));
  I += sgLine(abs(hd - 0.078), 0.0045, px) + 0.6 * sgLine(abs(hd - 0.092), 0.002, px);
  I += sgLine(abs(r - 0.772), 0.003, px) * step(0.1, hd) * step(0.3, fract(ar / TAU * 36.0 + 0.1));
  // a toothed ring, as of a wheel in a clock, turning
  float aw = a - uSpin * 2.0, tooth = step(0.5, fract(aw / TAU * 60.0));
  I += sgLine(abs(r - (0.668 + 0.014 * tooth)), 0.003, px) + sgLine(abs(fract(aw / TAU * 120.0 + 0.5) - 0.5) * r * TAU / 120.0, 0.0022, px) * step(0.668, r) * step(r, 0.682);
  I += 0.8 * sgLine(abs(r - 0.648), 0.0028, px);
  // its middle: the circle every spell of this staff is written with, of twelve sides
  if (r0 < 0.635) I += sigil(vC / 0.635, 12.0, uSpin * 2.0, uWritten, px / 0.635);
  // ink: it runs thin in places, and the light in it is not even, and moves
  float dry = smoothstep(0.16, 0.34, nz(vec2(a * 13.0 + floor(r0 * 50.0) * 3.1, r0 * 26.0)));
  I *= (0.5 + 0.5 * dry) * (0.8 + 0.4 * nz(vec2(a * 5.0 - uReal * 0.35, r0 * 9.0 + uReal * 0.2)));
  // (it is written from its rim inward)
  I *= smoothstep(0.0, 0.14, r0 - (1.0 - uWritten * 1.16));
  // the hands, last
  I = max(I, 1.5 * max(hand(vC, uHands, 0.6, 0.011, px), hand(vC, uHands / 12.0 + 2.2, 0.38, 0.014, px)) * smoothstep(0.75, 1.0, uWritten));
  // wound back: rings of light run in from the rim
  float rip = fract(uRipple), ring2 = fract(uRipple + 0.5);
  I += uGold * (0.55 * sgLine(abs(r0 - (1.0 - rip)), 0.006, px) * (1.0 - rip) + 0.55 * sgLine(abs(r0 - (1.0 - ring2)), 0.006, px) * (1.0 - ring2));
  vec3 gold = mix(vec3(1.0, 0.75, 0.34), vec3(1.0, 0.66, 0.22), uGold) * 1.25;
  vec3 col = gold * min(I, 1.3) + vec3(1.0, 0.95, 0.85) * max(I - 0.85, 0.0) * 0.5;
  // its dusk: deepest about its middle, gone at its rim
  float dusk = 0.62 * (1.0 - smoothstep(0.3, 1.0, r0)) * uOn;
  // (each stroke covers what is behind it, so that it is gold over bright cloud too, and not gold added to white)
  vec4 out_col = vec4(col * uOn + vec3(0.012, 0.014, 0.05) * dusk, max(dusk, min(I, 1.0) * 0.92 * uOn));
    ALBEDO = out_col.rgb; ALPHA = out_col.a;
}
