shader_type canvas_item;
render_mode unshaded;
#include "res://shaders/focus_lens.gdshaderinc"

void fragment(){
	COLOR=focus_at(UV,SCREEN_UV,SCREEN_PIXEL_SIZE,vec2(0.));
}
