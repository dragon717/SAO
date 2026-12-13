shader_type canvas_item;
render_mode unshaded;
#include "res://shaders/liquid_field.gdshaderinc"
#include "res://shaders/liquid_scene.gdshaderinc"
void fragment(){
	COLOR=transmit(UV*vec2(1280.,720.),SCREEN_UV,SCREEN_PIXEL_SIZE,vec2(0.));
}
