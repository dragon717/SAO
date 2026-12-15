extends SceneTree
## Five live six-second shots. Input is scripted, rendering and simulation use
## the shipping world. For the orbit series, see tests/orbit.gd.
var game
var camera:Camera3D
var out:=OS.get_environment("SAO_SHOTS")
const DT:=1./30.

func _initialize() -> void:
	call_deferred("run")

func aim(at:Vector3) -> void:
	var dir:Vector3=game.player.eye.global_position.direction_to(at)
	game.player.rotation.y=atan2(-dir.x,-dir.z)
	game.player.pitch=asin(dir.y)
	game.player.update_camera(0.)

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	var film:=OS.get_environment("SAO_SUBJECTS")=="film"
	game.sound.muted=not film
	game.begin()
	game.player.first_hand.hide()
	game.hud.hide()
	game.set_physics_process(false)
	game.flight.opening=1.
	camera=game.vista
	camera.fov=62.
	camera.current=true
	var river:=Vector3(game.land.stream_x(3.),game.land.WATER_Y,3.)
	var contact:=Vector3(-3.75,1.2,6.3)
	for n in 900:
		var k:=n%180
		var u:=float(k)/180.
		if n<180:
			camera.position=Vector3(11.68+u*.76,1.28,4.85)
			camera.look_at(river+Vector3(0,.24,-.57))
			if k in [27,102]:
				var p:=river+Vector3(-.69 if k==27 else .48,0,.16)
				game.land.river.finger(game.land,&"probe",p+Vector3.UP*.08,DT)
				game.land.river.finger(game.land,&"probe",p-Vector3.UP*.07,DT)
			if k==65: game._impact(game.Arts.WIND,river,.75,Vector3.FORWARD)
		elif n<360:
			var visitor:=0 if k<100 else 1
			if visitor==0:
				camera.position=contact+Vector3(1.53-u*1.41,.47,2.5-u*.61)
				camera.look_at(contact+Vector3.UP*.18)
			else:
				camera.position=game.guests.CENTERS[1]+Vector3(-1.54,.98+u*.48,1.67)
				camera.look_at(game.guests.CENTERS[1]+Vector3.UP*1.26)
			if k in [26,125]:
				game.guests.touch(game,&"probe",game.guests.target(visitor))
		elif n<540:
			if not k:
				game.player.position=Vector3(9.71,.04,4.86)
				aim(river)
				game.flight.call_bird(game)
			if k==33: game.flight.send(game)
			camera.global_transform=game.player.eye.global_transform
			camera.rotation.x+=smoothstep(.27,.9,u)*.22
		elif n<720:
			if not k:
				game.reset_meadow()
				game.hud.show()
				game.menu()
				game.hud.select_category(4)
				game.open_glass_lab()
			game.hud.glass.thickness=.12+.86*pow(sin(u*PI),2.)
			game.move_glass_view(u*6.)
			game.hud.queue_redraw()
		else:
			if not k:
				game.hud.hide()
				game.begin()
				game.player.position=Vector3(-1.,.06,1.2)
				aim(Vector3(-3.25,2.1,-11.))
				game.player.set_view(true)
				game.select_slot(game.Arts.EXPLOSION)
				game.player.camera.current=true
			if k==12: game.start_cast()
			if k==106:
				game.select_slot(game.Arts.TIME)
				game.start_cast()
			if k==174: game.release_cast()
		game._physics_process(DT)
		await RenderingServer.frame_post_draw
		if not film and root.get_texture().get_image().save_jpg(out.path_join("motion-%04d.jpg"%n),.968)!=OK:
			quit(1)
			return
	print("Motion complete")
	game.sound.muted=true
	for k in 4: await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit()
