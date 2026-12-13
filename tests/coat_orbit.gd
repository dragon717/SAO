extends SceneTree
## A controlled A/B test of the same 3D subject and the exact same timeline.
## First pass: the base mesh with analytical material. Second: local coat,
## secondary motion, rime, ignition, learned response and surface highlights.
const DT:=1./30.
var game
var actor:Node3D
var lens:Camera3D
var out:=OS.get_environment("SAO_SHOTS")
var frames:=maxi(8,OS.get_environment("SAO_FRAMES").to_int())
var film:=OS.get_environment("SAO_SUBJECTS")=="film"
var checkpoints:=[]
var failed:=0

func _initialize() -> void: call_deferred("run")

func orbit(effect:int,on:bool) -> void:
	var a=game.appearance
	var climate=game.elements.coats[0]
	var mark:Vector3=game.guests.target(0)
	var origin:Vector3=actor.position+Vector3.UP*1.246
	var mat:ShaderMaterial=a.source_meshes[0].material_override
	mat.set_shader_parameter("has_pelage",on)
	a.fur[0].visible=on
	a.select("surfels" if on else "mesh",game.elements)
	if effect==2 or effect==3:
		game.aqua.splash(game,mark,1.,Vector3.ZERO)
	for i in frames:
		var fraction:=float(i)/frames
		var distance:float=[2.796,2.341,2.403,2.28][effect]
		var angle:=actor.rotation.y+TAU*(fraction-.132)
		lens.position=origin+Vector3(sin(angle)*distance,.19+.131*sin(TAU*fraction),cos(angle)*distance)
		lens.look_at(origin)
		if i==roundi(frames*.032):
			match effect:
				0: game.guests.interact(game,0)
				1:
					game.elements.hit(game,game.Arts.FIRE,mark,.93,.82)
					game.sound.field.hit(&"ash",mark,-11.,1.12)
				2:
					game.elements.hit(game,game.Arts.FROST,mark,1.,1.)
					game.sound.field.hit(&"rime",mark,-13.,1.21)
				3: game.elements.hit(game,game.Arts.FROST,mark,1.,1.)
		if i==roundi(frames*.135) and effect==3:
			game.elements.hit(game,game.Arts.WIND,mark,.98,.93)
			game.sound.field.hit(&"sweep",mark,-9.)
		if i==roundi(frames*.73):
			if effect==3: game.elements.hit(game,game.Arts.GROWTH,mark,.97,1.)
			if effect==1: game.aqua.splash(game,mark,1.,Vector3.ZERO)
		game.guests.clock+=DT
		game.guests.pose(true)
		game.land.advance_weather(DT,1.)
		game.elements.advance_coats(DT)
		game.appearance.sync(game.elements)
		game.fx.sorcery.particles.step(DT)
		game.sound.mix_world(game,DT)
		await RenderingServer.frame_post_draw
		if i==roundi(frames*.132):
			var label:="毛束" if on else "基底"
			var img:=root.get_texture().get_image()
			var path:=out.path_join("%s-%s.png"%[label,["抚摸","燃烧","冰粒","化霜"][effect]])
			if img.save_png(path)!=OK: failed+=1
		var pose:=[lens.transform,climate.image.get_data().hex_encode().sha256_text()]
		if not on: checkpoints.append(pose)
		elif pose!=checkpoints[effect*frames+i]: failed+=1
	print("Pass ",int(on)," scene ",effect," frames ",frames," total mismatch ",failed)

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		quit(1)
		return
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.reset_meadow()
	game.sound.muted=not film
	game.hud.hide()
	game.player.first_hand.hide()
	game.flight.bird.hide()
	game.flight.opening=1.
	game._meadow_light()
	lens=game.vista
	lens.current=true
	lens.fov=52.
	actor=game.guests.actors[0]
	var saved:Dictionary=game._snapshot()
	for active:bool in [false,true]:
		for k in 4:
			game._restore(saved)
			game.flight.bird.hide()
			await orbit(k,active)
	game.sound.muted=true
	print(frames*4," paired coat frames, ",failed," failed")
	for i in 5: await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit(int(failed>0))
