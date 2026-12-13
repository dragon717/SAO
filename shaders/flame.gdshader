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

#include "res://shaders/combustion.gdshaderinc"
varying flat vec4 supply;

void vertex(){
    vec3 p=MODEL_MATRIX[3].xyz;
    supply=INSTANCE_CUSTOM;
    vec2 toward=normalize(CAMERA_POSITION_WORLD.xz-p.xz+vec2(1e-4,0.));
    vec2 right=vec2(-toward.y,toward.x);
    vUv=vec2(UV.x*2.-1.,1.-UV.y);
    float height=length(MODEL_MATRIX[1].xyz)*1.87;
    float sway=(.11+.29*vUv.y)*sin(7.28*simulation_time+supply.w*14.5);
    height*=1.+.24*sway;
    vF=vec2(p.y,height);
    float across=VERTEX.x*length(MODEL_MATRIX[0].xyz)*(1.-.34*vUv.y*vUv.y);
    vQ=p+vec3(right.x*across,height*vUv.y,right.y*across);
    vW=vQ;
    float bend=vUv.y*vUv.y*height;
    vW.xz+=vec2(.165+sway*.42,.071+.114*cos(simulation_time*4.16+supply.w*7.))*bend;
    vec2 tv=p.xz-vortex.xy;
    float tl=length(tv);
    vW.xz+=(vec2(-tv.y,tv.x)*.7-tv*.7)/max(tl,.1)*vortex.w*bend*.7*(1.-smoothstep(3.,16.,tl));
    vec3 th=hole.xyz-p;
    vW+=th/max(length(th),.1)*hole.w*bend*1.1*(1.-smoothstep(8.,34.,length(th)));
    POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(vW,1.);
}
void fragment(){
    float y=vUv.y;
        float cooling=supply.g*.697;
        float heat=clamp(supply.r*(.902+.12*supply.b)-cooling,0.,1.);

        float rise = pow(clamp(heat, 0.0, 1.0), 0.6);
        // Everything below is a matter of where the point is in the world (as it stood before the wind leaned it).
        // tongues: each sways more the higher it goes
        vec2 p = vQ.xz + (vec2(aNoise(vec2(vQ.x * 0.7 + vQ.z * 0.5, vQ.y * 0.8 - simulation_time * 1.6)), aNoise(vec2(vQ.z * 0.7 - vQ.x * 0.5 + 9.0, vQ.y * 0.8 - simulation_time * 1.6))) - 0.5) * 0.8 * y;
        // the fire stands higher here and lower there, and that wanders (mostly low, and here and there one that stands tall)
        float tn = aNoise3(vec3(p * 2.2, simulation_time * 0.9)) * 0.6 + aNoise3(vec3(p * 5.5 + 7.0, simulation_time * 1.8)) * 0.4;
        float top=min(.214+1.21*tn*tn+.123*supply.w,1.);
        // the air eats at it, upward and fast
        float lick = aNoise3(vec3(p.x * 2.6, vQ.y * 2.3 - simulation_time * 3.6, p.y * 2.6)) * 0.6 + aNoise3(vec3(p.x * 6.5, vQ.y * 5.2 - simulation_time * 6.0, p.y * 6.5)) * 0.4;
        float d = (top * rise - y) + (lick - 0.5) * 0.6 * (0.35 + y) * min(1.0, rise * 1.6 + 0.08);
        float side=1.-smoothstep(.263,1.,abs(vUv.x+.169*sin(p.y*4.+simulation_time*4.21)*y));
        side*=1.-smoothstep(.81,.99,abs(vUv.x));
        d = d * side - (1.0 - side) * 0.35;
        float a=smoothstep(-.043,.163+fwidth(d),d);
        // scraps of flame come away above it
        float scrap = smoothstep(0.74, 0.82, lick) * step(0.0, -d) * (1.0 - smoothstep(0.0, 0.3, -d)) * side;
        // hot at its heart and low down, redder at its edge and its top, and streaked upward as fire is
        float streak = aNoise3(vec3(p.x * 8.0, vQ.y * 1.4 - simulation_time * 4.5, p.y * 8.0));
        float hot = clamp(smoothstep(0.0, 0.5, d) * (1.0 - 0.5 * y) + (streak - 0.5) * 0.3, 0.0, 1.0) * a + scrap * 0.3;
        // (its foot is lost in what it burns: it has no bottom edge)
        // (and it fades in over the first hand's breadth above the ground, however tall or short it stands)
        a = max(a, scrap * rise) * smoothstep(-.023,.105,(vW.y - vF.x) + (lick - 0.5) * 0.12) * smoothstep(0.0, 0.1, heat);
        // (near at hand the fire is its flames: the wide cards go faint, those on the ground most)
        float nearby = smoothstep(6.0, 16.0, distance(INV_VIEW_MATRIX[3].xz, vQ.xz));
        // A soft, ragged heat source has neither a visible quad seam nor a
        // screen-aligned cut at the terrain intersection.
        float roots=smoothstep(.027,.157+.107*streak,y+.037*lick);
        a*=roots*(.66+.153*nearby)*side;
        hot*=.79+.16*streak;
        if (a < 0.004) discard;
        ALBEDO=combustion(hot*heat+.091*rise)*a; ALPHA=a*.906;
      }
