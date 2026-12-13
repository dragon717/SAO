shader_type spatial;
render_mode cull_disabled, specular_disabled;
// Both eyes use the same increasing chart. Highlights stay on the same
// side under binocular viewing. The upper edge is a real deforming lid.
instance uniform vec2 gaze : instance_index(3) = vec2(0.);
uniform vec3 iris_dark : source_color = vec3(.106,.100,.157);
uniform vec3 iris_low : source_color = vec3(.407,.453,.559);
#include "res://shaders/iris_chart.gdshaderinc"
void fragment(){
    ALBEDO=iris_chart(UV,gaze,iris_dark,iris_low);
    EMISSION=ALBEDO*vec3(.576,.561,.546);
    ROUGHNESS=.41;
}
void light(){
    float ndl=max(0.,dot(NORMAL,LIGHT));
    float wet=pow(max(0.,dot(VIEW,reflect(-LIGHT,NORMAL))),31.);
    DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*(.34+.317*ndl)/PI;
    SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*wet*.011;

}
