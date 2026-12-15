extends SceneTree
# Runs against both the initial checkout and the current one. Capture only
# (the player never experiences these inspection camera moves in XR).
var game
var camera:Camera3D
var out:=OS.get_environment("SAO_SHOTS")
var frames:=maxi(4,OS.get_environment("SAO_FRAMES").to_int())
var now:=false
var errors:=0
var views:=0

func _initialize() -> void:
	call_deferred("run")

func snap(label:String,n:int) -> void:
	await RenderingServer.frame_post_draw
	var img:=root.get_texture().get_image()
	var path:=out.path_join("%s-%04d"%[label,n])
	var err:=img.save_png(path+".png") if frames<=12 else img.save_jpg(path+".jpg",.968)
	if err!=OK:
		printerr("ERROR saving ",path)
		errors+=1
	views+=1

func orbit(label:String,pivot:Vector3,radius:float,lift:float,yaw:float,fov:float) -> void:
	camera.fov=fov
	for i in frames:
		if frames>12:
			var dt:=1./30.
			if label in ["swordsman","face"]:
				game.player.avatar.rig.animate(dt,0.)
				if game.player.avatar.has_method("fabric"): game.player.avatar.fabric(dt,game)
			if now:
				game.land.advance_weather(dt,1.,0.)
				game.guests.clock+=dt
				game.guests.pose(true)
				game.flight.t+=dt
				game.flight.pose()
				if label=="broom": pivot=game.guests.actors[3].position+Vector3.UP*1.06
				if label=="dust": pivot=game.guests.sprites[6].position+Vector3.UP*.043
				if label=="grove": pivot=game.guests.sprites[1].position+Vector3.UP*.11
		var phase:=TAU*i/frames
		var a:=phase+yaw
		camera.position=pivot+Vector3(sin(a)*radius,lift+.035*radius*sin(phase),cos(a)*radius)
		camera.look_at(pivot)
		if i==0:
			for k in 4: await RenderingServer.frame_post_draw
			print(label," draws ",Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME),
				" primitives ",Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME))
		await snap(label,i)

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		printerr("Set SAO_SHOTS and use a graphics renderer.")
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	await process_frame
	game.set_physics_process(false)
	game.sound.muted=true
	now="guests" in game
	camera=game.vista
	camera.current=true
	game.hud.hide()
	game.player.first_hand.hide()
	if now:
		if "arrival" in game:game.arrival.finish(game)
		game.flight.opening=1.
		game.flight.bird.hide()
		game.land.weather_time=3.
		game.land.advance_weather(0.,1.)
		game._meadow_light()
		game.guests.clock=1.01
		game.guests.pose(true)
	var which:=OS.get_environment("SAO_SUBJECTS").split(",",false)
	if which.is_empty() or "world" in which:
		await orbit("bank",Vector3(13.,.78,3.28),3.56,1.05,.12,67.)
		await orbit("hill",Vector3(-26.,10.25,17.),13.7,5.6,0.,66.)
		await orbit("field",Vector3(-.5,1.55,7.9),2.55,.16,.16,68.)
	if now and (which.is_empty() or "guests" in which):
		var guests=game.guests
		guests.response[0]=2.8
		guests.pose()
		for i in 4:
			var actor:Node3D=guests.actors[i]
			var center:Vector3=actor.global_position+Vector3.UP*[1.31,1.0,1.11,1.06][i]
			await orbit(["forest","mask","turnip","broom"][i],center,[3.51,2.72,2.28,2.62][i],.22,actor.rotation.y,59. if i==2 else 49.)
		game.flight.bird.show()
		game.flight.bird.position=Vector3(0,1.34,7.)
		game.flight.bird.rotation=Vector3.ZERO
		await orbit("ember",game.flight.bird.position+Vector3.UP*.062,.442,.018,0.,42.)
		game.flight.bird.hide()
		await orbit("grove",guests.sprites[1].position+Vector3.UP*.11,.89,.648,0.,43.)
		for item in guests.sprites.slice(3):item.visible=item==guests.sprites[6]
		await orbit("dust",guests.sprites[6].position+Vector3.UP*.041,.47,.146,0.,41.)
		for item in guests.sprites.slice(3):item.show()
	if which.is_empty() or "hero" in which:
		game.player.set_view(true)
		camera.current=true
		game.player.position=Vector3(.1,.035,8.6)
		game.player.avatar.rig.animate(.8,0.)
		await orbit("swordsman",game.player.position+Vector3.UP*.979,2.74,.18,PI,44.)
		await orbit("face",game.player.position+Vector3.UP*1.663,.66,.02,PI,42.)
	print("Orbit captures ",views," errors ",errors)
	game.queue_free()
	await process_frame
	quit(1 if errors>0 else 0)
