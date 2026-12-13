shader_type spatial;
render_mode unshaded,cull_disabled;
#include "res://shaders/ember_weights.gdshaderinc"
#include "res://shaders/combustion.gdshaderinc"
uniform bool use_thaw_network=true;
uniform int paint_style=0;
uniform bool ash=false;
uniform float tick=0.;
varying vec3 p;
varying float flicker;
void vertex(){
    p=VERTEX;
    if(ash){
        float seed=round((p.y-.063)/.008);
        float drift=fract(.41*tick+seed*.318);
        vec3 c=vec3(.032*sin(seed*2.399963),.063+seed*.008,.032*cos(seed*2.399963));
        flicker=smoothstep(.0,.22,drift)*(1.-smoothstep(.66,1.,drift));
        VERTEX=(p-c)*flicker+c+vec3(.011*sin(seed+tick*3.),.086*drift-.044,.007*cos(seed+tick*3.61));
    }else{
        float h=smoothstep(.019,.142,p.y);
        float wave=tick*6.14-p.y*69.+p.z*12.;
        VERTEX.x+=h*(.012*sin(wave)+.009*cos(tick*4.31+p.x*21.));
        VERTEX.z+=h*.0074*cos(wave*.774-p.x*27.);
        VERTEX.y+=h*(.011*sin(wave*.81+p.z*25.)+.008*sin(tick*8.63+p.x*63.));
        flicker=.5+.23*sin(wave*1.3+43.*p.x)+.21*cos(wave*.64-p.z*83.);
    }
}
void fragment(){
    if(ash){
        ALBEDO=COLOR.rgb*(.87+1.67*flicker);
    }else{
        float h=clamp((p.y+.064)/.204,.0,1.);
        float edge=1.-clamp(abs(dot(NORMAL,VIEW)),.0,1.);
        float r=clamp(abs(p.x)*14.8+max(.0,-p.z)*6.7,.0,1.);
        float field=.945-.686*h-.21*edge-.29*r+.163*(flicker-.5);
        vec3 tone=combustion(field);
        if(use_thaw_network)tone=ember_response(vec4(h,edge,r,flicker));
        // Two discrete seams sit on the live volume even in profile.
        float line=.303+.296*smoothstep(.354,.38,field)+.35*smoothstep(.611,.636,field);
        vec3 bands=combustion(line);
        ALBEDO=mix(tone,bands,paint_style==0?.39:.18);
    }
}
