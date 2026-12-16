extends SceneTree
## Fixed simulation ticks make movement repeatable. Only wall time measures throughput.
const FRAMES:=120
const SCALES:={
	"native":Viewport.SCALING_3D_MODE_BILINEAR,
	"bilinear":Viewport.SCALING_3D_MODE_BILINEAR,
	"spatial":Viewport.SCALING_3D_MODE_METALFX_SPATIAL,
	"temporal":Viewport.SCALING_3D_MODE_METALFX_TEMPORAL,
}
var folder:=OS.get_environment("SAO_SHOTS")
var game
var report:Dictionary={}
var mode:=OS.get_environment("SAO_FRAME_MODE")
var scale:=1.

func _initialize() -> void:
	if mode.is_empty():mode="native"
	if mode!="native":
		scale=OS.get_environment("SAO_FRAME_SCALE").to_float()
		if not SCALES.has(mode) or not (scale>0. and scale<1.):
			push_error("Invalid benchmark configuration")
			quit(1)
			return
		if mode=="temporal":
			var rd:=RenderingServer.get_rendering_device()
			# Godot 4.8 reports these two limits in millionths.
			var minimum:=rd.limit_get(RenderingDevice.LIMIT_METALFX_TEMPORAL_SCALER_MIN_SCALE)
			var maximum:=rd.limit_get(RenderingDevice.LIMIT_METALFX_TEMPORAL_SCALER_MAX_SCALE)
			if scale*1e6<minimum or scale*1e6>maximum:
				push_error("Outside the MetalFX temporal scale range")
				quit(1)
				return
			root.msaa_3d=Viewport.MSAA_DISABLED
		root.scaling_3d_mode=SCALES[mode]
		root.scaling_3d_scale=scale
	seed(12016)
	call_deferred("run")

func measure(label:String) -> void:
	for i in 48:await process_frame
	if root.scaling_3d_mode!=SCALES[mode] or not is_equal_approx(root.scaling_3d_scale,scale):
		push_error("Viewport settings changed during benchmark")
		quit(1)
		return
	var wall:=PackedFloat64Array()
	var gpu:=PackedFloat64Array()
	var yaw:float=game.player.rotation.y
	var rid:=root.get_viewport_rid()
	var last:=Time.get_ticks_usec()
	for i in FRAMES:
		if label=="market":
			game.player.rotation.y=yaw-.83*sin(PI*i/(FRAMES-1.))
		if label=="field":
			if i==0:
				game.start_cast()
				if not game.held or game.slot!=game.Arts.FIRE:
					push_error("Failed to charge fire")
					quit(1)
					return
			if i==40:
				var count:int=game.pending.size()
				game.release_cast()
				if game.pending.size()!=count+1 or game.pending.back().slot!=game.Arts.FIRE:
					push_error("Failed to launch fire")
					quit(1)
					return
		await process_frame
		var now:=Time.get_ticks_usec()
		wall.append((now-last)*.001)
		last=now
		gpu.append(RenderingServer.viewport_get_measured_render_time_gpu(rid))
	var over_budget:=0
	var over_20ms:=0
	for ms in wall:
		if ms>1000./60.:over_budget+=1
		if ms>20.:over_20ms+=1
	var csv:=FileAccess.open(folder.path_join(label+".csv"),FileAccess.WRITE)
	csv.store_line("frame,wall_ms,viewport_gpu_ms")
	for i in FRAMES:csv.store_line("%d,%.3f,%.3f"%[i,wall[i],gpu[i]])
	csv.close()
	wall.sort()
	gpu.sort()
	var row:={"wall_p50_ms":wall[FRAMES/2],"wall_p95_ms":wall[ceili(.95*FRAMES)-1],"over_60hz_budget":over_budget,
		"over_20ms":over_20ms,"wall_max_ms":wall[-1],
		"viewport_gpu_p50_ms":gpu[FRAMES/2],"primitives_last":RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME)}
	report[label]=row
	print("FRAME ",label," ",row)
	# Readback and PNG compression stay outside the measured interval.
	await RenderingServer.frame_post_draw
	var err:=root.get_texture().get_image().save_png(folder.path_join(label+".png"))
	if err!=OK:push_error("Capture failed: "+label)

func v3(v:Array) -> Vector3:
	return Vector3(v[0],v[1],v[2])

func counter() -> void:
	# The street sweep alone misses the counter. Keep simulation and HUD running.
	var shots:Array=JSON.parse_string(FileAccess.get_file_as_string("res://tools/art/aincrad/views.json"))
	for item:Dictionary in shots:
		if int(item.frame)!=631:continue
		var camera:=Camera3D.new()
		game.add_child(camera)
		camera.near=.02
		camera.fov=item.vfov_deg
		camera.global_transform=Transform3D(Basis(v3(item.game_right),v3(item.game_up),v3(item.game_back)).orthonormalized(),v3(item.game_position))
		game.player.position=camera.position-Vector3.UP*1.56
		game.aincrad.set_region(game)
		camera.current=true
		await measure("close")
		if not camera.is_current() or not game.aincrad.town.visible:
			push_error("Counter camera is not active")
		return
	push_error("Missing market view 631")

func run() -> void:
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	await scene_changed
	game=current_scene
	game.sound.muted=true
	await physics_frame
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	var profile:=OS.get_environment("SAO_SUBJECTS")
	if profile=="off":
		game.picture.enabled=false
	elif profile in ["fast","balanced","fine"]:
		game.picture.preset(["fast","balanced","fine"].find(profile))
	elif profile!="":
		push_error("Expected off, fast, balanced or fine")
		quit(1)
		return
	game.apply_picture()
	RenderingServer.viewport_set_measure_render_time(root.get_viewport_rid(),true)
	report={"picture":game.picture.name_of_set() if game.picture.enabled else "off","renderer":RenderingServer.get_current_rendering_method(),"device":RenderingServer.get_video_adapter_name(),
		"upscale":mode,"scale":scale,"msaa_3d":root.msaa_3d,"warmup_frames":48,
		"size":[root.size.x,root.size.y],"frames":FRAMES,"engine":Engine.get_version_info().string}
	await measure("plaza")
	for label in ["东街市集","云海仰望","北门原野"]:
		var world=game.aincrad
		var arrived:=false
		for i in world.posts.size():
			var post:Dictionary=world.posts[i]
			if post.label!=label or post.base.z>400.:continue
			game.player.position=post.base+Vector3.RIGHT
			world.cooldown=0.
			arrived=world.transit(game,i)
			break
		if not arrived:
			push_error("Failed to reach "+label)
			quit(1)
			return
		if label=="北门原野":
			game.player.pitch=-.19
			game.choose_spell(game.Arts.FIRE)
		await measure({"东街市集":"market","云海仰望":"cloud","北门原野":"field"}[label])
	await counter()
	var file:=FileAccess.open(folder.path_join("frames.json"),FileAccess.WRITE)
	file.store_string(JSON.stringify(report,"\t"))
	file.close()
	print("Aincrad timing complete")
	quit()
