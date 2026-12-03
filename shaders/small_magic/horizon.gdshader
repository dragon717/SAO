// Small Magic v2.2.1, Copyright (c) 2026 Patch, MIT.
shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never;
uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_linear;
varying float projected_radius;
void vertex(){
    vec4 eye=MODELVIEW_MATRIX[3];
    float radius=length(MODEL_MATRIX[0].xyz);
    projected_radius=abs(PROJECTION_MATRIX[1].y)*radius/max(.001,-eye.z)*.5;
    eye.xy+=VERTEX.xy*radius;
    POSITION=PROJECTION_MATRIX*eye;
}
void fragment(){
    vec2 asp=vec2(VIEWPORT_SIZE.x/VIEWPORT_SIZE.y,1.0);
    vec2 d=(UV-.5)*17.*projected_radius;
    vec2 center=SCREEN_UV-d/asp;
    float r=length(d), rim=projected_radius, reach=rim*1.6;
    if(r>reach*6.0) discard;
    float fall=1.0-smoothstep(reach*1.5,reach*6.0,r);
    vec2 at=center+d*(1.0-reach*reach/max(r*r,1e-7)*fall)/asp;
    vec3 c=textureLod(scene_color,clamp(at,vec2(.001),vec2(.999)),0.0).rgb;
    float px=1.5/VIEWPORT_SIZE.y;
    float ho=(r-rim*1.07)/(rim*.04+px);
    c*=smoothstep(rim-px,rim+px,r);
    c+=vec3(3.4,2.9,2.4)*exp(-ho*ho)+vec3(.45,.25,1.0)*exp(-max(r-rim,0.)/max(rim*.7,.0001))*.3*step(rim,r);
    ALBEDO=c;
    ALPHA=1.-smoothstep(reach*4.,reach*6.,r);
}
