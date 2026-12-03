// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_front, depth_test_disabled, depth_draw_never, blend_premul_alpha;
#include "res://shaders/small_magic/noise.gdshaderinc"

const vec3 uSun = vec3(-0.501,0.56,-0.66);
const vec3 uSunCol = vec3(1.22,1.063,0.787);
const vec3 uSkyCol = vec3(0.145,0.207,0.72);
uniform sampler2D scene_depth : hint_depth_texture, repeat_disable, filter_nearest;
varying vec3 vW;
varying float proxy_depth;
varying flat vec3 cameraPosition;
void vertex(){
    vW=VERTEX;
    proxy_depth=-(MODELVIEW_MATRIX*vec4(VERTEX,1.0)).z;
    cameraPosition=(inverse(MODELVIEW_MATRIX)*vec4(0.0,0.0,0.0,1.0)).xyz;
}
const vec3 uC = vec3(0.0);
uniform vec4 uBall;
void fragment(){
float R = uBall.x, H = uBall.y, age = uBall.z;
          vec3 ro = cameraPosition, rd = normalize(vW - ro);
          float top = H + R * 1.25, Rb = max(R * 1.75, top * 0.5 + 0.5);
          vec3 oc = ro - (uC + vec3(0.0, top * 0.5, 0.0));
          float b = dot(oc, rd), h = b * b - (dot(oc, oc) - Rb * Rb);
          if (h < 0.0) discard;
          h = sqrt(h);
          float t0 = max(-b - h, 0.0), t1 = -b + h;
          float depth = texture(scene_depth, SCREEN_UV).r;
    vec4 scene_view = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, depth * (1.0 - CLIP_SPACE_FAR) + CLIP_SPACE_FAR, 1.0);
    t1 = min(t1, (-scene_view.z / scene_view.w) * length(vW-ro) / max(proxy_depth, 1e-4));
    if (t1 <= t0) discard;
          const int N = 36;
          float dt = (t1 - t0) / float(N), j = fract(sin(dot(FRAGCOORD.xy, vec2(12.9898, 78.233))) * 43758.5453);
          // how far it has turned from a ball into a cap on a stem; how hot it still is; and, at the very first, smooth
          float m = smoothstep(0.5, 2.6, age), hot = exp(-age * 0.33), calm = smoothstep(0.0, 0.4, age);
          vec3 cc = uC + vec3(0.0, H, 0.0), col = vec3(0.0); float A = 0.0;
          for (int i = 0; i < N; i++) {
            vec3 p = ro + rd * (t0 + (float(i) + j) * dt);
            if (p.y < uC.y - 0.3) continue;
            vec3 q = (p - cc) / R; float rad = length(q.xz);
            // the cap: a ball, pressed flatter as it climbs, and hollowed underneath so that its rim rolls under
            float cap = 1.0 - length(q * vec3(1.0, 1.0 + 0.45 * m, 1.0));
            cap -= m * 0.9 * smoothstep(-0.05, -0.6, q.y) * (1.0 - smoothstep(0.25, 0.85, rad));
            // the stem: from the ground up into the cap, flared at its foot
            vec3 s = p - uC; float sr = R * (0.2 + 0.3 * exp(-s.y / (R * 0.35)));
            float d = max(cap, (1.0 - length(s.xz) / sr) * step(s.y, H) * m * 0.7);
            if (d < -0.5) continue;
            // it boils: big rolls of it, and smaller ones on those, all going up through it
            float n1 = aNoise3(q * 2.1 + vec3(0.0, -age * 0.45, 0.0)), n2 = aNoise3(q * 5.2 + vec3(1.7, -age * 0.8, 4.1));
            float dd = d + ((n1 - 0.5) * 0.6 + (n2 - 0.5) * 0.25) * calm;
            if (dd <= 0.0) continue;
            // hot in its depths and in the cracks of its crust, which darkens as it cools
            // (and where it turns away from the eye it is seen through more of its crust: that is what makes it round)
            float facing = dot(normalize(q + vec3(0.0, 0.3, 0.0)), -rd);
            float temp = clamp(0.5 + dd * 1.3 + ((n2 - 0.5) * 1.5 + (n1 - 0.5) * 0.8 + (aNoise3(q * 11.0 + vec3(3.1, -age * 1.3, 0.7)) - 0.5) * 0.7) * calm + 0.3 * (facing - 0.55) + 0.12 * q.y, 0.0, 1.3) * hot + (1.0 - calm);
            vec3 c = mix(vec3(0.045, 0.03, 0.04), vec3(0.34, 0.29, 0.31), clamp(0.45 + 0.4 * q.y + (n1 - 0.5) * 0.8, 0.0, 1.0)) * (uSunCol * 0.8 + uSkyCol * 0.4);
            c += vec3(1.0, 0.32, 0.05) * hot * 0.5 * smoothstep(0.3, -0.9, q.y);
            // (painted in a few tones, as everything here is: smoke, a dull red, red, orange, and a white heart)
            c = mix(c, vec3(0.5, 0.035, 0.01), smoothstep(0.1, 0.13, temp));
            c = mix(c, vec3(1.6, 0.22, 0.03), smoothstep(0.25, 0.29, temp));
            c = mix(c, vec3(2.2, 1.0, 0.12), smoothstep(0.45, 0.5, temp));
            c = mix(c, vec3(3.4, 2.8, 1.5), smoothstep(0.7, 0.76, temp));
            float a = smoothstep(0.0, 0.1, dd) * min(1.0, dt / (0.2 * R));
            col += (1.0 - A) * a * c; A += (1.0 - A) * a;
            if (A > 0.985) break;
          }
          if (A < 0.004) discard;
          ALBEDO = col * uBall.w * 0.5; ALPHA = A * uBall.w * 0.5;
        }
