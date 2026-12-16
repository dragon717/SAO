extends "res://tests/xr_controls.gd"
## Exercise the default entry, using the same simulated tracker events as the shared XR suite.
## This checks input and spatial state. It supplies no measurement of headset rendering or comfort.
func warp_to(p:Vector3) -> void:
	game.player.position=p+Vector3.UP*.09
	game.player.velocity=Vector3.ZERO
	game.aincrad.cooldown=.0
	game.aincrad.set_region(game)
	await wait_frames(9)

func choose() -> void:
	var action:=left if rig.left_handed else right
	pinch(action,true)
	await wait_frames(1)
	pinch(action,false)
	await wait_frames(6)

func run() -> void:
	change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))
	await scene_changed
	game=current_scene
	game.sound.muted=true
	eyes.name=&"/user/eyes_ext"
	head.name=&"head"
	left.name=&"left_hand"
	right.name=&"right_hand"
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.add_tracker(tracker)
	game.player.add_child(rig)
	game.xr=rig
	var interface:=OfflineInterface.new()
	XRServer.add_interface(interface)
	XRServer.primary_interface=interface
	check(rig.setup(game,interface),"XR rig attaches to the real starting scene")
	var at:=Transform3D(Basis.IDENTITY,Vector3(0,1.65,0))
	pose(head,at)
	pose(eyes,at)
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"aim")
	pose(left,Transform3D(Basis.IDENTITY,Vector3(-.24,1.1,-.45)),&"aim")
	game.player.xr=rig
	root.use_xr=false
	root.vrs_mode=Viewport.VRS_DISABLED
	await wait_frames(8)
	game.begin()
	game.link.stop()
	game.arrival.finish(game)
	await wait_frames(6)
	var floor=game.aincrad
	check(game.mode=="play" and rig.head.global_position.z>340.,"Tracked eyes start at the crystal")
	await warp_to(floor.PERCH+Vector3(-.8,0.,.651))
	check(game.flight.phase==game.flight.Phase.FLIGHT and not floor.near_swift(game),"The introductory seed delivery keeps its input priority")
	await wait_frames(78)
	check(game.flight.phase==game.flight.Phase.ROOST,"The introductory flight lands before selecting a companion")
	for spatial in [true,false]:
		rig.platform.spatial_events=spatial
		for handed in [false,true]:
			rig.set_left_handed(handed)
			await wait_frames(4)
			var label:="hand" if spatial else "controller"
			label+=" left" if handed else " right"
			game.flight.companion(true)
			await warp_to(floor.PERCH+Vector3(-.8,.0,.651))
			check(game.local_prompt().contains("灯翎"),"Perch is discoverable with "+label)
			await choose()
			check(not game.flight.fire_first and game.flight.swift.get_parent()==game.flight.bird and not game.held,
				"The tracking event collects the perched companion with "+label)
			var original:Basis=rig.head.global_basis
			await warp_to(floor.Geo.START+Vector3.BACK*3.17)
			check(game.local_prompt().contains("北门"),"Gate prompt on "+label)
			await choose()
			check(game.player.position.distance_to(floor.FIELD)<.6 and rig.head.global_basis.is_equal_approx(original),
				"The north gate preserves physical head direction with "+label)
			await warp_to(Vector3(3.11,0.,11.39))
			await choose()
			check(game.player.position.distance_to(floor.PLAZA)<.61 and not game.held and not rig.pinching,
				"Return trip releases pinch and returns to plaza with "+label)
			for post:Dictionary in floor.posts:
				if post.label=="百层俯瞰" and post.base.z<440.:
					await warp_to(post.base+Vector3.RIGHT*.89)
					await choose()
					check(floor.outside and rig.head.global_position.y>164. and rig.head.global_basis.is_equal_approx(original),
						"Exterior deck is reachable without head rotation with "+label)
					break
			game.reset_meadow()
			game.link.stop()
			await wait_frames(6)
			check(not floor.outside and not game.held and not rig.pinching and rig.head.global_position.z>340.,"Reset from an exterior deck with "+label)
	for tracker:XRPositionalTracker in [eyes,head,left,right]:XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(6)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print("Aincrad XR ",checks," checks, ",failed," failed")
	quit(int(failed>0))
