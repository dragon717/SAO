extends "res://tests/xr_controls.gd"
## Offline poses exercise the regular button and pinch bindings. No compositor.

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	eyes.name=&"/user/eyes_ext"
	head.name=&"head"
	left.name=&"left_hand"
	right.name=&"right_hand"
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.add_tracker(tracker)
	var interface:=OfflineInterface.new()
	XRServer.add_interface(interface)
	XRServer.primary_interface=interface
	game.player.add_child(rig)
	game.xr=rig
	check(rig.setup(game,interface),"Initialize tracking")
	game.player.xr=rig
	root.use_xr=false
	root.vrs_mode=Viewport.VRS_DISABLED
	pose(head,Transform3D(Basis.IDENTITY,Vector3(0,1.65,0)))
	pose(eyes,Transform3D(Basis.IDENTITY,Vector3(0,1.65,0)))
	var hand_aim:=Transform3D(Basis.IDENTITY,Vector3(-.18,1.24,-.43))
	pose(right,hand_aim,&"aim")
	pose(left,hand_aim,&"aim")
	await wait_frames(5)
	var k=game.keep
	for swapped in [false,true]:
		game.reset_meadow()
		rig.set_left_handed(swapped,false)
		game.player.rotation.y=PI*.5
		var main:=left if swapped else right
		var other:=right if swapped else left
		# Rebinding an XR controller invalidates its old pose. As on device,
		# a new pose sample is required before accepting a spatial gesture.
		pose(main,hand_aim,&"aim")
		pose(other,hand_aim.translated(Vector3(.36,0.,0.)),&"aim")
		await wait_frames()
		check(rig.action_hand.get_has_tracking_data() and rig.support_hand.get_has_tracking_data(),"Both rebound roles have a live sample")
		var home=k.cabin
		var lift=k.grasp.lift
		pose(main,hand_aim,&"grip")
		await wait_frames(4)
		other.set_input(&"ax_button",true)
		other.set_input(&"ax_button",false)
		for j in 360:k.advance(game,1./60.)
		check(home.available(game) and not k.engaged(),"Support calls one physical lift")
		game.player.global_position=lift.car.to_global(Vector3(1.618,.04,.0))
		var head_local:Transform3D=rig.head.transform
		pinch(main,true)
		pinch(main,false)
		for j in 374:k.advance(game,1./60.)
		check(home.inside() and game.player.collision_mask==32 and not game.held,"Main hand boards without casting")
		check(rig.head.transform.is_equal_approx(head_local) and not home.space.focus.current,"Preserve local head pose")
		var target:Vector3=home.deck_frame*Vector3(.331,0.,.156)
		var aim:=Transform3D(Basis.looking_at(Vector3.DOWN,Vector3.FORWARD),target+Vector3.UP*1.67)
		check(rig.teleport(aim) and game.player.position.distance_to(target)<.064,"Teleport accepts the visible deck")
		var table:Vector3=home.deck_frame*Vector3(-1.903,1.631,-2.496)
		aim.origin=table
		check(not rig.teleport(aim),"A table is not a teleport destination")
		var pin:Vector3=home.deck_frame*Vector3(.74,0.,-3.616)
		aim.origin=pin+Vector3.UP*1.64
		check(rig.teleport(aim),"Approach the fire")
		pinch(main,true)
		pinch(main,false)
		check(home.space.hearth.elapsed>=0. and not home.space.focus.current and not game.held,"Feed shell without a forced XR closeup")
		main.set_input(&"ax_button",true)
		main.set_input(&"ax_button",false)
		for i in 384:k.advance(game,1./60.)
		check(k.flight.height>10. and home.inside(),"Main controller button starts flight")
		main.invalidate_pose(&"aim")
		await wait_frames(3)
		var prior:Vector3=home.local_player(game)
		for j in 72:k.advance(game,1./60.)
		check(prior.distance_to(home.local_player(game))<.002 and not game.held,"Loss of hand tracking does not move rider or start a spell")
		main.invalidate_pose(&"grip")
		await wait_frames(3)
	game.reset_meadow()
	check(not k.cabin.active() and not k.grasp.lift.visible and game.player.collision_mask==3,"XR reset ashore")
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(6)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print(checks," XR cabin checks, ",failed," failed")
	quit(0 if failed==0 else 1)
