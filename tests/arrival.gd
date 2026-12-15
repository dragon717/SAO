extends "res://tests/xr_controls.gd"
## Replay head poses with a nonzero room origin. No production camera is moved.
const DT:=1./60.
var out:=OS.get_environment("SAO_SHOTS")
var subject:=OS.get_environment("SAO_SUBJECTS")
var render:=DisplayServer.get_name()!="headless" and out!=""
var film:="film" in subject
var frames:=0

class OpaqueInterface extends XRInterfaceExtension:
	func _is_initialized() -> bool:return true
	func _get_name() -> StringName:return &"Opaque only"
	func _get_render_target_size() -> Vector2:return Vector2(1280,720)
	func _get_view_count() -> int:return 1

func run() -> void:
	if render:DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	eyes.name=&"/user/eyes_ext"
	head.name=&"head"
	left.name=&"left_hand"
	right.name=&"right_hand"
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.add_tracker(tracker)
	var opaque:="opaque" in subject
	var interface:XRInterface=OpaqueInterface.new() if opaque else OfflineInterface.new()
	XRServer.add_interface(interface)
	XRServer.primary_interface=interface
	game.player.add_child(rig)
	game.xr=rig
	check(rig.setup(game,interface),"Test headset connected")
	root.use_xr=false
	root.vrs_mode=Viewport.VRS_DISABLED
	game.player.xr=rig
	game.player.first_hand.visible=false
	rig.head.fov=73.
	game.sound.muted=not film
	var start:=Vector3(.36,1.54,-.23)
	pose(head,Transform3D(Basis(Vector3.RIGHT,-1.37),start))
	pose(eyes,Transform3D(Basis.IDENTITY,start))
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"aim")
	pose(left,Transform3D(Basis.IDENTITY,Vector3(-.24,1.1,-.45)),&"aim")
	for i in 7:await process_frame
	var landed:=false
	var arrival=game.arrival
	var first:=Vector3.ZERO
	var last:=.0
	var launches:={}
	var expanding:=true
	var came_close:=true
	var before:=PackedVector3Array()
	var entry:=13 if "skip" in subject else 218
	check(rig.arrival_room==(not opaque) and root.transparent_bg==(not opaque),"Automatic compositor selection")
	check(not game.hud.buttons.any(func(b):return b.id=="glass_lab"),"No lens preview in XR title")
	check(not game.ruins.visible and not game.land.get_node("WindwardScenery").visible,"No distant models before confirmation")
	print("First arrival frame ",Engine.get_frames_drawn())
	for n in (60 if entry==13 else 468):
		var t:=n/30.
		var pitch:float=lerpf(-1.37,-.73,smoothstep(.3,1.73,t))+.63*smoothstep(5.89,7.13,t)
		var yaw:=.20*exp(-pow((t-2.61)/.84,2.))-.18*exp(-pow((t-4.78)/.94,2.))
		var simulated:=Transform3D(Basis(Vector3.UP,yaw)*Basis(Vector3.RIGHT,pitch),start+Vector3(.127*smoothstep(2.,4.,t),0,0))
		pose(head,simulated)
		if n==entry:
			for i in range(3,9):before.append(game.guests.sprites[i].position)
			var gaze_before:Basis=rig.head.global_basis
			game.hud.activate("quick" if entry==13 else "begin")
			check(game.link.active==(entry!=13),"Quick entry skips the link and normal entry plays it once")
			check(game.mode=="play" and game.arrival.complete and not rig.arrival_room and not root.transparent_bg,"Entry exits mixed mode")
			check(game.ruins.visible and game.land.get_node("WindwardScenery").visible and game.flight.opening==1.,"Entry restores the whole meadow")
			check(gaze_before.is_equal_approx(rig.head.global_basis),"Entry preserves heading")
			if entry!=13:
				for i in range(3,9):came_close=came_close and before[i-3].distance_to(game.guests.sprites[i].position)<.005
			landed=true
		for step in 2:game._physics_process(DT)
		if n==388:
			var words=game.link.words
			check(words.active==4 and words.letters.all(func(g):return g.is_visible_in_tree() and g.mesh.depth>0.),"The four extruded location glyphs are visible")
			check(words.global_basis.z.dot(words.global_position.direction_to(rig.head.global_position))>.95,"Text front faces the reader")
		if n==461:check(not game.link.active and not game.link.words.visible,"Transition and title have retired")
		if n==0:
			first=arrival.center
			var p:Vector3=rig.head.global_position
			check(Vector2(first.x,first.z).distance_to(Vector2(p.x,p.z))<.002,"Centered below the initial tracked head")
		if not landed:
			expanding=expanding and arrival.radius>=last and first.is_equal_approx(arrival.center)
			last=arrival.radius
			for i in range(3,9):
				var soot=game.guests.sprites[i]
				if not soot.visible:continue
				var r:float=Vector2(soot.position.x-first.x,soot.position.z-first.z).length()
				if not launches.has(i):
					launches[i]=[n,r]
					check(absf(r-last)<.124,"Starts on moving boundary "+str(i))
				if n==entry-1:came_close=came_close and r<launches[i][1]-.38
		if render:
			await RenderingServer.frame_post_draw
			if n in [0,17,33,57,65,82,100,124,144,159,173,202,216,220,242,259,275,283,299,314,331,353,365,388,421,461]:
				var file:=out.path_join("f%03d.png"%n)
				if root.get_texture().get_image().save_png(file)!=OK:failed+=1
			frames+=1
		else:await physics_frame
	print("Anchor ",first," terminal radius ",last," first appearance [frame, radius] ",launches)
	check(expanding,"The boundary expands and the anchor remains fixed while looking around")
	if entry!=13:
		check(launches.size()==6 and launches[6][0]-launches[5][0]>36 and last>5.,"Two separate groups and full radius")
		check(came_close,"Both groups approach without a jump on confirmation")
	else:check(launches.is_empty(),"Early entrance cancels unreached groups")
	check(not is_instance_valid(arrival.field) and game.guests.downs.size()==6,"No duplicate guests or title geometry after entry")
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.remove_tracker(tracker)
	game.sound.muted=true
	for i in 5:await process_frame
	game.queue_free()
	await process_frame
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print(frames," frames ",checks," arrival checks, ",failed," failed")
	quit(1 if failed else 0)
