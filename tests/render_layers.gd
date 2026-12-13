extends SceneTree
## A stationary two-character shot. Remove one source of cost at a time
## without changing the pose, resolution or gameplay settings on disk.
const FRAMES:=104
const PASSES:=["full","no_player","no_underfur","no_scenery","no_shadow","clear"]
var out:=OS.get_environment("SAO_SHOTS")
var cost:=preload("res://tests/render_cost.gd").new()
var game
var blank:=Environment.new()
var records:=[]
var errors:=0

func _initialize() -> void:
	call_deferred("run")

func set_layer(layer:String) -> void:
	var clear:=layer=="clear"
	game.vista.environment=blank if clear else null
	game.scene_root.visible=not clear
	game.player.avatar.visible=not clear and layer!="no_player"
	game.land.get_node("WindwardScenery").visible=layer!="no_scenery"
	game.ruins.visible=layer!="no_scenery"
	game.sun.shadow_enabled=not clear and layer!="no_shadow"
	game.appearance.fur[0].get_child(0).visible=layer!="no_underfur"

func capture(layer:String,round_index:int) -> void:
	set_layer(layer)
	# Discard transitions and pending queries from the previous pass.
	for n in 25:await RenderingServer.frame_post_draw
	var stamps:=PackedFloat64Array()
	cost.clear()
	var begin:=Time.get_ticks_usec()
	for n in FRAMES:
		await RenderingServer.frame_post_draw
		var finish:=Time.get_ticks_usec()
		stamps.append((finish-begin)*.001)
		cost.sample()
		begin=finish
	stamps.sort()
	var row:={"layer":layer,"round":round_index,"intervals":FRAMES,
		"p50_ms":stamps[FRAMES>>1],"p95_ms":stamps[floori(FRAMES*.95)],
		"draws":Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME),
		"primitives":Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)}
	row.merge(cost.summary())
	records.append(row)
	print("LAYER ",JSON.stringify(row))
	if round_index==0:
		var img:=root.get_texture().get_image()
		if img.save_png(out.path_join(layer+".png"))!=OK:errors+=1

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
	game.player.position=Vector3(-2.21,.033,6.41)
	game.player.rotation.y=PI+.28
	game.player.set_view(true)
	game.flight.opening=1.
	game.flight.bird.hide()
	game._meadow_light()
	game.land.weather_time=3.2
	game.land.advance_weather(0.,1.)
	game.player.avatar.rig.animate(.8,0.)
	game.vista.current=true
	game.vista.fov=52.
	game.vista.position=Vector3(-2.92,1.42,9.31)
	game.vista.look_at(Vector3(-2.97,1.18,6.3))
	blank.background_mode=Environment.BG_COLOR
	cost.start(root)
	for i in 3:
		var order:=PASSES.duplicate()
		if i==1:order.reverse()
		if i==2:order=order.slice(3)+order.slice(0,3)
		for layer:String in order:await capture(layer,i)
	set_layer("full")
	var file:=FileAccess.open(out.path_join("layers.json"),FileAccess.WRITE)
	file.store_string(JSON.stringify(records,"  ")+"\n")
	file.close()
	game.queue_free()
	for i in 6:await process_frame
	print("Layer checks ",errors," failed")
	quit(1 if errors else 0)
