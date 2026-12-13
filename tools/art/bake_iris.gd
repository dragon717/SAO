extends SceneTree
## Bake the neutral chart through the very same eye material used in gameplay.
## This is only the portable GLB fallback for editors with no Godot renderer.
func _initialize() -> void:
	call_deferred("paint")

func paint() -> void:
	var panel:=SubViewport.new()
	panel.size=Vector2i(384,192)
	panel.render_target_update_mode=SubViewport.UPDATE_ALWAYS
	panel.disable_3d=true
	root.add_child(panel)
	var rect:=ColorRect.new()
	rect.size=Vector2(panel.size)
	panel.add_child(rect)
	var material:=ShaderMaterial.new()
	material.shader=Shader.new()
	material.shader.code="""shader_type canvas_item;
	render_mode unshaded;
	#include "res://shaders/iris_chart.gdshaderinc"
	void fragment(){
		vec3 p=iris_chart(UV,vec2(.0),vec3(.01095,.01002,.02125),vec3(.13779,.17315,.27257));
		vec3 srgb=mix(12.92*p,1.055*pow(max(p,vec3(0.)),vec3(1./2.4))-.055,step(vec3(.00313),p));
		COLOR=vec4(srgb,1.);
	}"""
	rect.material=material
	for i in 4:await RenderingServer.frame_post_draw
	var frame:=panel.get_texture().get_image()
	if frame.get_pixel(192,96).r>.37 or frame.get_pixel(14,63).r<.68:
		printerr("Eye chart exposure out of bounds")
		quit(1)
		return
	var result:=frame.save_png("res://tools/art/figure/iris.png")
	if result==OK:print("Eye chart ready")
	panel.queue_free()
	await process_frame
	quit(result)
