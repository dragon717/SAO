extends SceneTree

# Fixed eye-height views of the actual packed level. Pass a unique output directory.
func _initialize() -> void:
	call_deferred("run")

func shot(label:String) -> void:
	for i in 5: await RenderingServer.frame_post_draw
	var path:=OS.get_environment("SAO_SHOTS").path_join(label+".png")
	var frame:=root.get_texture().get_image()
	if frame.save_png(path)!=OK:
		printerr("Cannot save ",path)
		quit(1)
	print("SHOT ",path," ",frame.get_size()," ",Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)," draws")

func run() -> void:
	var directory:=OS.get_environment("SAO_SHOTS")
	if directory.is_empty() or DisplayServer.get_name()=="headless":
		printerr("Set SAO_SHOTS and use a graphics renderer.")
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(directory)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	var game=current_scene
	await process_frame
	game.set_physics_process(false)
	game.sound.muted=true
	game.flight.opening=1.
	game.land.advance_weather(0.,1.)
	game._meadow_light()
	var camera:Camera3D=game.vista
	var full:="--review" in OS.get_cmdline_user_args()
	if full: await shot("title")
	game.hud.hide()
	camera.current=true
	camera.fov=69
	camera.position=Vector3(11.05,1.65,6.0)
	camera.look_at(Vector3(14.8,.27,-.5))
	await shot("bank")
	camera.position=Vector3(10.0,1.65,2.9)
	camera.look_at(Vector3(14.3,-.65,1.7))
	await shot("shallows")
	if full:
		camera.position=Vector3(.2,1.65,11.4)
		camera.look_at(Vector3(.8,2.15,-4))
		await shot("field")
		game.hud.show()
		game.menu()
		game.hud.select_category(4)
		game.open_glass_lab()
		game.hud.glass.thickness=.78
		await shot("glass")
		game.close_glass_lab()
		for i in 35: await process_frame
		await shot("menu")
	quit()
