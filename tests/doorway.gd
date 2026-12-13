extends SceneTree
## Starts outside both timber houses and walks in using the normal input path.
var game
var failures:=0
var checks:=0
var folder:=OS.get_environment("SAO_SHOTS")
var film:=OS.get_environment("SAO_SUBJECTS")=="film"
var render:=false
const DT:=1./60.

func _initialize() -> void:call_deferred("run")
func assert_that(ok:bool,label:String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL  ",label)
	else:print("PASS  ",label)

func walk(down:bool) -> void:
	var input:=InputEventKey.new()
	input.keycode=KEY_W
	input.physical_keycode=KEY_W
	input.pressed=down
	Input.parse_input_event(input)
	Input.flush_buffered_events()

func room(tag:String,anchor:Vector3,heading:float) -> void:
	var transform:=Transform3D(Basis(Vector3.UP,heading),anchor)
	var player=game.player
	var camera:Camera3D=game.vista
	# Inspect through the opening from the inner wall. The view stays fixed
	# while the actual CharacterBody3D goes from outside to inside.
	player.transform=transform*Transform3D(Basis.IDENTITY,Vector3(.0,.045,4.86))
	player.velocity=Vector3.ZERO
	player.pitch=-.081
	player.update_camera(0.)
	player.avatar.rig.reset_fabric()
	camera.current=true
	camera.fov=62.
	camera.near=.038
	camera.global_position=transform*Vector3(-.17,1.246,-1.607)
	camera.look_at(transform*Vector3(.0,.996,1.724))
	game.flight.bird.hide()
	var through:=false
	var closest:=10.
	var blocked:=0
	for n in 139:
		if n==26:walk(true)
		if n==82:walk(false)
		await physics_frame
		game._physics_process(DT)
		var at:Vector3=transform.affine_inverse()*player.global_position
		through=through or at.z<1.297
		closest=minf(closest,at.z)
		if n>38 and n<80 and absf(player.velocity.z)<1.:blocked+=1
		if render:
			if film or n in [14,55,68,76,83,115]:
				await RenderingServer.frame_post_draw
				if n in [14,55,68,76,83,115]:
					var image:=root.get_texture().get_image()
					if image.save_png(folder.path_join("%s-%03d.png"%[tag,n]))!=OK:failures+=1
	walk(false)
	print(tag," local z ",closest," blocked ticks ",blocked)
	assert_that(through and closest<1.11 and closest>-.73,tag+" walked through")
	assert_that(blocked==0,tag+" kept moving across the threshold")
	assert_that(player.is_on_floor(),tag+" settled on the floor")

func run() -> void:
	render=not folder.is_empty() and DisplayServer.get_name()!="headless"
	if render:DirAccess.make_dir_recursive_absolute(folder)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.player.set_view(true)
	game.hud.hide()
	game.sound.muted=not film
	game.flight.opening=1.
	var config:Dictionary=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/meadow-layout.json"))
	for tag in ["cottage","farm"]:
		var info:Array=config[tag].position
		await room(tag,Vector3(info[0],info[1],info[2]),.11 if tag=="cottage" else -.32)
	print(checks," door checks, ",failures," failed")
	game.sound.muted=true
	for n in 6:await process_frame
	game.queue_free()
	for n in 3:await process_frame
	quit(int(failures>0))
