// Small Magic v2.2.1 src/staff.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled;
instance uniform vec4 tint : source_color = vec4(.35,.83,1.,1.);
instance uniform float uPower = 1.0;
instance uniform float uNow = 0.0;
varying vec3 vRest;
varying vec3 vView;
varying flat vec3 uSunV;
varying vec3 vN;
varying flat vec3 uHeart;
const float uShade=1.0;
const vec3 uSunCol=vec3(1.22,1.063,.787);
const vec3 uSkyCol=vec3(.145,.207,.72);
void vertex(){vRest=VERTEX; vView=(MODELVIEW_MATRIX*vec4(VERTEX,1.)).xyz; uSunV=normalize((VIEW_MATRIX*vec4(-.5,.56,-.66,0.)).xyz);vN=normalize(MODELVIEW_NORMAL_MATRIX*NORMAL); uHeart=(MODELVIEW_MATRIX*vec4(.002,.198,0.,1.)).xyz;}
float h1(float n){ return fract(sin(n * 127.1) * 43758.5453); }
      void fragment() {
        vec3 vTint=COLOR.rgb, vCoil=vec3(UV,UV2.x), uGlow=tint.rgb; float vKind=UV2.y;
        vec3 N = normalize(vN), alb = vTint, lit = vec3(0.0);
        // how far round the piece this is (in turns), and how far along it (m)
        float th = atan(vCoil.y, vCoil.x) / 6.2832, s = vCoil.z, spec = 0.0;
        if (vKind < 0.5) {
          // Old wood, grown with a twist in it. Its grain runs along it in long lines that wander: dark in the furrow, with a
          // pale edge beside each where it is worn. Broader bands of two browns. Here and there a knot the grain goes round.
          float tw = th + s * 0.9;
          float cell = floor(s / 0.19), ks = (cell + 0.3 + 0.4 * h1(cell)) * 0.19, ka = h1(cell + 9.0), has = step(0.35, h1(cell + 4.0));
          vec2 kd = vec2((fract(tw - ka + 0.5) - 0.5) * 0.13, s - ks); float kr = length(kd * vec2(1.0, 0.75)), knot = (1.0 - smoothstep(0.004, 0.02, kr)) * has;
          alb = mix(alb, vTint * 0.42, (1.0 - smoothstep(0.003, 0.008, kr)) * has);
          alb *= 1.0 - 0.3 * knot * (0.5 + 0.5 * sin(kr * 1400.0));
          float g1 = sin(tw * 6.2832 * 9.0 + sin(s * 34.0) * 1.1 + sin(s * 7.0 + tw * 12.0) * 1.6 + knot * 5.0);
          float g2 = sin(tw * 6.2832 * 23.0 + sin(s * 61.0) * 1.3 + 2.0);
          alb *= 0.86 + 0.2 * smoothstep(-0.3, 0.7, sin(tw * 6.2832 * 3.0 + sin(s * 11.0) * 2.0)) + 0.05 * g2;
          float furrow = smoothstep(0.72, 0.95, g1);
          alb = mix(alb, vTint * 0.42, furrow * 0.85);
          alb += vTint * 0.3 * smoothstep(0.35, 0.7, g1) * (1.0 - furrow);
          // A channel is cut into it that winds up it once and again, and the crystal's light runs up the channel to the crystal.
          float mask = smoothstep(-0.37, -0.33, vRest.y) * (1.0 - smoothstep(-0.16, -0.15, vRest.y) * (1.0 - smoothstep(-0.07, -0.06, vRest.y)));
          float ch = abs(fract(th + s * 4.6) - 0.5), cut = (1.0 - smoothstep(0.035, 0.06, ch)) * mask, core = (1.0 - smoothstep(0.0, 0.03, ch)) * mask;
          alb = mix(alb, vTint * 0.28, cut);
          lit = uGlow * core * uPower * (0.55 + 0.75 * pow(0.5 + 0.5 * sin(s * 26.0 - uNow * 3.2), 3.0));
          // small marks cut beside it, like tallies
          float tk = fract(s * 46.0), tm = step(0.42, tk) * step(tk, 0.58) * step(0.075, ch) * step(ch, 0.12) * mask * step(0.5, h1(floor(s * 46.0)));
          alb = mix(alb, vTint * 0.35, tm); lit += uGlow * tm * uPower * 0.25;
        } else if (vKind < 1.5) {
          // leather, wound round: a line at each turn, and a line of stitches up it
          float turn = fract(s * 40.0 + th);
          alb *= 0.74 + 0.32 * smoothstep(0.04, 0.16, turn) * (1.0 - 0.6 * smoothstep(0.86, 1.0, turn));
          alb *= 0.92 + 0.1 * sin(th * 6.2832 * 40.0 + s * 300.0);
          float st = abs(fract(th + 0.25) - 0.5);
          alb = mix(alb, vec3(0.8, 0.7, 0.5), (1.0 - smoothstep(0.004, 0.009, abs(st - 0.02))) * step(0.3, fract(s * 85.0)) * 0.85);
        } else if (vKind < 2.5) {
          // gold: darker in the lines engraved round it, and it shines
          float a = atan(vRest.z, vRest.x);
          alb *= 0.72 + 0.4 * smoothstep(-0.3, 0.5, sin(a * 18.0));
          spec = 1.0;
        } else if (vKind > 3.5) {
          // a leaf: lighter where it is turned to the sky
          alb *= 0.85 + 0.3 * smoothstep(0.0, 1.0, N.y * 0.5 + 0.5);
        }
        float sun = smoothstep(-0.1, 0.55, dot(N, uSunV)) * uShade;
        vec3 col = alb * (uSunCol * sun + uSkyCol * (0.75 + 0.6 * (N.y * 0.5 + 0.5)) + vec3(0.06, 0.07, 0.04));
        // (a light along its edges, as a painter puts on a round thing to turn it)
        col += alb * uSunCol * pow(1.0 - abs(dot(N, normalize(-vView))), 3.0) * 0.5 * uShade;
        vec3 R = reflect(normalize(vView), N);
        col += spec * (uSunCol * pow(max(dot(R, uSunV), 0.0), 16.0) * 1.3 * uShade + alb * uSkyCol * 0.5 * pow(max(R.y, 0.0), 2.0));
        // the crystal's light on what is round it
        float d = distance(vView, uHeart);
        col += alb * uGlow * uPower * (1.6 / (1.0 + 900.0 * d * d)) * (0.4 + 0.6 * max(dot(N, normalize(uHeart - vView)), 0.0)) * (1.0 + spec);
        ALBEDO=col+lit*1.6;
      }
