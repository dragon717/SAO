// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled, depth_draw_never, blend_add;
uniform float uReal;
uniform float uOn;
varying float bright;
void vertex(){
    float seed=INSTANCE_CUSTOM.r;
    vec4 mv=MODELVIEW_MATRIX[3];
    float tw=.55+.45*sin(uReal*(.7+1.6*seed)+seed*40.);
    bright=tw*smoothstep(.6,2.5,-mv.z)*(1.-smoothstep(22.,34.,-mv.z));
    mv.xy+=VERTEX.xy*(.03+.06*seed*seed);
    POSITION=PROJECTION_MATRIX*mv;
}
void fragment(){
    float r=length(UV-.5)*2.;
    ALBEDO=vec3(1.6,1.25,.7)*(exp(-r*r*5.)+.6*exp(-r*26.))*bright*uOn;
    ALPHA=1.;
}
