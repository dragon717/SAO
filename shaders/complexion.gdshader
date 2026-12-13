shader_type spatial;
render_mode specular_disabled;
#include "res://shaders/skin_weights.gdshaderinc"
uniform bool use_thaw_network=true;
uniform int paint_style=0;
uniform vec4 skin : source_color = vec4(1.);
varying float shade;
void vertex(){
    float neck=1.-smoothstep(.06,.11,abs(VERTEX.x));
    shade=neck*smoothstep(1.378,1.515,VERTEX.y);
}
void fragment(){
    vec3 tint=skin.rgb*mix(vec3(1.,.911,.914),vec3(.74,.564,.565),shade);
    ALBEDO=tint;
    EMISSION=tint*vec3(.592,.47,.454);
    ROUGHNESS=.94;
}
void light(){
    float nl=dot(NORMAL,LIGHT);
    float a=sqrt(max(0.,1.-clamp(dot(NORMAL,normalize(LIGHT+VIEW+vec3(.00001))),0.,1.)));
    vec3 value=use_thaw_network ? skin_response(vec4(.5+.5*nl,a,1.-clamp(dot(NORMAL,VIEW),0.,1.),.23)) : vec3(max(0.,nl),0.,0.);
    vec3 pigment=vec3(.32,.29,.38)+vec3(.63,.56,.52)*value.x+value.y*vec3(.115,.044,.032);
    DIFFUSE_LIGHT+=pigment*ATTENUATION*LIGHT_COLOR/PI;
}
