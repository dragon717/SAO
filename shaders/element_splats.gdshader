shader_type spatial;
render_mode blend_add,cull_disabled,depth_draw_never,specular_disabled;
#include "res://shaders/element_optics.gdshaderinc"
// A local Gaussian in 3D is defined by three scaled axes of the instance.
// C = J * (R S)(R S)^T * J^T. The 2x2 Cholesky factor maps a unit quad
// into this eye's projected ellipse. This is a luminous residual over
// opaque geometry; additive light does not need a global alpha sort.
uniform bool surface_disk=false;
uniform bool coated=false;
uniform sampler2D climate : filter_linear,repeat_enable;
varying float ice;
uniform vec4 element=vec4(.0,.0,.0,1.);
varying vec2 coord;
varying vec3 dye;
varying vec3 film_normal;
varying float weight;

vec2 projected_axis(mat4 projection,vec4 center,vec3 axis){
	vec4 d=projection*vec4(axis,0.);
	return (d.xy*center.w-center.xy*d.w)/max(1e-5,center.w*center.w);
}

void vertex(){
	vec4 center=PROJECTION_MATRIX*MODELVIEW_MATRIX[3];
	vec2 a=projected_axis(PROJECTION_MATRIX,center,MODELVIEW_MATRIX[0].xyz);
	vec2 b=projected_axis(PROJECTION_MATRIX,center,MODELVIEW_MATRIX[1].xyz);
	vec2 c=projected_axis(PROJECTION_MATRIX,center,MODELVIEW_MATRIX[2].xyz);
	vec3 x=vec3(a.x,b.x,c.x);
	vec3 y=vec3(a.y,b.y,c.y);
	float xx=sqrt(dot(x,x)+1.e-9);
	float yx=dot(x,y)/xx;
	float yy=sqrt(max(1.e-9,dot(y,y)-yx*yx));
	coord=VERTEX.xy*2.65;
	float visibility=1.-smoothstep(5.2,9.5,length(MODELVIEW_MATRIX[3].xyz));
	vec3 effect=element.xyz;
	if(coated){
		vec3 root=INSTANCE_CUSTOM.yzw;
		vec4 fur=textureLod(climate,root.xy,0.);
		effect.xy=fur.xz;
	}
	ice=effect.y;
	float gain=max(effect.x,max(effect.y,effect.z));
	vec2 spread=mat2(vec2(xx,yx),vec2(0.,yy))*coord;
	POSITION=center;
	if(surface_disk){
		// Surface-aligned 2D Gaussian. Rasterization interpolates local
		// coordinates perspectively and tests actual tangent-plane depth.
		POSITION=PROJECTION_MATRIX*MODELVIEW_MATRIX*vec4(coord*min(1.,gain*1.5)*visibility,0.,1.);
	}else{
		POSITION.xy+=spread*center.w*min(1.,gain*1.5)*visibility;
	}
	film_normal=normalize(MODELVIEW_MATRIX[2].xyz);
	dye=effect.x*vec3(1.25,.23,.03)+effect.y*vec3(.35,.76,1.08)+element.z*vec3(.57,1.,.29);
	weight=INSTANCE_CUSTOM.x*visibility*element.w;
}
void fragment(){
	float r=dot(coord,coord);
	float falloff=max(0.,exp(-.5*r)-.03);
	NORMAL=normalize(film_normal);
	float facing=smoothstep(.06,.48,dot(NORMAL,VIEW));
	ALBEDO=dye;
	EMISSION=dye*(.18+element.x*.6);
	ALPHA=weight*facing*falloff;
}
void light(){
	vec3 lobes=film_response(NORMAL,LIGHT,VIEW,ice);
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(.38*lobes.x+.22*lobes.y+.84*lobes.z)/PI;
}
