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
		var before:Transform3D=rig.head.global_transform
		pinch(main,true)
		pinch(main,false)
		check(k.pilot and not game.held,"Main pinch takes helm, no spell")
		pinch(main,true)
		check(k.hand_down,"Main pinch holds the tiller")
		pinch(other,true)
		pinch(other,false)
		pinch(main,false)
		check(k.pilot and k.grasp.index==0 and not k.hand_down and k.stage==0,"Low two-hand gesture selects fork without takeoff")
		for i in 190:k.advance(game,1./60.)
		check(k.grasp.clamped,"Grip finishes on the fork")
		check(before.is_equal_approx(rig.head.global_transform),"Hull pose never pulls head or origin")
		pinch(other,true)
		pinch(other,false)
		check(not k.pilot,"Support hand gives up helm")
		game.reset_meadow()
		game.player.rotation.y=PI*.5
		pose(main,hand_aim,&"grip")
		await wait_frames(3)
		pinch(main,true)
		pinch(main,false)
		other.set_input(&"primary",Vector2(.78,0.))
		main.set_input(&"grip_click",true)
		main.set_input(&"grip_click",false)
		check(k.pilot and k.grasp.index==3 and not rig.travel,"Support axis and main grip select stationary pipe")
		other.set_input(&"primary",Vector2.ZERO)
		main.set_input(&"by_button",true)
		main.set_input(&"by_button",false)
		check(not k.pilot and not rig.travel and not k.grasp.active(),"Exit cancels pending approach without arming teleport")
		main.invalidate_pose(&"grip")
		await wait_frames(3)
	game.reset_meadow()
	game.player.rotation.y=PI*.5
	pinch(left,true)
	pinch(left,false)
	pinch(left,true)
	left.invalidate_pose(&"aim")
	await wait_frames(4)
	k.advance(game,1./60.)
	check(not k.hand_down,"Loss of steering hand releases drive")
	pinch(left,false)
	check(k.stage==0,"Tracking loss cannot trigger takeoff on release")
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(6)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print(checks," XR helm checks, ",failed," failed")
	quit(0 if failed==0 else 1)
