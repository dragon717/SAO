extends SceneTree
## Record 900 consecutive frames, using the real steering and flight inputs.
## A camera rail is the only scripted transform during this take.
var game
var keep
var directory:=OS.get_environment("SAO_SHOTS")

func _initialize():call_deferred("run")

func key(code:int,pressed:=true):
	var event:=InputEventKey.new()
	event.physical_keycode=code
	event.pressed=pressed
	game._unhandled_input(event)

func rail(t:float):
	var up:=smoothstep(2.4,7.9,t)
	var down:=smoothstep(8.,14.9,t)
	var az:=2.16+.13*smoothstep(-.2,3.5,t)+2.1*smoothstep(2.4,8.1,t)-1.99*down
	var tilt:float=-.116+.419*up-.324*down+.13*smoothstep(.1,3.,t)*(1.-up)
	var dist:=36.1+2.*up-2.2*down
	var target:Vector3=keep.origin+Vector3.UP*(8.26+.75*smoothstep(0.,4.,t)+keep.flight.height)
	var cam:Camera3D=game.vista
	cam.current=true
	cam.fov=40.
	cam.position=target+Vector3(sin(az)*cos(tilt),sin(tilt),cos(az)*cos(tilt))*dist
	cam.look_at(target,Vector3.UP)

func sample_shot() -> bool:return "--check-angles" in OS.get_cmdline_user_args()

func run():
	if directory.is_empty() or DisplayServer.get_name()=="headless":
		quit(2)
		return
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.hud.hide()
	root.msaa_3d=Viewport.MSAA_4X
	# The reference uses its 8K texture for sustained close inspection.
	# Load it up front for a supersampled desktop take, never on a headset.
	if not sample_shot():
		game.keep.hull.enamel.set_shader_parameter("paint",load(game.keep.hull.HD))
		game.keep.hull.sharp=true
	game.guests.hide()
	game.flight.opening=1.
	game.next_style()
	keep=game.keep
	game.player.rotation.y=PI*.5
	key(KEY_E)
	key(KEY_E,false)
	rail(0.)
	for warm in 8:await RenderingServer.frame_post_draw
	key(KEY_W)
	var sample:=sample_shot()
	var peak:=0.
	var wing:=0.
	var stages:=[]
	for n in 900:
		if game.mode=="pause":
			game.begin()
			if n<162 or n>=428 and n<450 or n>=838:key(KEY_W)
		match n:
			162,450:key(KEY_W,false)
			164,486:
				key(KEY_SPACE)
				key(KEY_SPACE,false)
			428,838:key(KEY_W)
			552:game.flight.awaken(game,Vector3(game.land.stream_x(4.),game.land.WATER_Y,4.))
		rail(n/60.)
		game._physics_process(1./60.)
		peak=maxf(peak,keep.flight.height)
		wing=maxf(wing,keep.flight.spread)
		if not keep.stage in stages:stages.append(keep.stage)
		if n%60==0 or n==899:print(n," pilot=",keep.pilot," stage=",keep.stage," at=",keep.origin," height=",keep.flight.height," land=",keep.open_ground(keep.origin)," hits=",keep.contacts)
		if not sample or n%30==0 or n==899:
			await RenderingServer.frame_post_draw
			if sample:root.get_texture().get_image().save_jpg(directory.path_join("angle%03d.jpg"%(n/2)),.94)
	var ok:bool=keep.pilot and stages.size()==7 and keep.stage==0 and peak>=11.99 and wing==1. and keep.landing_contacts==4 and keep.contacts>8
	print("HOWL TAKE ",ok," stages ",stages," height ",peak," contacts ",keep.contacts," feet down ",keep.landing_contacts)
	game.sound.muted=true
	game.keep.effects.silence()
	for i in 18:await process_frame
	game.queue_free()
	for i in 4:await process_frame
	quit(0 if ok else 1)
