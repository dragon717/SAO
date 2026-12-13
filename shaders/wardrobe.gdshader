shader_type spatial;
render_mode cull_disabled,specular_disabled;
#include "res://shaders/painted_fibre.gdshaderinc"
uniform bool use_thaw_network=true;
uniform vec4 dye : source_color=vec4(1.);
uniform bool hair=false;
uniform bool fine=false;
uniform bool trim=false;
instance uniform float tension=0.;
instance uniform float wetness=0.;
instance uniform vec2 flutter=vec2(0.);
varying vec3 fibre;
varying float loose;
void vertex(){
    loose=hair?smoothstep(.45,1.,UV.y):0.;
    VERTEX.xz+=flutter*loose*loose;
    // V is comb distance on each physical lock. Use the authored tangent
    // frame, including the head's animation, for both light lobes.
    vec3 line=vec3(.16,-1.,0.);
    if(hair && dot(BINORMAL,BINORMAL)>.4){
        line=BINORMAL;
        if(line.y>.0){line=-line;}
    }
    fibre=normalize((MODELVIEW_MATRIX*vec4(line,0.)).xyz);
}
void fragment(){
    vec3 pigment=dye.rgb;
    if(hair){
        float striation=6.283185*(UV.x*4.8+UV.y*.214);
        float width=length(fwidth(UV));
        float silk=(.53+.47*sin(striation))*(1.-smoothstep(.014,.08,width));
        float suv=UV.x*2.-1.;
        float plot=UV.y+.027*UV.x+.032*suv*suv;
        float sweep=(1.-smoothstep(.007,.021+min(.023,width),abs(plot-.391)))*(1.-smoothstep(.038,.11,width));
        sweep*=smoothstep(.08,.87,UV.x)*(1.-smoothstep(.33,.53,width));
        float bevel=smoothstep(.742,.992,abs(suv));
        pigment*=(1.+.059*silk-.26*loose)*(1.-.32*bevel);
        pigment*=fine?.76:1.;
        EMISSION=pigment*vec3(.46,.425,.49)+sweep*vec3(.023,.027,.041);
    }else{
        float facing=abs(dot(NORMAL,VIEW));
        float folds=.958+.042*smoothstep(.017,.73,facing);
        pigment*=mix(folds,1.,float(trim))*(1.-.19*wetness);
        EMISSION=pigment*(trim?.45:.32);
    }
    ALBEDO=pigment;
    ROUGHNESS=.84-.28*wetness;
}
void light(){
    float nl=dot(NORMAL,LIGHT);
    float band=paint_band(nl);
    float rim=pow(1.-clamp(abs(dot(NORMAL,VIEW)),0.,1.),2.3);
    vec3 lobes=fibre_light(normalize(fibre),NORMAL,LIGHT,VIEW,wetness,use_thaw_network);
    vec3 wrap=mix(vec3(.16,.175,.28),vec3(.94,.89,.863),band);
    float gloss=paint_style==1?1.22:.88;
    float primary=paint_style==0?smoothstep(.36,.77,lobes.x):lobes.x;
    vec3 sheen=primary*vec3(.042,.051,.072)+lobes.y*vec3(.032,.021,.036)+lobes.z*vec3(.027,.039,.056);
    float fresnel=hair ? (fine?.28:1.) : .46;
    if(hair){
        float amber=smoothstep(.0,.63,nl)*rim;
        sheen+=vec3(.144,.112,.084)*amber;
    }
    DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(wrap+.22*rim*lobes.z)/PI;
    SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*(sheen*(hair?.37:.072)*gloss*(.31+.69*band)+
        vec3(.056,.062,.076)*rim*(.11+.89*band)*fresnel);
}
