float disk(vec2 p, vec2 c, vec2 r, float aa){
    float d=length((p-c)/r);
    return 1.-smoothstep(1.-aa,1.+aa,d);
}
vec3 iris_chart(vec2 uv,vec2 eye_offset,vec3 dark_hue,vec3 low_hue){
    vec2 p=vec2((uv.x-.5)*1.917,uv.y-.5)-eye_offset;
    vec2 width=fwidth(p);
    float aa=clamp(max(width.x,width.y)*2.3,.009,.54);
    float h=clamp(p.y+.46,.0,1.);
    float r=length(p*vec2(1.11,.952));
    float a=atan(p.x,p.y+.000001);
    float edge=1.-smoothstep(.419-.39*aa,.419+.39*aa,r);
    float iris=1.-smoothstep(.357-.32*aa,.357+.32*aa,r);
    float upper=smoothstep(.06,.33,uv.y);
    float top=smoothstep(.536,.852,uv.y);
    vec3 white=mix(vec3(.948,.936,.889),vec3(.497,.484,.554),top*.78);
    vec3 pigment=mix(low_hue,dark_hue,smoothstep(.057,.682,h));
    float stroke=.028*sin(27.*a+11.*r)+.032*sin(-19.*a+19.*r);
    pigment+=stroke*vec3(.65,.78,1.)*smoothstep(.12,.4,r)*(1.-top)*(1.-smoothstep(.033,.095,aa));
    vec3 c=mix(white,vec3(.012,.009,.022),edge);
    c=mix(c,pigment,iris);
    c=mix(c,vec3(.007,.005,.011),disk(p,vec2(0.,.052),vec2(.167,.239),aa));
    c+=vec3(.19,.19,.208)*disk(p,vec2(.164,-.202),vec2(.078,.05),aa+.17);
    c+=vec3(.077,.098,.117)*disk(p,vec2(-.122,-.224),vec2(.084,.049),aa+.2);
    // A single large catchlight survives at normal conversation distances.
    c=mix(c,vec3(1.,.994,.961),disk(p,vec2(-.173,.202),vec2(.082,.093),aa+.038));
    c+=vec3(.84,.873,.951)*disk(p,vec2(.197,-.117),vec2(.031,.037),aa+.05)*(1.-smoothstep(.14,.36,aa));
    return c*(.918+.082*upper);
}
