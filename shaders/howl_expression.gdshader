// Adapted from supplied howls-moving-castle 5b24c87, src/calcifer.js.
shader_type spatial;
render_mode unshaded, depth_draw_never, fog_disabled;
// Scene-linear face, composited before tonemapping.
varying vec2 face;uniform float time;
uniform float interest;
uniform float gaze;
uniform float liftGaze;
uniform float closeLids;
uniform float bite;
    float mark(float d){float w=max(fwidth(d)*.74,.003);return 1.-smoothstep(-w,w,d);}
    void paint(inout vec4 layer,vec3 color,float amount){layer.rgb=mix(layer.rgb,color,amount);layer.a=max(layer.a,amount);}
    void fragment(){
      vec2 p=face;vec4 layer=vec4(0.);
      float blink=max(.065,(1.-.86*pow(max(0.,cos((time-.80)*1.21)),150.))*(1.-.93*closeLids));
      float look=.011*sin(time*.87)+.004*sin(time*2.07)+.038*gaze;
      for(int i=0;i<2;i++){
        float s=float(i)*2.-1.;vec2 e=p-vec2(s*.268,.68+s*.009+.018*interest);
        e.x+=s*.105*e.y;e.y/=(blink*(1.+.14*interest));
        e.x*=1.+e.y*.8;
        float contour=length(e/vec2(.134+(s+.3)*.003,.144+s*.003))-1.;
        paint(layer,vec3(.128,.042,.023),mark(contour));
        paint(layer,vec3(.90,.76+.10*e.y,.55),mark(contour+.080));
        vec2 d=e-vec2(.010+look,.010+.005*cos(time*1.18)+.031*liftGaze);
        float pupil=length(d/vec2(.037,.044))-1.;
        paint(layer,vec3(.036,.019,.013),mark(pupil));
        float glint=length((d-vec2(-.008,.012))/vec2(.006,.007))-1.;
        paint(layer,vec3(.80,.53,.29),mark(glint)*.34);
      }
      float shape=clamp(.46+.32*sin(time*1.77-.8)+.07*sin(time*3.1)+.21*interest,0.,1.);
      float px=(p.x-.012)/(.147-.019*shape);
      float mid=.283-.008*px*px+.067*bite;
      vec2 m=vec2(px,(p.y-mid)/(.009+.007*shape+.138*bite));
      m.y+=.05*px;
      float lip=length(m)-1.;
      paint(layer,vec3(.27,.036,.018),mark(lip));
      paint(layer,mix(vec3(.35,.041,.023),vec3(.72,.085,.045),1.-smoothstep(-.9,.3,m.y)),mark(lip+.10));
      float tongue=length((m-vec2(.1,-.79))/vec2(.70,.37))-1.;
      paint(layer,vec3(.90,.225,.080),min(mark(tongue),mark(lip+.12))*.89);
      if(layer.a<.01)discard;ALBEDO=layer.rgb*1.103; ALPHA=layer.a;
    }
void vertex(){ face=VERTEX.xy; }
