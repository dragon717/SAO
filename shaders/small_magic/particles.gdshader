// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_premul_alpha;
#include "res://shaders/small_magic/noise.gdshaderinc"

vec3 fireCol(float hot) {
  vec3 c = mix(vec3(0.6, 0.03, 0.0), vec3(1.0, 0.24, 0.02), smoothstep(0.0, 0.32, hot));
  c = mix(c, vec3(1.0, 0.6, 0.1), smoothstep(0.28, 0.62, hot));
  c = mix(c, vec3(1.0, 0.92, 0.6), smoothstep(0.62, 0.98, hot));
  // (its heart is brighter than a screen can show: the page lets that glow)
  return c * (1.0 + 1.6 * hot * hot);
}

uniform sampler2D tRunes : filter_linear, repeat_disable;
const vec3 uSunCol = vec3(1.22,1.063,0.787), uSkyCol = vec3(0.145,0.207,0.72);
varying vec2 vC;
varying flat vec4 vB;
varying flat vec4 vCol;
void vertex(){
    vec3 origin=MODEL_MATRIX[3].xyz;
    vec3 velocity=MODEL_MATRIX[0].xyz;
    float radius=MODEL_MATRIX[1].y;
    vec4 mv=VIEW_MATRIX*vec4(origin,1.0);
    vec2 c=VERTEX.xy;
    vec4 iB=INSTANCE_CUSTOM;
 float kind = iB.z;
    if (kind > 4.5 && kind < 5.5) {
      // a line of air lies along the way it goes, in the world: one going away from the eye is seen going away
      vec3 al = normalize(velocity + vec3(0.0, 1e-4, 0.0)), sd = normalize(cross(al, INV_VIEW_MATRIX[3].xyz - origin) + vec3(1e-5, 0.0, 0.0));
      mv = VIEW_MATRIX * vec4(origin + (al * c.y * max(10.0, iB.w) + sd * c.x * 8.0) * radius, 1.0);
    } else if (kind > 0.5 && kind < 1.5) {
      // drawn out along the way it is going
      vec2 dir = (VIEW_MATRIX * vec4(velocity, 0.0)).xy; float sp = length(dir); dir = sp > 1e-4 ? dir / sp : vec2(0.0, 1.0);
      float stretch = 1.0 + min(sp * 0.07, 3.0);
      mv.xy += (dir * c.y * stretch + vec2(-dir.y, dir.x) * c.x) * radius;
    } else {
      float a = iB.w; mv.xy += vec2(cos(a) * c.x - sin(a) * c.y, sin(a) * c.x + cos(a) * c.y) * radius * (kind < 0.5 ? vec2(0.7, 1.25) : vec2(1.0));
    }

    vC=c; vB=iB; vCol=COLOR;
    POSITION=PROJECTION_MATRIX*mv;
}
void fragment(){
    if (vB.z==2.0 || vB.z==4.0) {

    float life = vB.x, seed = vB.y, kind = vB.z, r = length(vC), a; vec3 col;
    if (kind < 3.0) {
      // a puff: its edge is ragged, and is eaten inward as it thins
      float n = aNoise(vC * 1.7 + seed * 17.0 + vec2(0.0, -life * 0.7)) * 0.6 + aNoise(vC * 4.0 + seed * 5.0) * 0.4;
      a = (1.0 - smoothstep(0.3 - 0.25 * life, 1.0, r + (n - 0.5) * (0.6 + 0.6 * life))) * smoothstep(0.0, 0.1, life) * (1.0 - smoothstep(0.4, 1.0, life)) * vCol.a;
      // lit from above by the sun, blue underneath
      col = vCol.rgb * (uSunCol * (0.35 + 0.5 * smoothstep(-0.6, 0.8, vC.y + (n - 0.5))) + uSkyCol * 0.7) ;
    } else {
      // a leaf: pointed at both ends, seen now flat and now edge-on as it turns
      float flip = 0.25 + 0.75 * abs(sin(life * 9.0 + seed * 20.0));
      a = step(abs(vC.x) / flip, 0.62 * pow(max(1.0 - vC.y * vC.y, 0.0), 0.7)) * (1.0 - smoothstep(0.8, 1.0, life)) * vCol.a;
      col = vCol.rgb * (uSunCol * (0.5 + 0.5 * flip) + uSkyCol * 0.6);
    }
    if (a < 0.01) discard;
    ALBEDO=col*a; ALPHA=a;
    } else {

    float life = vB.x, seed = vB.y, kind = vB.z, r = length(vC), a; vec3 col;
    if (kind < 0.5) {
      // a body of fire: hottest in its middle, narrower above, its edge eaten ragged, and eaten away as it dies
      float n = aNoise(vC * 2.1 + seed * 31.0 + vec2(0.0, -life * 2.2)) * 0.6 + aNoise(vC * 4.6 - seed * 13.0 + vec2(0.0, -life * 3.6)) * 0.4;
      float d = 1.0 - length(vC * vec2(1.0 + 0.6 * max(vC.y, 0.0), 1.0)) - (n - 0.3) * (0.55 + 0.8 * life) - life * 0.5;
      a = smoothstep(0.0, 0.1, d) * smoothstep(0.0, 0.08, life) * vCol.a;
      col = fireCol(clamp(d * 1.1 * (1.0 - 0.5 * life), 0.0, 1.0)) * vCol.rgb;
    } else if (kind < 1.5) {
      a = pow(max(1.0 - r, 0.0), 2.0) * (1.0 - life * life) * vCol.a; col = vCol.rgb * 3.5;
    } else if (kind < 3.5) {
      float star = pow(max(1.0 - r, 0.0), 3.0) + 0.7 * pow(max(max(1.0 - abs(vC.x) * 7.0 - abs(vC.y), 0.0), max(1.0 - abs(vC.y) * 7.0 - abs(vC.x), 0.0)), 2.0);
      a = star * sin(3.1416 * life) * vCol.a; col = vCol.rgb * 2.6;
    } else if (kind > 6.5) {
      float id = floor(seed * 32.0);
      a = texture(tRunes, (vec2(mod(id, 8.0), 3.0 - floor(id / 8.0)) + clamp(vC * 0.5 + 0.5, 0.0, 1.0)) / vec2(8.0, 4.0)).r * sin(3.1416 * clamp(life, 0.0, 1.0)) * vCol.a; col = vCol.rgb * 2.6;
    } else if (kind > 5.5) {
      a = pow(max(1.0 - r, 0.0), 2.2) * sin(3.1416 * clamp(life, 0.0, 1.0)) * vCol.a; col = vCol.rgb;
    } else {
      // a line of moving air: it wavers as it goes, and is thin at both ends
      float mid = 0.62 * sin(vC.y * 2.6 + seed * 40.0 + life * 5.0) * (1.0 - vC.y * vC.y);
      a = (1.0 - smoothstep(0.05, 0.2, abs(vC.x - mid))) * pow(max(1.0 - abs(vC.y), 0.0), 1.5) * sin(3.1416 * clamp(life, 0.0, 1.0)) * vCol.a; col = vCol.rgb * 2.0;
    }
    // (a flame is partly a thing in front of what is behind it, or against a bright sky it would have no colour)
    ALBEDO=col*a; ALPHA=kind<0.5 ? min(a*0.75,1.0) : 0.0;
    }
}
