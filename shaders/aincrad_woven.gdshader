shader_type spatial;
render_mode cull_disabled, diffuse_burley, specular_schlick_ggx;
#define SOLID_SURFACE
#include "res://shaders/aincrad_surface.gdshaderinc"
