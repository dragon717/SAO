// Small Magic v2.2.1 src/staff.js, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled;
instance uniform vec4 tint : source_color = vec4(.35,.83,1.,1.);
instance uniform float uPower = 1.0;
instance uniform float uNow = 0.0;
varying vec3 vRest;
varying vec3 vView;
varying flat vec3 uSunV;
instance uniform bool small_chip = false;
void vertex(){vRest=VERTEX; vView=(MODELVIEW_MATRIX*vec4(VERTEX,1.)).xyz; uSunV=normalize((VIEW_MATRIX*vec4(-.5,.56,-.66,0.)).xyz);}
void fragment(){vec3 uGlow=tint.rgb; vec3 N=normalize(cross(dFdy(vView),dFdx(vView))), eye_dir=normalize(-vView);
        float facing = abs(dot(N, eye_dir)), rim = pow(1.0 - facing, 2.0);
        // each face has its own depth of colour, by which way it is turned; it is brightest along its edges and at its
        // heart; within it are flaws, planes that catch the light and lose it as it turns; and white where a face catches the sun
        float face = 0.3 + 0.7 * pow(max(dot(N, normalize(vec3(-0.4, 0.5, 0.75))), 0.0), 1.5);
        float heart = exp(-dot(vRest.xz, vRest.xz) * 9000.0 - vRest.y * vRest.y * 1400.0);
        if (small_chip) heart *= .1;
        vec3 into = vRest - eye_dir * 0.006;
        float flaw = pow(abs(sin(dot(into, vec3(210.0, 95.0, 160.0)) + uNow * 0.4)), 14.0) + 0.7 * pow(abs(sin(dot(into, vec3(-130.0, 180.0, 90.0)) + 1.7)), 18.0);
        float vein = smoothstep(0.75, 1.0, sin(vRest.y * 180.0 - uNow * 2.4 + sin(vRest.x * 400.0) * 1.5)) * heart;
        vec3 col = (uGlow * (0.22 + 0.9 * face + 1.7 * rim + 0.55 * flaw) + vec3(0.7, 1.0, 1.0) * (1.3 * heart + 0.8 * vein)) * (0.85 + 0.15 * sin(uNow * 2.3)) * uPower;
        col += vec3(1.0) * (pow(max(dot(reflect(-eye_dir, N), uSunV), 0.0), 24.0) * 2.8 + pow(max(dot(reflect(-eye_dir, N), normalize(vec3(0.3, 0.8, 0.5))), 0.0), 40.0) * 1.2);
        ALBEDO=col;
      }
