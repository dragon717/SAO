shader_type spatial;
render_mode unshaded,cull_disabled;
#include "res://shaders/ember_weights.gdshaderinc"
#include "res://shaders/combustion.gdshaderinc"
uniform bool use_thaw_network=true;
uniform int paint_style=0;
uniform bool ash=false;
uniform float tick=0.;
uniform float stove=0.;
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
        float h=smoothstep(.026,.142,p.y);
        float wave=tick*6.14-p.y*69.+p.z*12.;
        VERTEX.x+=h*(.012*sin(wave)+.009*cos(tick*4.31+p.x*21.));
        VERTEX.z+=h*.0074*cos(wave*.774-p.x*27.);
        VERTEX.y+=h*(.008*sin(wave*.81+p.z*25.)+.007*sin(tick*8.63+p.x*43.));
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
        // A continuous pool of light under the flame. A lobed contour
        // turns into rising streaks, leaving a quiet region for the eyes.
        float root=1.-smoothstep(-.059,-.027,p.y);
        vec2 q=p.xz-vec2(.0023*sin(tick*4.3),.0017*cos(tick*2.85));
        float radius=length(q);
        vec2 d=q/max(radius,.0001);
        float lobe=d.y*(3.*d.x*d.x-d.y*d.y);
        float seed=radius+.0031*lobe+.0021*sin(tick*4.5+5.*d.x+2.*d.y);
        float base=1.-smoothstep(.013,.036,seed);
        float cheek=smoothstep(.012,.042,p.z)*(1.-smoothstep(.022,.042,p.y));
        float plume=sin(p.x*156.+p.z*68.+.65*sin(66.*p.y-4.*tick));
        float fuel=.911-.765*h-.185*edge-.28*r+.134*(flicker-.5);
        fuel+=mix(.072*plume,.107,cheek);
        float field=mix(fuel,.544+.451*base+.125*cheek,root);
        vec3 tone=combustion(field);
        if(use_thaw_network)tone=mix(tone,ember_response(vec4(h,edge,r,flicker)),.61*(1.-root));
        float line=.137+.362*smoothstep(.34,.382,field)+.33*smoothstep(.615,.669,field);
        vec3 color=mix(tone,combustion(line),paint_style==0?.61:.35);
        color*=1.+stove*.338;
        color+=vec3(.69,.121,.023)*max(0.,stove-1.);
        ALBEDO=mix(color,vec3(1.56,1.32,.84),root*(1.-smoothstep(.010,.014,seed)));
    }
}
