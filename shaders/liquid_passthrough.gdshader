shader_type spatial;
render_mode unshaded,cull_disabled,fog_disabled,depth_test_disabled,depth_draw_never;
#define SPATIAL_GLASS
#define MIXED_GLASS
#include "res://shaders/liquid_field.gdshaderinc"
#include "res://shaders/liquid_scene.gdshaderinc"
void fragment(){
    vec4 panel=transmit(UV*vec2(1280.,720.),SCREEN_UV,1./VIEWPORT_SIZE,VIEW.xy);
    ALBEDO=panel.rgb;
    ALPHA=panel.a;
}
