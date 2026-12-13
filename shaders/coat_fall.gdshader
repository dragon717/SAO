shader_type spatial;
render_mode cull_disabled,specular_disabled;
#include "res://shaders/painted_fibre.gdshaderinc"
uniform bool use_thaw_network=true;
uniform sampler2D garment : filter_linear, repeat_disable;
uniform vec4 dye : source_color=vec4(.14,.16,.22,1.);
instance uniform float wetness=0.;
varying vec3 strand;
varying vec2 seam;
varying float stress;

void vertex(){
    float half_index=step(.5,UV.x);
    seam=vec2((UV.x-.025-half_index*.5)/.45,UV.y);
    vec2 sample_at=(clamp(seam,vec2(0.),vec2(1.))*vec2(8.,7.)+vec2(.5+9.*half_index,.5))/vec2(18.,16.);
    vec4 dx=textureLod(garment,sample_at,0.);
    vec3 n=textureLod(garment,sample_at+vec2(0.,.5),0.).xyz;
    // Row zero is pinned by the solver. Linear sampling already blends
    // from zero. A second fade would discard hip collision corrections.
    VERTEX+=dx.xyz;
    NORMAL=normalize(NORMAL*.38+.62*n);
    stress=dx.a;
    strand=normalize((MODELVIEW_MATRIX*vec4(normalize(vec3(.0,-1.,0.)+NORMAL*NORMAL.y),0.)).xyz);
}

float piping(float u,float r){
    float a=max(.0001,fwidth(u)*.51);
    return 1.-smoothstep(r-a,r+a,abs(u));
}

void fragment(){
    float along=seam.x*(.422+seam.y*.213);
    float outer=piping(along-.0038,.0031);
    float inner=piping(along-.028,.00172);
    float under=piping((1.-seam.y)*.746-.006,.00178);
    float seam_mask=max(max(outer,inner),under);
    float facing=1.-smoothstep(.027,.029,along);
    vec3 pigment=mix(dye.rgb,vec3(.037,.043,.065),.73*facing);
    float fold=.967+.075*cos(28.*seam.x+1.56*seam.y);
    pigment*=mix(fold,1.,stress);
    if(!FRONT_FACING){pigment*=vec3(.66,.69,.79);}
    ALBEDO=mix(pigment,vec3(.414,.487,.558),seam_mask*.89)*(1.-.27*wetness);
    ROUGHNESS=.79-.27*wetness;
    EMISSION=ALBEDO*(.33+.087*seam_mask);
}

void light(){
    float nl=dot(NORMAL,LIGHT);
    float band=paint_band(nl);
    vec3 lobes=fibre_light(normalize(strand),NORMAL,LIGHT,VIEW,wetness,use_thaw_network);
    vec3 wrap=mix(vec3(.16,.175,.28),vec3(.94,.89,.863),band);
    float gloss=paint_style==1?1.22:.88;
    vec3 shine=lobes.x*vec3(.052,.063,.086)+lobes.y*vec3(.031,.027,.042)+lobes.z*vec3(.035,.046,.068);
    DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*wrap/PI;
    SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*shine*(.099+.072*stress)*gloss*(.31+.69*band);
}
