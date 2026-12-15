shader_type spatial;
render_mode unshaded, fog_disabled, cull_disabled;

uniform vec2 anchor;
uniform float radius=0.;
uniform float age=0.;
uniform bool rim_only=false;
uniform vec4 contacts[6];
varying vec2 world;

void vertex(){
    world=(MODEL_MATRIX*vec4(VERTEX,1.)).xz;
}
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float grain(vec2 p){
    vec2 i=floor(p),u=fract(p);
    u=u*u*(3.-2.*u);
    return mix(mix(hash(i),hash(i+vec2(1.,0.)),u.x),
               mix(hash(i+vec2(0.,1.)),hash(i+1.),u.x),u.y);
}
void fragment(){
    float r=length(world-anchor);
    float moss=grain(world*4.4);
    float edge=radius-r+.046*(moss-.5)+.025*(grain(world*15.)-.5);
    if(edge<0. || (rim_only && edge>.118)) discard;
    float track=abs(world.x-1.8*sin(world.y*.14));
    float field=.45*grain(world*.63)+.25*moss+.3*grain(world*22.);
    vec3 turf=mix(vec3(.055,.174,.04),vec3(.382,.51,.102),field);
    vec3 sand=mix(vec3(.4,.255,.117),vec3(.61,.472,.269),field);
    vec3 ground=mix(sand,turf,smoothstep(.81,1.6,track+(field-.5)*.85));
    float contact=0.;
    for(int i=0;i<6;i++){
        vec4 c=contacts[i];
        float width=.085*c.w+.27*c.z+.001;
        vec2 d=world-c.xy;
        contact+=clamp(c.w,0.,1.)*(1.-smoothstep(.0,width*width,dot(d,d)))*exp(-c.z*6.);
    }
    ground*=1.-.57*min(1.,contact);
    float glow=1.-smoothstep(.01,.11,edge);
    float ribbon=1.-smoothstep(.005,.016,abs(edge-.031));
    vec3 light=mix(vec3(.6,1.,.43),vec3(1.46,1.11,.42),.5+.5*sin(age*3.+world.x*4.-world.y));
    ALBEDO=ground+light*(.28*glow+.78*ribbon)*(.94+.06*cos(age*4.));
}
