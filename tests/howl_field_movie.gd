extends "res://tests/howl_cabin_movie.gd"
## At 24 fps the first 18 seconds use the in-game I shot, followed by
## an independent camera across the very same field, in the same take.
func run():
	headless=DisplayServer.get_name()=="headless"
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.set_process_unhandled_input(false)
	game.begin()
	game.hud.hide()
	game.guests.hide()
	game.flight.opening=1.
	game.next_style()
	game.sound.muted=true
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	k=game.keep
	p=game.player
	c=k.cabin
	p.rotation.y=PI*.5
	tap(KEY_E)
	var normal:float=k.lens.fov
	tap(KEY_I)
	ensure(k.field_take.active and k.field_take.count>800,"Play live field take")
	print("FLOWERS ",k.field_take.count)
	if not headless:
		for n in 6:await RenderingServer.frame_post_draw
	var companion:=Camera3D.new()
	game.add_child(companion)
	companion.far=265.
	companion.near=.036
	var extra:=CameraAttributesPractical.new()
	companion.attributes=extra
	extra.dof_blur_far_enabled=true
	extra.dof_blur_far_transition=3.2
	extra.dof_blur_amount=.067
	var complete:="--full" in OS.get_cmdline_user_args()
	for n in 792:
		wake()
		if n==0:button(true)
		if n==66:button(false)
		if n==190:tap(KEY_SPACE)
		if n==451:tap(KEY_B)
		if n==437:
			ensure(not k.field_take.active and is_equal_approx(k.lens.fov,normal),"Return normal helm optics")
			tap(KEY_SPACE)
		if n==510:tap(KEY_B)
		game._physics_process(1./24.)
		if n>=432:
			companion.current=true
			var t:=(n-432)/360.
			var lift:=smoothstep(.515,1.,t)
			var base:Vector3=k.field_take.ring+Vector3(-3.14+t*6.38,0,-1.731+sin(t*4.42)*.496)
			companion.position=k.ground(base)+UP*(.964+lift*4.13+.062*sin(8.47*t))
			var look:Vector3=k.ground(base+Vector3(.174-.43*t,0,1.04))+UP*.457
			look=look.lerp(Vector3(9.4,1.5,6.21),lift)
			companion.look_at(look,UP)
			companion.fov=41.+12.*lift
			extra.dof_blur_far_distance=1.39+lift*26.
			extra.dof_blur_amount=.073-.06*lift
		if n%48==0:print("AT ",n," stage ",k.stage," live ",k.field_take.active)
		if not headless and (complete or n%24==0):
			await RenderingServer.frame_post_draw
			if not output.is_empty():root.get_texture().get_image().save_jpg(output.path_join("%04d.jpg"%n),.965)
	ensure(k.stage==0,"Return to meadow")
	tap(KEY_I)
	tap(KEY_I)
	ensure(not k.field_take.active and is_equal_approx(k.lens.fov,normal),"Interrupt camera")
	k.release(game)
	game.keep.effects.silence()
	print("FIELD TAKE ",errors," errors")
	game.queue_free()
	for i in 5:await process_frame
	quit(0 if errors==0 else 1)
