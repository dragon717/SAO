extends SceneTree
## Cast with the existing spell controller. Compare state, not particle pixels.
var game
var count:=0
var failures:=0
var baseline:={}
var output:=[]
const DT:=1./60.
var wall:=PackedFloat64Array()
var measured:=[]
var cost:=preload("res://tests/render_cost.gd").new()
var measuring:=false
var folder:=OS.get_environment("SAO_SHOTS")
var draw_frames:=DisplayServer.get_name()!="headless" and not folder.is_empty()

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool,message:String) -> void:
	count+=1
	if not ok:
		failures+=1
		printerr("FAIL  ",message)

func tick(frames:int) -> void:
	for n in frames:
		var start:=Time.get_ticks_usec()
		await physics_frame
		game._physics_process(DT)
		if measuring:
			wall.append(float(Time.get_ticks_usec()-start)*.001)
			cost.sample()

func point_at(p:Vector3) -> void:
	var dir:Vector3=game.player.eye.global_position.direction_to(p)
	game.player.rotation.y=atan2(-dir.x,-dir.z)
	game.player.pitch=asin(dir.y)
	game.player.update_camera(0.)

func prepare() -> void:
	game.reset_meadow()
	game.player.position=Vector3(-3.75,.06,9.8)
	game.player.velocity=Vector3.ZERO
	await tick(8)
	point_at(game.elements.position_of(0))

func displaced_after_reset() -> Array:
	var ruins=game.ruins
	var displaced:=[]
	for i in ruins.pieces.size():
		var piece:RigidBody3D=ruins.pieces[i]
		var home:Transform3D=ruins.homes[i]
		var body:Transform3D=PhysicsServer3D.body_get_state(piece.get_rid(),PhysicsServer3D.BODY_STATE_TRANSFORM)
		if not (piece.freeze and piece.transform.is_equal_approx(home) and body.is_equal_approx(ruins.global_transform*home)):
			displaced.append(i)
	return displaced

func cast(slot:int,n:int) -> void:
	game.select_slot(slot)
	game.start_cast()
	await tick(n)
	if game.held: game.release_cast()
	await tick(3)

func signature() -> Array:
	var state:Vector4=game.elements.state[0]
	return [roundi(state.x*1000.),roundi(state.y*1000.),roundi(state.z*1000.),roundi(state.w*1000.),
		game.guests.actors[0].visible,game.guests.blocks[0].collision_layer,
		game.land.fires.size(),game.ruins.loose.size(),game.ruins.hidden.size(),game.elements.fragments]

