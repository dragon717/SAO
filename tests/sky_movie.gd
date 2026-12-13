extends SceneTree
## Record actual runtime input and audio via --write-movie. No forced changes
## of stage, reservoir or weather. Full take includes the QTE and the return.
var game
var out:=OS.get_environment("SAO_SHOTS")
var variant:=OS.get_environment("SAO_SUBJECTS")

func _initialize() -> void: call_deferred("run")

func key(code:int) -> void:
	var event:=InputEventKey.new()
	event.physical_keycode=code
	event.pressed=true
	game._unhandled_input(event)
	event.pressed=false
	game._unhandled_input(event)

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		quit(1)
		return
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.player.position=Vector3(11.19,.04,3.92)
	game.player.rotation.y=.32
	game.player.pitch=-.13
	game.player.set_view(variant!="eyes")
	game.select_slot(game.Arts.WATER)
	game.flight.opening=1.
	game.status_time=0.
	var rite=game.rite
	for n in 654:
		if n in [25,85,148,223,319]: key(KEY_Q)
		game._physics_process(1./30.)
		if n%30==0: print(n," stage ",rite.stage," supply ",rite.moisture," y ",game.player.position.y)
		await RenderingServer.frame_post_draw
		if n in [18,43,77,123,164,203,261,300,332,346,363,366,376,412,450,466,478,484,496,505,521,536,548,555,562,568,573,588,633]:
			if root.get_texture().get_image().save_png(out.path_join("sky-%03d.png"%n))!=OK:
				quit(1)
				return
	var success:bool=not rite.running() and rite.confirmations==4 and rite.sky_water<.2 and game.land.moisture.size()>10
	print("Sky take ", "complete" if success else "failed")
	game.sound.muted=true
	for i in 6:
		if OS.get_cmdline_args().find("--write-movie")<0: OS.delay_msec(18)
		await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit(0 if success else 1)
