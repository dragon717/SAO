// Small Magic v2.2.1 src/flames.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_premul_alpha;
#include "res://shaders/small_magic/noise.gdshaderinc"
uniform float simulation_time;
uniform vec4 vortex;
uniform vec4 hole;
varying vec2 vUv;
varying vec3 vW;
varying vec3 vQ;
varying flat vec2 vF;

vec3 fireCol(float hot) {
  vec3 c = mix(vec3(0.6, 0.03, 0.0), vec3(1.0, 0.24, 0.02), smoothstep(0.0, 0.32, hot));
  c = mix(c, vec3(1.0, 0.6, 0.1), smoothstep(0.28, 0.62, hot));
  c = mix(c, vec3(1.0, 0.92, 0.6), smoothstep(0.62, 0.98, hot));
  // (its heart is brighter than a screen can show: the page lets that glow)
  return c * (1.0 + 1.6 * hot * hot);
}

void vertex(){
    vec3 p=MODEL_MATRIX[3].xyz;
    vec2 toward=normalize(INV_VIEW_MATRIX[3].xz-p.xz+vec2(1e-4,0.));
    vec2 right=vec2(-toward.y,toward.x);
    vUv=vec2(UV.x*2.-1.,1.-UV.y);
    float height=length(MODEL_MATRIX[1].xyz)*1.85;
    vF=vec2(p.y,height);
    vQ=p+vec3(right.x*VERTEX.x,height*vUv.y,right.y*VERTEX.x);
    vW=vQ;
    float bend=vUv.y*vUv.y*height;
    vW.xz+=vec2(.86,.5)*.55*.3*bend;
    vec2 tv=p.xz-vortex.xy;
    float tl=length(tv);
    vW.xz+=(vec2(-tv.y,tv.x)*.7-tv*.7)/max(tl,.1)*vortex.w*bend*.7*(1.-smoothstep(3.,16.,tl));
    vec3 th=hole.xyz-p;
    vW+=th/max(length(th),.1)*hole.w*bend*1.1*(1.-smoothstep(8.,34.,length(th)));
    POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(vW,1.);
}
void fragment(){
    float y=vUv.y, heat=1.0;

        // On the ground, how strongly it burns is read from the ground itself at each point, not taken from the card:
        // so a fire is low at its edge and where it has only just caught, and climbs from there, with no steps in it.

        float rise = pow(clamp(heat, 0.0, 1.0), 0.6);
        // Everything below is a matter of where the point is in the world (as it stood before the wind leaned it).
        // tongues: each sways more the higher it goes
        vec2 p = vQ.xz + (vec2(aNoise(vec2(vQ.x * 0.7 + vQ.z * 0.5, vQ.y * 0.8 - simulation_time * 1.6)), aNoise(vec2(vQ.z * 0.7 - vQ.x * 0.5 + 9.0, vQ.y * 0.8 - simulation_time * 1.6))) - 0.5) * 0.8 * y;
        // the fire stands higher here and lower there, and that wanders (mostly low, and here and there one that stands tall)
        float tn = aNoise3(vec3(p * 2.2, simulation_time * 0.9)) * 0.6 + aNoise3(vec3(p * 5.5 + 7.0, simulation_time * 1.8)) * 0.4;
        float top = min(0.14 + 1.5 * tn * tn, 1.0);
        // the air eats at it, upward and fast
        float lick = aNoise3(vec3(p.x * 2.6, vQ.y * 2.3 - simulation_time * 3.6, p.y * 2.6)) * 0.6 + aNoise3(vec3(p.x * 6.5, vQ.y * 5.2 - simulation_time * 6.0, p.y * 6.5)) * 0.4;
        float d = (top * rise - y) + (lick - 0.5) * 0.6 * (0.35 + y) * min(1.0, rise * 1.6 + 0.08);
        float side = 1.0 - smoothstep(0.5, 1.0, abs(vUv.x));
        d = d * side - (1.0 - side) * 0.35;
        float a = smoothstep(0.0, 0.05, d);
        // scraps of flame come away above it
        float scrap = smoothstep(0.74, 0.82, lick) * step(0.0, -d) * (1.0 - smoothstep(0.0, 0.3, -d)) * side;
        // hot at its heart and low down, redder at its edge and its top, and streaked upward as fire is
        float streak = aNoise3(vec3(p.x * 8.0, vQ.y * 1.4 - simulation_time * 4.5, p.y * 8.0));
        float hot = clamp(smoothstep(0.0, 0.5, d) * (1.0 - 0.5 * y) + (streak - 0.5) * 0.3, 0.0, 1.0) * a + scrap * 0.3;
        // (its foot is lost in what it burns: it has no bottom edge)
        // (and it fades in over the first hand's breadth above the ground, however tall or short it stands)
        a = max(a, scrap * rise) * smoothstep(0.0, 0.3, (vW.y - vF.x) + (lick - 0.5) * 0.12) * smoothstep(0.0, 0.1, heat);
        // (near at hand the fire is its flames: the wide cards go faint, those on the ground most)
        float nearby = smoothstep(6.0, 16.0, distance(INV_VIEW_MATRIX[3].xz, vQ.xz));
        a *= 0.4 + 0.6 * nearby;
        if (a < 0.004) discard;
        ALBEDO = fireCol(hot)*a; ALPHA = a*.85;
      }
