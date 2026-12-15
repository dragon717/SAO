// Adapted from supplied howls-moving-castle 5b24c87, src/calcifer.js.
shader_type spatial;
render_mode unshaded, depth_draw_never, fog_disabled;
// Preserve scene-linear radiance for the shared AgX and glow pass.
uniform sampler3D densityMap : filter_linear,repeat_disable;
uniform sampler3D turbulenceMap : filter_linear,repeat_enable;
uniform float time;
uniform float flare;
uniform vec2 draft;
varying vec3 samplePosition;
varying vec3 eyePosition;
const vec3 lo=vec3(-1.25,-.26,-.83), hi=vec3(1.25,2.23,.83);
void fragment(){
  vec3 ray=normalize(samplePosition-eyePosition);
  vec3 a=(lo-eyePosition)/ray, b=(hi-eyePosition)/ray;
  vec3 nearPlane=min(a,b),farPlane=max(a,b);
  float entry=max(max(nearPlane.x,nearPlane.y),nearPlane.z);
  float leave=min(min(farPlane.x,farPlane.y),farPlane.z);
  entry=max(entry,0.0);
  float stepLength=(leave-entry)/26.0;
  float dither=fract(52.9829189*fract(dot(vec2(FRAGCOORD.x,VIEWPORT_SIZE.y-FRAGCOORD.y),vec2(.06711056,.00583715))));
  vec3 q=eyePosition+(entry+(.04+.92*dither)*stepLength)*ray;
  vec3 light=vec3(0.);float transmittance=1.;
  for(int j=0;j<26;j++){
    float h=clamp(q.y*.55,0.,1.);
    vec3 p=q;
    vec3 broad=texture(turbulenceMap,q*vec3(.075,.061,.074)+vec3(.21,-time*.052,.38)).rgb-.5;
    vec3 finer=texture(turbulenceMap,q*vec3(.16,.14,.19)+vec3(.51,-time*.089,.11)).rgb-.5;
    p.xz-=draft*(h*h*.27+.018*h);
    p.x+=h*h*(.12*sin(time*2.12+q.y*2.2)+.065*sin(time*3.20-q.y*3.8));
    p.z+=h*h*.09*cos(time*1.7-q.y*3.6);
    p+=broad*(.055+.33*h)+finer*(.023+.115*h);
    p.y=(p.y-.05)/(1.+.035*sin(time*2.52)+.022*sin(time*4.1))+.05;
    float field=texture(densityMap,(p-lo)/(hi-lo)).r*.85-.4;
    float mantle=smoothstep(-.067,-.006,field)*(.033+.031*broad.g);
    float edgeWidth=max(.030,stepLength*.45);
    float density=(mantle+.93*smoothstep(-edgeWidth*.55,edgeWidth,field))*(1.-smoothstep(1.28,2.12,p.y)*.21);
    density*=smoothstep(-.17+.058*broad.g+.030*sin(8.9*p.x+1.9*time),.045,p.y);
    if(density>.002){
      float core=1.-smoothstep(.12,.91,length(vec2((p.x+.010)*1.03,(p.y-.53)*1.08)));
      float frontWarmth=core*(.58+.42*smoothstep(-.27,.33,p.z));
      float line=p.x+.12*sin(p.y*5.2-time*2.5)+.085*sin(p.y*8.1+time*1.7)+.15*broad.r;
      float ribbon=exp(-62.*(line+.16)*(line+.16))+.83*exp(-85.*(line-.275)*(line-.275));
      float rise=smoothstep(.58,1.08,p.y)*(1.-smoothstep(1.59,1.92,p.y));
      float eddy=sin(12.*p.y-.20*time+2.0*sin(6.1*p.x-2.2*time)+broad.g*2.8);
      float temperature=clamp(.32*smoothstep(-.045,.23,field)+.67*frontWarmth+.18*(1.-h)+.12*broad.b+.055*finer.b+.49*ribbon*rise+.080*eddy*rise-.084*smoothstep(.94,1.67,p.y),0.,1.);
      vec3 fringe=vec3(.68,.019,.010), crimson=vec3(1.00,.033,.013);
      vec3 tangerine=vec3(1.49,.121,.019), amber=vec3(1.97,.358,.035), cream=vec3(2.36,.86,.155);
      vec3 color=mix(fringe,crimson,smoothstep(.0,.28,temperature));
      color=mix(color,tangerine,smoothstep(.27,.59,temperature));
      color=mix(color,amber,smoothstep(.54,.82,temperature));
      color=mix(color,cream,smoothstep(.73,1.,temperature)*(.90+.065*finer.b));
      float edgeHeat=smoothstep(-.080,.055,field);
      color*=.79+.21*edgeHeat;
      color=mix(color,vec3(2.11,.724,.058),flare*.448);
      float opacity=1.-exp(-density*stepLength*8.65);
      light+=transmittance*opacity*color;
      transmittance*=1.-opacity;
    }
    q+=ray*stepLength;
  }
  float alpha=1.-transmittance;
  if(alpha<.007)discard;
  ALBEDO=light/max(alpha,.001)*vec3(.781,.772,.688); ALPHA=alpha;
}
void vertex(){ samplePosition=VERTEX; eyePosition=(inverse(MODELVIEW_MATRIX)*vec4(0.,0.,0.,1.)).xyz; }
