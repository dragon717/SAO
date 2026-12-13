extends SceneTree
## The existing H interaction is played with the same input as a desktop player.
## The inspection camera does not change the ray, scene, rig or release point.
const DT:=1./60.
var game
var out:=OS.get_environment("SAO_SHOTS")
var subjects:=OS.get_environment("SAO_SUBJECTS")
var frame_count:=0
var checks:=0
var failed:=0
var cam:Camera3D
var graphics:=false
var movie:=false

func _initialize() -> void:
	call_deferred("run")

func key(down:bool) -> void:
	var e:=InputEventKey.new()
	e.physical_keycode=KEY_H
	e.pressed=down
	game._unhandled_input(e)

func check(ok:bool,label:String) -> void:
	checks+=1
	if not ok:
		printerr("FAIL  ",label)
		failed+=1
	else:print("PASS  ",label)

func pose(offset:Vector3,pivot:Vector3,fov:float,dutch:=.0) -> void:
	var frame:Transform3D=game.player.global_transform
	cam.global_position=frame*offset
	cam.look_at(frame*pivot)
	cam.rotate_object_local(Vector3.BACK,dutch)
	cam.fov=fov
	if cam.attributes is CameraAttributesPractical:
		cam.attributes.dof_blur_far_distance=cam.global_position.distance_to(frame*pivot)+.58

func shot(name_:String) -> void:
	if not graphics:return
	for _n in 3:await RenderingServer.frame_post_draw
	var img:=root.get_texture().get_image()
	if img.save_png(out.path_join(name_+".png"))!=OK: failed+=1
	frame_count+=1

func survey(label:String) -> void:
	if not graphics:return
	for i in 10:
		var yaw:float=[-1.737,-1.881,-2.02,-2.169,1.637,1.874,2.04,-1.631,1.409,-.718][i]
		var radius:float=[.956,.814,.861,1.101,.969,.852,1.212,.919,.931,1.274][i]
		var h:float=[1.425,1.594,1.736,1.246,1.508,1.83,1.645,1.327,1.529,1.46][i]
		var pivot:=Vector3(-.076,1.529,-.235)
		var offset:=pivot+Vector3(sin(yaw)*radius,h-pivot.y,-cos(yaw)*radius)
		pose(offset,pivot,34. if i!=9 else 29.,-.045 if i in [3,5] else .0)
		await shot("%s-%02d"%[label,i])

func set_up() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	game.begin()
	var player=game.player
	player.set_view(true)
	var z:=10.22 if not "bridge" in subjects else 4.11
	player.position=Vector3(game.land.stream_x(z)-4.03,.138,z)
	player.rotation.y=-PI*.5
	player.pitch=-.439
	player.update_camera(0.)
	game.flight.opening=1.
	game.hud.hide()
	cam=game.vista
	cam.current=true
	if not "sharp" in subjects and RenderingServer.get_current_rendering_method()=="forward_plus":
		var lens:=CameraAttributesPractical.new()
		lens.dof_blur_far_enabled=true
		lens.dof_blur_far_transition=4.1
		lens.dof_blur_amount=.073
		cam.attributes=lens
	cam.near=.039
	cam.far=245.
	for i in 222:game._physics_process(DT)
	var origin:Vector3=player.eye.global_position
	var river:=Vector3(game.land.stream_x(z-.55),game.land.WATER_Y,z-.55)
	var aim:=origin.direction_to(river)
	player.rotation.y=atan2(-aim.x,-aim.z)
	player.pitch=asin(aim.y)
	player.update_camera(.0)
	cam.current=true
	pose(Vector3(-.6,1.58,-1.51),Vector3(.0,1.51,.0),34.)
	if not movie:
		print("stage position ",player.position," water ",river," aim ",player.target())
	check(game.mode=="play" and game.flight.free_hand(game) and game.player.third_person,"game is ready and hands are free")

