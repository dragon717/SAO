extends SceneTree

# Drive the same XRServer pose and trigger events that the visionOS interface publishes.
class OfflineInterface extends XRInterfaceExtension:
	var immersion_style:=0
	func set_immersion_style(value:int) -> void: immersion_style=value
	func _get_name() -> StringName: return &"Meadow input test"
	func _is_initialized() -> bool: return true
	func _get_camera_offsets(_tracker: StringName) -> Array[Transform3D]:
		return [Transform3D(Basis.IDENTITY,Vector3(-.032,0,0)),Transform3D(Basis.IDENTITY,Vector3(.032,0,0))]
	func _get_camera_projections(_tracker: StringName, aspect: float, near_: float, far_: float) -> Array[Projection]:
		var eye:=Projection.create_perspective(76.,aspect,near_,far_,false)
		return [eye,eye]

const XR = preload("res://scripts/xr/meadow_xr.gd")
var game
var rig := XR.new()
var eyes := XRPositionalTracker.new()
var head := XRPositionalTracker.new()
var left := XRControllerTracker.new()
var right := XRControllerTracker.new()
var failed := 0
var checks := 0

func _initialize() -> void:
	call_deferred("run")

func check(ok: bool, label: String) -> void:
	checks += 1
	if not ok:
		failed += 1
		printerr("FAIL  ",label)
	else:
		print("PASS  ",label)

func wait_frames(n := 3) -> void:
	for i in n: await process_frame

func pose(tracker: XRPositionalTracker, at: Transform3D, name_: StringName = &"default") -> void:
	tracker.set_pose(name_,at,Vector3.ZERO,Vector3.ZERO,XRPose.XR_TRACKING_CONFIDENCE_HIGH)

func pinch(hand: XRControllerTracker, pressed: bool) -> void:
	hand.set_input(&"trigger_click",pressed)

func look_at_point(world: Vector3) -> void:
	var at := rig.global_transform.affine_inverse()*rig.head.global_transform
	at = at.looking_at(rig.to_local(world))
	pose(eyes,at)

func point_to_ui(pixel: Vector2) -> void:
	var uv := pixel/Vector2(rig.PIXELS)-Vector2(.5,.5)
	look_at_point(rig.panel.to_global(Vector3(uv.x*rig.PANEL_SIZE.x,-uv.y*rig.PANEL_SIZE.y,0)))