func trial(mode:String,slot:int) -> void:
	await prepare()
	var life=game.elements
	var title:String=game.Arts.LIST[slot][0]
	var ok:=false
	wall.clear()
	cost.clear()
	measuring=draw_frames
	match slot:
		0:
			await cast(slot,13)
			await tick(16)
			ok=life.state[0].x>.5 and life.state[0].w<1. and not game.land.fires.is_empty()
		1:
			await cast(slot,9)
			ok=life.state[0].y>.8 and not life.interactable(0)
		2:
			await cast(slot,20)
			await tick(14)
			ok=life.state[0].w<1. and life.state[0].w>0.
		3:
			await cast(1,10)
			await cast(2,9)
			await tick(12)
			check(not game.guests.actors[0].visible and game.guests.blocks[0].collision_layer==0,mode+" frost and wind break appearance and collider")
			point_at(game.guests.actors[0].position)
			await cast(slot,16)
			ok=life.state[0].w==1. and life.state[0].z>.8 and game.guests.actors[0].visible and game.guests.blocks[0].collision_layer==1
		4:
			await cast(slot,102)
			ok=life.state[0].w<=0. and life.fragments>0 and game.pending.size()>0
		5:
			await cast(slot,57)
			ok=life.state[0].w<=0. and life.fragments>0
		6:
			# The preceding singularity displaced the building. With rendering
			# enabled, reset ran after frame_post_draw, outside a physics tick.
			var stale:=displaced_after_reset()
			check(stale.is_empty(),mode+" pre-tornado poses or colliders still displaced "+str(stale))
			await cast(0,5)
			await tick(16)
			await cast(slot,26)
			print("WIND ",mode," ",game.field_anchor," displaced before/after ",stale," ",game.ruins.loose.keys())
			ok=game.wind_burning and life.state[0].w<.5
		7:
			await tick(22)
			await cast(0,8)
			await tick(20)
			var injured:float=life.state[0].w
			await cast(slot,4)
			var frozen:=signature()
			await tick(18)
			check(injured<1. and game.time_stopped and signature()==frozen,mode+" time stop preserves the burning surface")
			await cast(slot,57)
			ok=life.state[0]==life.HEALTHY and not game.time_stopped
		8:
			game.select_slot(slot)
			game.start_cast()
			var start:Vector3=game.player.eye.global_position
			var center:Vector3=game.elements.position_of(0)
			game.cut_rays(start,start.direction_to(center+Vector3.LEFT*1.3),start.direction_to(center+Vector3.RIGHT*1.3))
			await tick(2)
			ok=life.state[0].w==0. and life.fragments>=1 and game.guests.blocks[0].collision_layer==0
		9:
			await cast(game.Arts.FIRE,10)
			await tick(13)
			check(life.state[0].x>.44,mode+" heated target for water")
			await cast(slot,47)
			await tick(18)
			ok=life.state[0].x<.15 and life.coats[0].wet>.14 and not game.land.moisture.is_empty()
	measuring=false
	if draw_frames:
		wall.sort()
		var n:=wall.size()
		measured.append([mode,title,n,wall[n>>1],wall[mini(n-1,floori(n*.95))],wall[-1],cost.summary()])
		# All variants sample at the same physics/render boundary. Image I/O
		# happens only after the measurement interval has closed.
		await RenderingServer.frame_post_draw
		if mode=="surfels":
			var img:=root.get_texture().get_image()
			check(img.save_png(folder.path_join("spell%d.png"%(slot+1)))==OK,"Capture "+title)
	var result:=signature()
	check(ok,mode+" "+title+" result "+str(result))
	if mode=="mesh": baseline[slot]=result
	else: check(result==baseline[slot],mode+" "+title+" must agree with mesh "+str(result)+" vs "+str(baseline[slot]))
	output.append([mode,title,result])
	print(mode," ",title," ",result)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	game.begin()
	if draw_frames:
		DirAccess.make_dir_recursive_absolute(folder)
		cost.start(root)
		await tick(58)
		# Warm the genuine impact and cut shaders before comparing modes.
		for art in game.Arts.LIST.size():
			await prepare()
			game.select_slot(art)
			game.start_cast()
			if art==8:
				var p:Vector3=game.player.eye.global_position
				var aim:Vector3=game.elements.position_of(0)
				game.cut_rays(p,p.direction_to(aim+Vector3.LEFT),p.direction_to(aim+Vector3.RIGHT))
			else:
				await tick(12 if art!=4 else 102)
				if game.held: game.release_cast()
			await tick(22)
		await RenderingServer.frame_post_draw
	for mode:String in game.Response.MODES:
		game.appearance.select(mode,game.elements)
		for slot in game.Arts.LIST.size(): await trial(mode,slot)
		await prepare()
		var land=game.land
		var mark:Vector3=game.guests.actors[0].position
		land.paint(mark,.1,land.ASH,true)
		await tick(10)
		check(game.elements.relayed>=2 and game.elements.state[0].x>.5 and land.fires.size()>1,mode+" indirect grass to NPC to adjacent grass")
		await cast(1,13)
		check(game.elements.state[0].x==0. and game.elements.state[0].y>.6,mode+" frost breaks the heat chain")
		var i:int=game.ruins.groups.find("cottage")
		var surface:Vector3=game.ruins.pieces[i].position
		land.paint(surface,2.8,land.ASH,true)
		await tick(55)
		check(game.ruins.loose.size()>0,mode+" spread reaches destructible construction")
		await prepare()
		game.trial.start(Vector3(3.4,0,3.4))
		game.trial.actor.position=game.player.position+Vector3.FORWARD*2.6
		await tick(4)
		point_at(game.trial.actor.position+Vector3.UP*.59)
		await cast(1,10)
		check(game.trial.frozen>0. and game.elements.state[game.elements.hostile].y>.5,mode+" animal reacts through actual trial")
		await prepare()
		game.player.set_view(true)
		var rig=game.player.avatar.rig
		await cast(3,45)
		check(rig.exertion>.48 and rig.flexors.mesh.get_blend_shape_count()==8,mode+" arm load reaches muscle and sheath")
		await tick(40)
		check(rig.exertion<.15,mode+" release restores unloaded pose")
		game.player.set_view(false)
	if folder!="":
		DirAccess.make_dir_recursive_absolute(folder)
		var file:=FileAccess.open(folder.path_join("elements.json"),FileAccess.WRITE)
		file.store_string(JSON.stringify(output))
		file.close()
		if draw_frames:
			file=FileAccess.open(folder.path_join("spell-intervals.json"),FileAccess.WRITE)
			file.store_string(JSON.stringify(measured))
			file.close()
	print(count," element checks, ",failures," failed")
	game.queue_free()
	for i in 5: await process_frame
	quit(1 if failures else 0)