func play() -> void:
	var f=game.flight
	var rig=game.player.avatar.rig
	var sk:Skeleton3D=rig.skeleton
	var wrist:=sk.find_bone("LeftHand")
	var hand_gap:=.0
	var drift:=.0
	var skin_to_face:=0.
	var held:=false
	var started:=false
	var under:=0.
	var at_most:=.0
	if graphics:
		for _i in 5:await RenderingServer.frame_post_draw
		print("First story frame ",Engine.get_frames_drawn())
	if movie:
		game.sound.muted=false
	for n in 455:
		if n==36:key(true)
		if n==222:key(false)
		game._physics_process(DT)
		if n==38:held=f.phase==f.Phase.PALM
		if n>=36 and n<222:
			var center:=sk.to_global(sk.get_bone_global_pose(wrist)*Vector3(.0,.067,-.018))
			var delta:Vector3=f.bird.position-center
			if Vector2(delta.x,delta.z).length()<.086 and delta.length()<.16:
				under=minf(under,delta.y-.059)
		if n>=113 and n<213:
			var palm:=sk.to_global(sk.get_bone_global_pose(wrist)*Vector3(.0,.067,-.018))
			hand_gap=maxf(hand_gap,palm.distance_to(f.perch))
			drift=maxf(drift,(f.bird.position-Vector3.UP*.062).distance_to(palm))
			skin_to_face=maxf(skin_to_face,f.perch.distance_to(game.player.eye.global_position))
		if n==224:started=f.phase==f.Phase.FLIGHT
		at_most=maxf(at_most,f.lift_amount)
		if graphics and "grid" in subjects:
			if n==15:
				pose(Vector3(.491,1.58,-.967),Vector3(.0,1.603,-.06),29.)
				await shot("ready")
			if n==164:
				await survey("day")
				pose(Vector3(.59,1.573,-.76),Vector3(.0,1.612,-.03),29.)
				for mode in ["mesh","surfels"]:
					game.appearance.select(mode,game.elements)
					await shot("look-"+mode)
			if n==300:
				pose(Vector3(.937,1.49,.711),Vector3(.2,1.21,-1.19),61.)
				await shot("flight")
			if n==445:await survey("end")
		if movie or (graphics and "stills" in subjects):
			if n<105:
				pose(Vector3(-.912,1.464,-1.194),Vector3(-.076,1.529,-.235),29.)
			elif n<221:
				pose(Vector3(1.016,1.547,-.163),Vector3(-.076,1.527,-.235),35.)
			elif n<318:
				pose(Vector3(.668,1.736,1.33),Vector3(.09,.942,-1.707),58.)
			else:
				pose(Vector3(-.96,1.45,-.417),Vector3(-.06,1.582,-.059),31.)
			var selected:=n in [1,60,96,156,212,231,255,282,289,319,366,410,452]
			if movie or selected:
				await RenderingServer.frame_post_draw
				frame_count+=1
				if selected and root.get_texture().get_image().save_png(out.path_join("palm-%03d.png"%n))!=OK:failed+=1
	game.sound.muted=true
	print("contact max ",hand_gap," moving error ",drift," distance to face ",skin_to_face," ground ",f.to," gift ",f.gifted)
	check(held and started and at_most>.996,"H goes from hover to palm to release")
	check(under>-.0005,"no approach from underneath the glove")
	check(hand_gap<.0005 and drift<.017 and skin_to_face>.259,"palm and companion follow the moving left hand")
	check(not f.ember_light.visible and not f.follow_palm and f.carrier==&"","release clears the light and the hand")
	check(f.phase==f.Phase.ROOST,"companion arrives in the live landscape")
	check(f.gifted,"the chosen ray actually crossed the river")
	key(true)
	for i in 43:game._physics_process(DT)
	check(f.phase==f.Phase.PALM and f.ember_light.visible,"a second invitation is accepted")
	game.menu()
	game._physics_process(DT)
	check(not f.ember_light.visible and f.phase!=f.Phase.PALM,"opening the menu releases the hand")

func run() -> void:
	graphics=DisplayServer.get_name()!="headless" and not out.is_empty()
	movie=graphics and "film" in subjects
	if graphics:DirAccess.make_dir_recursive_absolute(out)
	await set_up()
	if "sunset" in subjects:
		key(true)
		for i in 84:game._physics_process(DT)
		key(false)
		for i in 428:game._physics_process(DT)
	await play()
	print("shots ",frame_count," ",checks," palm checks, ",failed," failed")
	for n in 6:
		if not movie:OS.delay_msec(18)
		await process_frame
	game.queue_free()
	for n in 3:await process_frame
	quit(0 if not failed else 1)
