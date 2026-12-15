extends SceneTree
## Same three camera paths for the supplied details, before and after edits.
## One six-second revolution, then a two-second check from another height.
const DT:=1./30.
var game
var camera:Camera3D
var out:=OS.get_environment("SAO_SHOTS")
var film:=OS.get_environment("SAO_FRAMES").to_int()>=240
var written:=0

func _initialize() -> void:call_deferred("run")

func take(subject:String) -> void:
	var v=game.guests
	var flame=game.flight
	flame.bird.visible=subject=="ember"
	flame.bird.position=Vector3(0.,1.34,7.)
	flame.bird.rotation=Vector3.ZERO
	var focus:Node3D={"broom":v.actors[3],"dust":v.sprites[6],"ember":flame.bird}[subject]
	# At the scale of the smallest guest the lens would travel straight
	# through a neighbour. Isolate the subject only in the review camera.
	for sprite in v.sprites:
		sprite.visible=subject!="dust" or sprite==focus
	for n in 240:
		var u:=float(n)/180.
		var low:=smoothstep(180.,227.,n)
		if subject=="broom" and n==47: v.interact(game,3)
		v.step(DT,Transform3D(Basis.IDENTITY,Vector3(0,1.6,11.4)),game.elements)
		flame.t+=DT
		flame.pose()
		game.land.advance_weather(DT,1.)
		var center:=focus.global_position
		var height:=.1
		var radius:=1.
		var angle:=TAU*minf(1.,u)
		match subject:
			"broom":
				center+=Vector3.UP*.84
				angle+=-2.33-.57*low
				radius=1.78-.51*low
				center.y-=.17*low
				height=.14-.59*low
				camera.fov=46.
			"dust":
				center+=Vector3.UP*.041
				radius=.212
				height=.162+.148*sin(angle)+1.14*low
				camera.fov=36.
			"ember":
				center.y+=.036-.046*low
				radius=.418-.105*low
				height=.046+.18*sin(angle)-1.36*low
				camera.fov=33.
		if not film and n not in [0,20,44,68,90,113,135,157,179,199,217,238]:continue
		angle+=focus.rotation.y
		camera.global_position=center+Vector3(sin(angle)*cos(height),sin(height),cos(angle)*cos(height))*radius
		camera.look_at(center)
		if n==0:
			for i in 4:await RenderingServer.frame_post_draw
		await RenderingServer.frame_post_draw
		var image:=root.get_texture().get_image()
		var path:=out.path_join("%s-%03d"%[subject,n])
		var result:=image.save_jpg(path+".jpg",.979) if film else image.save_png(path+".png")
		if result!=OK:
			printerr("FAIL  could not save ",path)
			quit(1)
			return
		written+=1
	print(subject," frames recorded, total ",written)

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	game.begin()
	game.hud.hide()
	game.player.first_hand.hide()
	game.flight.opening=1.
	game._meadow_light()
	camera=game.vista
	camera.current=true
	camera.near=.008
	for name in ["broom","dust","ember"]:await take(name)
	var ok:=written==(720 if film else 36)
	if ok:print("Guest details verified")
	game.queue_free()
	for n in 4:await process_frame
	quit(0 if ok else 1)
