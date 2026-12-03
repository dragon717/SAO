// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
#include "res://shaders/small_magic/noise.gdshaderinc"
instance uniform float uSeed;
instance uniform float uOn;
void vertex(){
    vec3 axis=normalize(cross(vec3(0.0,1.0,0.0),INV_VIEW_MATRIX[3].xyz-MODEL_MATRIX[3].xyz)+vec3(0.00001,0.0,0.0));
    vec3 w=MODEL_MATRIX[3].xyz+axis*VERTEX.x+vec3(0.,VERTEX.y,0.);
    POSITION=PROJECTION_MATRIX*VIEW_MATRIX*vec4(w,1.0);
}
float path(float y, float s) { return ((aNoise(vec2(y * 0.3, s)) - 0.5) * 6.0 + (aNoise(vec2(y * 1.3, s + 7.0)) - 0.5) * 1.8 + (aNoise(vec2(y * 4.5, s + 3.0)) - 0.5) * 0.5) * smoothstep(0.0, 8.0, y); }
      void fragment() {
        vec2 vP=vec2((UV.x-.5)*18.,(1.-UV.y)*34.);
        float px = path(vP.y, uSeed), d = abs(vP.x - px);
        float I = exp(-d * d * 70.0) * 3.0 + exp(-d * 2.4) * 0.45;
        // two forks leave it on the way down and die out
        for (int k = 0; k < 2; k++) {
          float fk = float(k), y0 = 12.0 + 11.0 * fract(uSeed * (7.0 + fk * 3.0)), side = fk < 0.5 ? 1.0 : -1.0, below = y0 - vP.y;
          if (below > 0.0 && below < 10.0) { float db = abs(vP.x - (px + side * below * 0.42 + (aNoise(vec2(vP.y * 1.2, uSeed + 20.0 + fk * 9.0)) - 0.5) * 1.6 * smoothstep(0.0, 3.0, below))); I += (exp(-db * db * 110.0) * 1.5 + exp(-db * 3.5) * 0.18) * (1.0 - below / 10.0); }
        }
        ALBEDO=vec3(2.4,2.8,4.0)*I*uOn; ALPHA=1.0;
      }
