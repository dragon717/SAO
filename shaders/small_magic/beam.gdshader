// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
#include "res://shaders/small_magic/noise.gdshaderinc"

uniform vec3 uA;
uniform vec3 uB;
uniform float uLift;
uniform vec2 uWide;
uniform float uLen;
uniform float uNow;
uniform vec3 uCol;
uniform vec3 uCol2;
uniform float uPower;
varying vec2 vUv;
vec3 at_t(float t) {return mix(uA,uB,t)+vec3(0.0,uLift*4.0*t*(1.0-t),0.0);}
void vertex(){
    float t=UV.x, side=UV.y*2.0-1.0;
    vec3 p=at_t(t), along=normalize(at_t(t+0.01)-at_t(t-0.01));
    vec3 across=normalize(cross(along,INV_VIEW_MATRIX[3].xyz-p)+vec3(0.0,1e-5,0.0));
    p+=across*(side*mix(uWide.x,uWide.y,pow(t,0.8))+sin(t*uLen*1.3-uNow*9.0)*0.04*t*uLen*0.2);
    POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(p,1.0);
    vUv=vec2(side,t);
}
void fragment() {
        float u = vUv.x, v = vUv.y * uLen;
        // streams within it, running away from the staff, that wind about one another
        float wind = (aNoise(vec2(v * 0.45 - uNow * 2.2, 3.0)) - 0.5) * 2.4;
        float s1 = aNoise(vec2(u * 3.2 + wind, v * 0.6 - uNow * 8.0)), s2 = aNoise(vec2(u * 7.5 - wind, v * 1.5 - uNow * 13.0));
        float core = pow(max(1.0 - u * u, 0.0), 1.5);
        float body = core * (0.22 + 1.2 * s1 * s1 + 0.6 * s2 * s2 * core);
        float ends = smoothstep(0.0, 0.04, vUv.y) * (1.0 - smoothstep(0.82, 1.0, vUv.y));
        ALBEDO = (mix(uCol, uCol2, smoothstep(0.3, 0.75, s1)) * body * ends * uPower); ALPHA = 1.0;
      }
