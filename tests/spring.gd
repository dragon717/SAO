extends "res://tests/xr_controls.gd"
# Synthetic joint samples enter XRServer, never the flight's state machine.
var out:=OS.get_environment("SAO_SHOTS")
var graphics:=DisplayServer.get_name()!="headless" and not out.is_empty()

func shoot(label:String) -> void:
	if not graphics: return
	await RenderingServer.frame_post_draw
	var frame:=root.get_texture().get_image()
	check(frame.save_png(out.path_join(label+".png"))==OK,"Captured "+label)

func run() -> void:
	if graphics: DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	eyes.name=&"/user/eyes_ext"
	head.name=&"head"
	left.name=&"left_hand"
	right.name=&"right_hand"
	var hand:=XRHandTracker.new()
	var other:=XRHandTracker.new()
	hand.name=&"/user/hand_tracker/right"
	other.name=&"/user/hand_tracker/left"
	for tracker:XRPositionalTracker in [eyes,head,left,right,hand,other]: XRServer.add_tracker(tracker)
	hand.has_tracking_data=true
	other.has_tracking_data=true
	var at:=Transform3D(Basis.IDENTITY,Vector3(0,1.65,0))
	var interface:=OfflineInterface.new()
	XRServer.add_interface(interface)
	XRServer.primary_interface=interface
	game.player.add_child(rig)
	game.xr=rig
	check(rig.setup(game,interface),"XR setup")
	root.use_xr=false
	root.vrs_mode=Viewport.VRS_DISABLED
	game.player.xr=rig
	game.player.first_hand.visible=false
	rig.head.fov=68.
	pose(head,at)
	pose(eyes,at)
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"aim")
	pose(left,Transform3D(Basis.IDENTITY,Vector3(-.24,1.1,-.45)),&"aim")
	await wait_frames(44)
	var flight=game.flight
	check(not game.hud.cover.visible and game.land.seedlings.visible and game.land.weather_time>.5,"Headset title opens directly on real growing ground")
	check(game.sound.score.playing and game.sound.score.stream.loop,"Looping music plays on arrival")
	check(root.transparent_bg and rig.arrival_room and not game.ruins.visible,"The title starts in passthrough without an extra click")
	await shoot("01-arrival")
	await select_ui(button_pixel("arrival_room"))
	await wait_frames(8)
	check(not rig.arrival_room and not root.transparent_bg and game.ruins.visible,"User can opt into the virtual view from the title")
	await select_ui(button_pixel("arrival_room"))
	await wait_frames(8)
	check(root.transparent_bg and rig.arrival_room and not game.ruins.visible and not game.land.get_node("WindwardScenery").visible,"Passthrough returns to the same clearing")
	check(game.sleeping_places.is_empty() and game.place=="meadow" and rig.room_surfaces==null,"Arrival never instantiates an invisible room trial")
	pose(head,Transform3D(Basis(Vector3.RIGHT,-1.04),at.origin))
	await wait_frames(45)
	await shoot("01b-shoots")
	pose(head,at)
	await wait_frames(50)
	var palm:Vector3=flight.bird.position-Vector3.UP*.09
	joint(hand,XRHandTracker.HAND_JOINT_PALM,palm)
	await wait_frames(32)
	check(flight.phase==flight.Phase.PALM and flight.carrier==right.name,"The right palm catches a bird")
	check(absf(flight.bird.position.y-palm.y-.062)<.015,"The feet settle onto the measured palm")
	await shoot("02-palm")
	joint(other,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,flight.bird.position+Vector3.UP*.08)
	await wait_frames(4)
	check(flight.groomed and flight.pet>.9 and game.sound.bird.stream==game.sound.ANSWER,"Gentle contact closes the eyes and prompts a spatial reply")
	hand.has_tracking_data=false
	await wait_frames(18)
	check(flight.phase==flight.Phase.HOVER and game.mode=="title","Losing tracking releases the bird without confirmation")
	hand.has_tracking_data=true
	palm=flight.bird.position-Vector3.UP*.09
	joint(hand,XRHandTracker.HAND_JOINT_PALM,palm)
	await wait_frames(30)
	var initial_head:Transform3D=rig.head.global_transform
	for i in 10:
		joint(hand,XRHandTracker.HAND_JOINT_PALM,palm+Vector3.UP*(i+1)*.014)
		await wait_frames(1)
	check(game.mode=="play" and flight.phase==flight.Phase.FLIGHT,"A deliberate lift sends the seed and closes the title")
	check(not root.transparent_bg and not rig.arrival_room and game.ruins.visible and game.land.get_node("WindwardScenery").visible,"Lift restores virtual geometry and opaque compositing")
	check(rig.head.global_basis.is_equal_approx(initial_head.basis),"Takeoff does not steer the headset")
	hand.has_tracking_data=false
	other.has_tracking_data=false
	await wait_frames(185)
	check(game.mode=="play" and flight.opening>.98 and not rig.surface.visible,"After takeoff the HUD retires")
	check(game.sound.water.playing and game.sound.water.stream.loop_mode==AudioStreamWAV.LOOP_FORWARD,"Stream ambience plays on a loop")
	await shoot("03-meadow")
	game.sound.muted=true
	check(not game.sound.score.playing and not game.sound.bird.playing and not game.sound.water.playing,"Mute immediately stops the score and both spatial sources")
	game.menu()
	game.hud.select_category(4)
	await wait_frames(22)
	check(rig.surface.glass.material_override==game.hud.glass.spatial,"Menu uses the spatial lens")
	await shoot("04-spatial")
	var turned:=Transform3D(Basis(Vector3.UP,.22),Vector3(.11,1.65,0))
	pose(head,turned)
	await wait_frames(6)
	await shoot("05-oblique")
	pose(head,at)
	game.begin()
	await wait_frames(3)
	game.player.position=Vector3(10.2,.03,3.)
	var target:=Vector3(game.land.stream_x(3.),game.land.WATER_Y,3.)
	await wait_frames(5)
	pose(head,at.looking_at(rig.to_local(target)))
	await wait_frames(4)
	var focus:Vector3=game.player.target()
	check(focus.distance_to(target)<.1,"Aim meets water before reaching the submerged bed")
	var before:Dictionary=game._snapshot()
	left.set_input(&"by_button",true)
	await wait_frames(20)
	check(flight.phase==flight.Phase.PALM,"Support hand summons the bird without opening a menu")
	left.set_input(&"by_button",false)
	await wait_frames(110)
	check(flight.gifted and flight.estuary.distance_to(target)<.1 and not game.held,"Sending to water changes the meadow without stealing a spell")
	check(game.land.image.get_pixelv(game.land.cell_at(Vector3(target.x-3.74,0.,target.z))).b>.9,"Both banks receive real bloom state")
	var after:Dictionary=game._snapshot()
	game._restore(before)
	check(not flight.gifted and flight.evening==0.,"Rewind undoes the seed and sunset")
	game._restore(after)
	await wait_frames(300)
	check(flight.evening>.99,"Sunset reaches the restored river")
	await shoot("06-spring")
	var ground:PackedByteArray=game.land.image.get_data()
	game.trial.start(Vector3(3.4,0,3.4))
	game.trial.phase="rush"
	game.trial.player_hp=1.
	game.trial.actor.position=game.player.position+Vector3.RIGHT*.86
	await wait_frames(6)
	check(game.trial.phase=="lost" and game.trial.rounds==0,"A failed trial stays a defeat")
	await wait_frames(76)
	check(flight.returned and flight.bird.global_position.distance_to(rig.head.global_position)<1. and ground==game.land.image.get_data(),"The bird returns to a defeated player without erasing what grew")
	await shoot("07-return")
	check(game.travel_to("room") and game.player.river_land==null,"No river physics in MR")
	game.menu()
	await wait_frames(16)
	check(rig.surface.glass.material_override==game.hud.glass.passthrough,"System transparency uses no captured real-world image")
	await shoot("08-mr")
	check(game.travel_to("meadow") and flight.gifted and game.player.river_land==game.land,"Returning restores the meadow and the gift")
	game.reset_meadow()
	check(not flight.gifted and not flight.returned and flight.evening==0.,"Explicit reset clears the gift")
	for tracker:XRPositionalTracker in [eyes,head,left,right,hand,other]: XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(6)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print("%d spring checks, %d failed"%[checks,failed])
	quit(1 if failed else 0)
