shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_disabled;
#include "res://shaders/meadow_wind.gdshaderinc"
uniform sampler2D field : filter_nearest,repeat_disable;
uniform vec3 walker;
uniform vec3 hull;
uniform vec3 breeze;
uniform float opening;
uniform vec4 pad;
varying vec3 dye;
varying float head;
void vertex(){
 vec3 root=MODEL_MATRIX[3].xyz;
 vec3 state=textureLod(field,(root.xz+64.)/128.,0.).rgb;
 float t=clamp(VERTEX.y/.59,0.,1.);
 float phase=INSTANCE_CUSTOM.r*6.283;
 float gust=meadow_wind(root.xz);
 vec2 rad=root.xz-hull.xz;
 float ripple=sin(2.8*length(rad)-world_time*5.4)*exp(-.132*length(rad));
 vec2 wind=vec2(.157,.082)*gust+.012*breeze.xz+.026*vec2(sin(phase+world_time*3.),cos(phase+world_time*2.61));
 vec2 away=root.xz-walker.xz;
 float brush=(1.-smoothstep(.09,.86,length(away)))*(1.-smoothstep(.35,1.,abs(walker.y-root.y)));
 vec2 shift=wind+normalize(rad+vec2(.001))*ripple*.079+away*.82*brush;
 mat2 basis=mat2(MODEL_MATRIX[0].xz,MODEL_MATRIX[2].xz);
 VERTEX.xz+=transpose(basis)*shift*t*t;
 if(UV.x>.55){
  VERTEX.y+=dot(VERTEX.xz-vec2(.044,.021),vec2(.16*sin(phase),.35*cos(phase))-.94*wind);
  VERTEX.y+=.0031*sin(world_time*5.56+phase+VERTEX.x*39.);
 }
 VERTEX.y*=1.-brush*.46-dot(shift,shift)*.59;
 float lift=mix(1.,smoothstep(1.78,2.24,length(root.xz-pad.xy)),pad.w);
 VERTEX*=lift*(1.-state.r)*smoothstep(-1.,1.2,opening*82.-distance(root.xz,vec2(.2,11.4)))*(1.+.23*state.b);
 head=UV.x;
 dye=head<.1 ? vec3(.046,.219,.034) : (head<.55 ? vec3(.92,.344,.028) : COLOR.rgb*head);
 dye=mix(dye,vec3(.6,.83,.94),state.g*.78)*(.84+.28*INSTANCE_CUSTOM.g);
 NORMAL=normalize(mix(NORMAL,vec3(0.,1.,0.),.57)-vec3(wind.x,0.,wind.y)*t);
}
void fragment(){
 ALBEDO=dye;
 ROUGHNESS=.78;
 BACKLIGHT=dye*(.24+head*.42);
 EMISSION=dye*.061*head;
}
