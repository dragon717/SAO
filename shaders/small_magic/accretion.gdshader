// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_opaque;
#include "res://shaders/small_magic/noise.gdshaderinc"
uniform float uAge;
uniform float uOn = 1.0;
varying flat vec3 eye_local;
void vertex(){ eye_local=(inverse(MODELVIEW_MATRIX)*vec4(0.,0.,0.,1.)).xyz; }
void fragment() {vec3 vL=vec3((UV.x-0.5)*8.8,0.0,(UV.y-0.5)*8.8);
float r = length(vL.xz), u =(r - 1.35) / 3.05;
       if (u < 0.0 || u > 1.0) discard;
       // it turns faster the nearer in, so what is in it slides past what is beside it and is drawn out round the hole
       float a = atan(vL.z, vL.x) + uAge * 3.2 / pow(r, 1.5);
       vec2 ring = vec2(cos(a), sin(a));
       float n = aNoise3(vec3(ring * 1.3, r * 2.2)) * 0.5 + aNoise3(vec3(ring * 3.1 + 5.0, r * 5.0)) * 0.32 + aNoise3(vec3(ring * 7.0 + 9.0, r * 11.0)) * 0.18;
       // the side that comes toward the eye is the brighter
       float toward = 1.0 + 0.35 * dot(normalize(vec3(-vL.z, 0.0, vL.x)), normalize(eye_local - vL));
       // hottest at its inner edge, and dying outward in streaks
       float t = (1.0 - u) * (0.28 + 1.45 * n) * toward;
       // painted in a few tones: white at its inner edge, then gold, rose, and violet where it thins to nothing
       vec3 c = mix(vec3(0.16, 0.05, 0.62), vec3(0.75, 0.22, 1.5), smoothstep(0.2, 0.26, t));
       c = mix(c, vec3(2.8, 1.5, 0.45), smoothstep(0.36, 0.43, t));
       c = mix(c, vec3(4.4, 4.0, 3.4), smoothstep(0.62, 0.72, t));
       float alpha = smoothstep(0.1, 0.17, t) * smoothstep(0.0, 0.04, u) * uOn;
       if (alpha < 0.03) discard;
       ALBEDO=c; ALPHA=alpha; ALPHA_SCISSOR_THRESHOLD=.13;
     }
