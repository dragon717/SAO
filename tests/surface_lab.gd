extends SceneTree
## Warm up each variant and measure wall-clock frame intervals with the same
## camera path, exposure and frozen world. No PNG readback inside the timer.
var game
var out:=OS.get_environment("SAO_SHOTS")
var camera:Camera3D
var results:=[]
var failed:=0
var cost:=preload("res://tests/render_cost.gd").new()
const FRAMES:=120

func _initialize() -> void:
	call_deferred("run")

func point(phase:float) -> void:
	var target:Vector3=game.guests.CENTERS[0]+Vector3.UP*1.205
	var angle:=.47+.46*sin(phase*TAU)
	camera.position=target+Vector3(sin(angle)*2.14,.28,cos(angle)*2.14)
	camera.look_at(target)

func sample_scene(label:String) -> void:
	for i in 6: await RenderingServer.frame_post_draw
	var img:=root.get_texture().get_image()
	if img.save_png(out.path_join(label+".png"))!=OK: failed+=1

func measure(mode:String,repeat_:int) -> void:
	game.appearance.select(mode,game.elements)
	point(0.)
	if repeat_==0:
		await sample_scene(mode)
		point(.25)
		await sample_scene(mode+"-angle")
		point(.0)
	for k in 40: await RenderingServer.frame_post_draw
	cost.clear()
	var samples:=PackedFloat64Array()
	var t:=Time.get_ticks_usec()
	for n in FRAMES:
		point(float(n)/FRAMES)
		await RenderingServer.frame_post_draw
		var next:=Time.get_ticks_usec()
		cost.sample()
		samples.append((next-t)/1000.)
		t=next
	samples.sort()
	var row:={"mode":mode,"round":repeat_,"intervals":FRAMES,"p50_ms":samples[FRAMES/2],"p95_ms":samples[int(FRAMES*.95)],
		"draws":Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME),
		"primitives":Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)}
	row.merge(cost.summary())
	results.append(row)
	print("MEASURE ",JSON.stringify(row))

func run() -> void:
	if out.is_empty() or DisplayServer.get_name()=="headless":
		quit(1)
		return
	DirAccess.make_dir_recursive_absolute(out)
	cost.start(root)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	game.hud.hide()
	game.flight.bird.hide()
	game.flight.opening=1.
	game._meadow_light()
	game.land.weather_time=3.2
	game.land.advance_weather(.0,1.)
	camera=game.vista
	camera.current=true
	camera.fov=57.
	point(0.)
	await sample_scene("plain")
	game.elements.hit(game,game.Arts.FROST,game.guests.target(0),1.6,1.)
	game.land.paint(game.guests.target(0),1.6,game.land.FROST)
	game.land.refresh_texture()
	for round_ in 3:
		var order:Array=game.Response.MODES.duplicate()
		if round_==1: order.reverse()
		if round_==2: order=order.slice(2)+order.slice(0,2)
		for mode:String in order: await measure(mode,round_)
	# Hold the same pose and light for each lens. Read back only outside timing.
	game.appearance.select("surfels",game.elements)
	await sample_scene("return-to-start")
	point(0.)
	await sample_scene("fixed")
	# Same geometry from a second eye position, without changing any material.
	camera.position+=camera.global_basis.x*.064
	await sample_scene("shift")
	point(0.)
	await sample_scene("return")
	game.player.set_view(true)
	game.player.position=Vector3(.1,.035,8.6)
	game.player.avatar.rig.animate(.82,0.)
	camera.current=true
	camera.position=game.player.position+Vector3(.26,1.62,-.73)
	camera.look_at(game.player.position+Vector3.UP*1.59)
	camera.fov=43.
	for i in 3:
		game.appearance.style(i)
		await sample_scene("portrait%d"%i)
	game.appearance.style(0)
	game.player.set_view(false)
	var p:=Vector3(-.62,.048,4.)
	game.trial.start(p)
	game.trial.actor.position=p
	game.trial.actor.rotation.y=PI
	camera.position=p+Vector3(1.86,.91,2.54)
	camera.look_at(p+Vector3.UP*.78)
	for i in 3:
		game.appearance.style(i)
		await sample_scene("coat%d"%i)
	game.appearance.style(0)
	game.elements.hit(game,game.Arts.FROST,p,1.4,1.)
	game.appearance.sync(game.elements)
	await sample_scene("cold-coat")
	camera.position=Vector3(-3.96,1.71,-.52)
	camera.look_at(Vector3(-6.21,1.46,-4.24))
	for i in 3:
		game.appearance.style(i)
		await sample_scene("walls%d"%i)
	game.sun.shadow_enabled=false
	await sample_scene("no-shadow")
	game.sun.shadow_enabled=true
	var data:={"size":[root.size.x,root.size.y],"renderer":RenderingServer.get_current_rendering_method(),
		"gpu":RenderingServer.get_video_adapter_name(),"points":game.appearance.points,"series":results}
	var file:=FileAccess.open(out.path_join("samples.json"),FileAccess.WRITE)
	file.store_string(JSON.stringify(data,"  "))
	file.close()
	if game.appearance.points!=764: failed+=1
	print("Surface checks ",failed," failed")
	game.queue_free()
	for n in 5: await process_frame
	quit(1 if failed else 0)
