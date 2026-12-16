extends SceneTree
## Diagnostic only. Reuse a single frozen frame, temporarily hiding one category at a time.
## Draw-call and primitive counts include submitted shadow passes and are not timings.
var game
var groups:Dictionary={}
var results:Dictionary={}

func _initialize() -> void:
	call_deferred("capture")

func watch(node:Node3D,role:String) -> void:
	if not node.visible:return
	if not groups.has(role):groups[role]=[]
	groups[role].append(node)

func measure() -> Vector2i:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	return Vector2i(RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),
		RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME))

func capture() -> void:
	assert(change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))==OK)
	await scene_changed
	game=current_scene
	game.sound.muted=true
	await physics_frame
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	game.flight.evening=0.
	game.process_mode=Node.PROCESS_MODE_DISABLED
	game.land.advance_weather(0.,1.)
	game.aincrad.set_region(game)
	for unit in [game.aincrad.town,game.aincrad.country]:
		for node in unit.get_children():
			if node is GeometryInstance3D:watch(node,unit.name+"/"+str(node.get_meta("role","?")))
	watch(game.aincrad.disc,"Disc")
	watch(game.aincrad.pasture,"Live grass")
	watch(game.keep,"Castle")
	watch(game.guests,"Visitors")
	watch(game.flight,"Companion")
	watch(game.land.get_node("WindwardScenery"),"Terrain at north gate")
	watch(game.ruins,"Structures")
	await measure()
	await measure()
	var start:=await measure()
	print("COST baseline ",start)
	results.baseline=[start.x,start.y]
	for role in groups:
		var active:=await measure()
		for node in groups[role]:node.visible=false
		var cost:=active-await measure()
		for node in groups[role]:node.visible=true
		print("COST ",role," ",cost)
		results[role]=[cost.x,cost.y]
	root.use_occlusion_culling=false
	await measure()
	var plain:=await measure()
	print("COST unculled ",plain)
	results.unculled=[plain.x,plain.y]
	game.sun.shadow_enabled=false
	var highlight:=await measure()
	print("COST no_shadows ",highlight)
	results.no_shadows=[highlight.x,highlight.y]
	var f:=FileAccess.open(OS.get_environment("SAO_SHOTS").path_join("counts.json"),FileAccess.WRITE)
	f.store_string(JSON.stringify(results,"\t"))
	f.close()
	game.queue_free()
	for k in 5:await process_frame
	print("Aincrad load analysis complete")
	quit()

