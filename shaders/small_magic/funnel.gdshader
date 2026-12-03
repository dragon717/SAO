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
const vec3 uBase = vec3(0.0);
uniform float uNow;
uniform vec4 uShape = vec4(34.0,2.1,13.0,1.0);
uniform vec4 uLean;
uniform float uOn = 1.0;
uniform float uSpout;
vec2 axis(float h) { return uLean.xy * pow(h, 1.6) + vec2(sin(h * 5.0 + uNow * 0.9), cos(h * 4.2 + uNow * 0.7)) * 1.4 * h * (1.0 - 0.3 * h); }
      void fragment() {
        float Ht = uShape.x;
        vec3 ro = cameraPosition, rd = normalize(vW - ro);
        // where the line of sight is inside an upright drum that holds all of it
        float Rb = uShape.z * 1.5 + length(uLean.xy) * 0.5 + 4.0;
        vec2 oc = ro.xz - uBase.xz - uLean.xy * 0.5;
        float qa = dot(rd.xz, rd.xz), qb = dot(oc, rd.xz), qd = qb * qb - qa * (dot(oc, oc) - Rb * Rb);
        if (qd < 0.0 || qa < 1e-6) discard;
        qd = sqrt(qd);
        float t0 = max((-qb - qd) / qa, 0.0), t1 = (-qb + qd) / qa;
        if (abs(rd.y) > 1e-4) { float ya = (uBase.y - 4.0 - ro.y) / rd.y, yb = (uBase.y + Ht - ro.y) / rd.y; t0 = max(t0, min(ya, yb)); t1 = min(t1, max(ya, yb)); }
        float depth = texture(scene_depth, SCREEN_UV).r;
    vec4 scene_view = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, depth * (1.0 - CLIP_SPACE_FAR) + CLIP_SPACE_FAR, 1.0);
    t1 = min(t1, (-scene_view.z / scene_view.w) * length(vW-ro) / max(proxy_depth, 1e-4));
    if (t1 <= t0) discard;
        // (each line of sight starts a different part of a step in: with none of that, or too little, the steps show as rings)
        float ign = fract(52.9829189 * fract(dot(FRAGCOORD.xy, vec2(0.06711056, 0.00583715))));
        // it is walked up to in strides no longer than it can be away (it widens upward and bends, so a line of sight that climbs must allow for that), and through in steps as fine as it is narrow there
        float across = max(length(rd.xz), 0.05), climb = 1.3 * abs(rd.y), t = t0, tip = 1.0 - uShape.w, fireH = uLean.z * 1.25, in0 = 0.0;
        vec3 col = vec3(0.0); float A = 0.0;
        for (int i = 0; i < 72; i++) {
          if (t > t1) break;
          vec3 p = ro + rd * t;
          float h = (p.y - uBase.y) / Ht;
          // (once it stands it has no flat foot: it goes on down to the ground, wherever the ground is there)
          float stood = smoothstep(0.9, 1.0, uShape.w), low = mix(tip - 0.03, -4.0 / Ht, stood);
          if (h < low) { t += max(0.15, (low - h) * Ht / max(abs(rd.y), 0.05) * 0.9); continue; }
          float taper = max(smoothstep(tip - 0.03, tip + 0.16, h), stood);
          float R = (uShape.y + (uShape.z - uShape.y) * pow(clamp(h, 0.0, 1.0), 1.8)) * (0.15 + 0.85 * taper);
          // where it stands on the ground it throws up a skirt of what lies there
          R += uShape.y * 1.7 * pow(max(0.0, 1.0 - max(h, 0.0) / 0.13), 2.0) * stood;
          vec2 q = p.xz - uBase.xz - axis(clamp(h, 0.0, 1.0)); float rr = length(q), Rout = R * 1.5;
          if (rr > Rout) { t += max(0.1, (rr - Rout) / (across + climb) * 0.9); continue; }
          float ds = clamp(R * 0.1, 0.14, 1.0);
          if (in0 < 0.5) { in0 = 1.0; t += ds * ign; continue; }
          // It goes round, and what is in it is drawn out along the way it goes and upward: so it is looked up by how far
          // round and how high, the two wound together, and pushed about by a slower turning of the same.
          // (it turns at one rate at every height: were it to turn faster low down than high up, what is drawn on it would be wound tighter with every
          // second that passes, into rings as fine as hairs)
          float ang = atan(q.y, q.x) - uNow * 2.6 + p.y * 0.42 + rr * 0.35;
          vec2 cs = vec2(cos(ang), sin(ang));
          float wv = aNoise3(vec3(cs * 1.1 + 9.0, p.y * 0.11 - uNow * 0.45));
          float n1 = aNoise3(vec3(cs * 1.6 + wv * 1.3, p.y * 0.085 - uNow * 0.65 + rr * 0.12));
          float n2 = aNoise3(vec3(cs * 4.4 + 4.0 + wv * 2.0, p.y * 0.5 - uNow * 2.0));
          float n = n1 * 0.6 + n2 * 0.4, edge = R * (0.8 + 0.5 * n);
          // thick at its heart (a little hollow down the very middle), thinning to nothing across the outer half; and outside that a sleeve of mist, in rags
          float dens = (1.0 - smoothstep(edge * 0.62, edge, rr)) * (0.6 + 0.4 * smoothstep(0.0, R * 0.4, rr));
          dens += 0.1 * (1.0 - smoothstep(R * 0.95, Rout, rr)) * smoothstep(0.42, 0.75, n2 * 0.6 + wv * 0.4);
          // Its foot is lost in what it raises: it thins toward the ground, raggedly (here it is solid from knee height, there from head height), and is nothing under it.
          float up = p.y - uBase.y;
          if (up < -0.4) break;
          // (and round the foot, low and wide, the dust it has thrown out: in rags, turning with it)
          float low2 = 1.0 - smoothstep(0.4, 4.0 + 3.0 * wv, up);
          dens += 0.34 * stood * low2 * (1.0 - smoothstep(R * 0.5, Rout, rr)) * smoothstep(0.3, 0.72, n2 * 0.55 + n1 * 0.45);
          dens *= smoothstep(0.0, 1.1 + 3.4 * n1 + 1.6 * n2, up) * (0.4 + 0.6 * smoothstep(0.0, 5.0, up));
          if (dens < 0.004) { t += ds; continue; }
          float a = 1.0 - exp(-dens * ds * 7.0 / max(R * 0.34, 0.6));
          // lit on the side the sun is, and darker the deeper into it the eye has gone
          float tone = dot(normalize(vec3(q.x, -0.25 * rr, q.y)), uSun) * 0.75 + (n - 0.5) * 1.1 + 0.02 - A * 0.3;
          vec3 c = mix(vec3(0.03, 0.045, 0.1), vec3(0.13, 0.17, 0.27), smoothstep(-0.5, -0.12, tone));
          c = mix(c, vec3(0.36, 0.42, 0.52), smoothstep(-0.1, 0.25, tone));
          c = mix(c, vec3(0.9, 0.9, 0.86), smoothstep(0.3, 0.62, tone));
          c *= uSunCol * 0.72 + uSkyCol * 0.5;
          // dust at its foot; white where it has passed over frost or water
          c = mix(c, vec3(0.78, 0.66, 0.5) * (0.7 + 0.5 * n), max((1.0 - smoothstep(0.0, 0.2, h)) * 0.6, (1.0 - smoothstep(0.5, 6.0, up)) * mix(0.3, 0.85, smoothstep(R * 0.3, R * 0.85, rr))) * (1.0 - uSpout));
          c = mix(c, vec3(0.84, 0.93, 1.0) * (0.7 + 0.45 * n), max(uLean.w * 0.85, uSpout * 0.7 * (1.0 - smoothstep(0.1, 0.7, h))));
          // fire: drawn up into it from below, climbing as it takes more; above the fire it is smoke
          float burn = uLean.z * (1.0 - smoothstep(fireH - 0.3, fireH + 0.05, h + (n - 0.5) * 0.3));
          c = mix(c, c * vec3(0.4, 0.34, 0.34), uLean.z * 0.75);
          float temp = clamp((1.0 - rr / max(edge, 0.01)) * 1.0 + (n - 0.5) * 1.4 + 0.3 - A * 0.25, 0.0, 1.2);
          vec3 f = mix(vec3(0.45, 0.03, 0.01), vec3(1.5, 0.2, 0.03), smoothstep(0.12, 0.34, temp));
          f = mix(f, vec3(2.3, 0.95, 0.12), smoothstep(0.36, 0.62, temp));
          f = mix(f, vec3(3.4, 2.8, 1.5), smoothstep(0.7, 0.95, temp));
          c = mix(c, f, burn);
          col += (1.0 - A) * a * c; A += (1.0 - A) * a;
          if (A > 0.985) break;
          t += ds;
        }
        if (A < 0.004) discard;
        ALBEDO = col * uOn; ALPHA = A * uOn;
      }