func select_ui(pixel: Vector2) -> void:
	point_to_ui(pixel)
	pinch(right,true)
	pinch(right,false)
	await wait_frames()

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=true
	eyes.name = &"/user/eyes_ext"
	head.name = &"head"
	left.name = &"left_hand"
	right.name = &"right_hand"
	for tracker: XRPositionalTracker in [eyes,head,left,right]:
		XRServer.add_tracker(tracker)
	var at := Transform3D(Basis.IDENTITY,Vector3(0,1.65,0))
	game.player.add_child(rig)
	game.xr=rig
	var interface := OfflineInterface.new()
	XRServer.add_interface(interface)
	XRServer.primary_interface=interface
	check(rig.setup(game,interface),"XR rig accepts an initialized interface")
	pose(head,at)
	pose(eyes,at)
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"aim")
	pose(left,Transform3D(Basis.IDENTITY,Vector3(-.24,1.1,-.45)),&"aim")
	game.player.xr=rig
	# Stereo output requires a compositor. Poses, panel projection and inputs run in headless CI.
	root.use_xr=false
	await wait_frames(8)
	check(game.hud.get_parent()==rig.canvas and rig.panel.mesh!=null,"HUD lives on the spatial panel")
	await select_ui(Vector2(155,493))
	check(game.mode=="play","Gaze and right pinch enter the meadow")
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	check(game.mode=="pause" and not game.held,"Left pinch opens the floating menu")
	await select_ui(Vector2(745,353))
	check(game.mode=="book","Spatial equipment row opens the skill book")
	await select_ui(Vector2(630,233))
	check(game.mode=="play" and game.slot==1,"Spatial selection equips frost")
	look_at_point(Vector3(game.land.stream_x(3),-.25,3))
	pinch(right,true)
	await wait_frames(20)
	check(rig.weapon.is_visible_in_tree() and rig.weapon.get_parent()==rig.right,"Held weapon follows the tracked pinching hand")
	pinch(right,false)
	check(not game.land.ice_tiles.is_empty() and not game.held,"A spatial pinch aims frost at the actual river")
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	await select_ui(Vector2(568,497))
	await select_ui(Vector2(790,291))
	check(rig.travel and game.mode=="play","System menu arms ground travel")
	var destination:=Vector3(3.5,0,5.5)
	look_at_point(destination)
	pinch(right,true)
	pinch(right,false)
	check(not rig.travel and game.player.position.distance_to(destination)<.20,"Travel places the capsule on clear ground")
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	await select_ui(Vector2(568,428))
	await select_ui(Vector2(750,301))
	await select_ui(Vector2(980,402))
	check(game.mode=="play" and game.trial.active(),"Quest starts the trial at the crystal")
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	await select_ui(Vector2(568,497))
	await select_ui(Vector2(750,304))
	await select_ui(Vector2(1024,335))
	check(not rig.sword_mode and game.hud.pending_item=="sword","Item preview waits for confirmation")
	await select_ui(Vector2(575,411))
	pinch(right,true)
	pinch(right,false)
	check(rig.sword_mode and game.trial.melee_cd>0,"The single-handed sword uses the normal melee action")
	game.reset_meadow()
	game.select_slot(8)
	var from := Vector3(-3.5,1.85,-11)
	var to := Vector3(5,2.15,-11)
	look_at_point(from)
	pinch(right,true)
	pinch(right,false)
	check(game.cleave_mode,"First pinch arms the slash")
	pinch(right,true)
	var begin_dir := -rig.gaze.basis.z
	var end_dir := rig.gaze.origin.direction_to(to)
	var displacement := (end_dir-begin_dir)*.70
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)+displacement),&"aim")
	pinch(right,false)
	check(not game.cleave_mode and not game.ruins.fragments.is_empty(),"Pinch drag cuts physical blocks in world space")
	pose(head,Transform3D(Basis.IDENTITY,Vector3(.4,1.65,0)))
	var before: Vector3=game.player.position
	for i in 5: await physics_frame
	check(game.player.position.x>before.x+.35 and absf(rig.head.global_position.x-game.player.position.x)<.04,"Room-scale side step moves the capsule once")
	check(is_equal_approx(rig.head.global_position.distance_to(rig.panel.global_position),1.7),"Spatial menu sits 1.7 m ahead")
	rig.track_gesture(Vector3(-.24,.1,-.45),.05)
	rig.track_gesture(Vector3(-.23,-.09,-.45),.10)
	check(game.mode=="pause","Downward gesture opens the system menu")
	rig.gesture_cooldown=0
	rig.gesture_age=1
	rig.track_gesture(Vector3(-.2,0,-.4),.05)
	rig.track_gesture(Vector3(-.41,.01,-.4),.1)
	check(game.mode=="play","Leftward gesture closes the menu")
	check(game.travel_to("room") and root.transparent_bg and interface.immersion_style==1,"Mixed mode switches both compositor and virtual room")
	var patch:Dictionary={"wall":{"vertices":[-1,0,-2,1,0,-2,1,2,-2,-1,2,-2],"indices":[0,1,2,0,2,3],"floor":false}}
	rig.room_surfaces.apply_planes(patch)
	await wait_frames()
	var eye:Vector3=rig.global_position+Vector3.UP
	var observed:Dictionary=game.player.trace(eye,eye+Vector3.FORWARD*4.,1)
	check(not observed.is_empty() and observed.collider==rig.room_surfaces.previous.wall.body,"Measured plane mesh collides in tracking coordinates")
	rig.room_surfaces.apply_planes({})
	await wait_frames()
	check(game.player.trace(eye,eye+Vector3.FORWARD*4.,1).is_empty(),"Removing an anchor removes its collision")
	check(game.travel_to("meadow") and not root.transparent_bg and interface.immersion_style==0,"Full immersion restores the saved virtual world")
	var rail=load("res://scripts/xr/openxr_action_map.tres")
	var profiles: Array=rail.interaction_profiles.map(func(p):return p.interaction_profile_path)
	check("/interaction_profiles/oculus/touch_controller" in profiles and "/interaction_profiles/bytedance/pico4_controller" in profiles,"Packaged action map includes both controller profiles")
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.22,1.2,-.40)),&"grip")
	await wait_frames()
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	var uv:=Vector2(720.,569.)/Vector2(rig.PIXELS)-Vector2(.5,.5)
	var target:=rig.panel.to_global(Vector3(uv.x*rig.PANEL_SIZE.x,-uv.y*rig.PANEL_SIZE.y,0))
	var origin:=Vector3(.22,1.2,-.40)
	pose(right,Transform3D(Basis.IDENTITY,origin).looking_at(rig.to_local(target)),&"aim")
	await wait_frames()
	pinch(right,true)
	pinch(right,false)
	check(game.mode=="play","Tracked controller selects a world-space button without the eye ray")
	game.equip_sword()
	game.trial.start(Vector3.ZERO)
	var tip:Vector3=rig.weapon.to_global(Vector3.UP*1.15)
	game.trial.actor.global_position=tip-Vector3.UP*.65
	rig.measured_tip=false
	rig.sample_swing(1./60.)
	rig.sample_swing(1./60.)
	check(game.trial.health==100.,"A stationary tracked blade does not cause damage")
	pose(right,right.get_pose(&"aim").transform.translated(Vector3(.22,0,0)),&"aim")
	await wait_frames(2)
	check(game.trial.health<100. and game.trial.melee_cd>0,"A moving tracked blade damages the target on its swept path")
	left.set_input(&"grip_click",true)
	check(game.player.guards_against(-game.player.facing()) and not game.player.guards_against(game.player.facing()),"Grip blocks attacks only from the front")
	left.set_input(&"grip_click",false)
	for tracker: XRPositionalTracker in [eyes,head,left,right]:
		XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(5)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print("%d XR checks, %d failed"%[checks,failed])
	quit(1 if failed else 0)
