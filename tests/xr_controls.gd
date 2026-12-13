extends SceneTree

# Drive the same XRServer pose and trigger events that the visionOS interface publishes.
class OfflineInterface extends XRInterfaceExtension:
	var immersion_style:=0
	var region_ids:=PackedInt32Array()
	var eye_supported:=true
	func is_eye_gaze_interaction_supported() -> bool: return eye_supported
	func set_menu_hover_regions(_points:PackedVector3Array,ids:PackedInt32Array,_shapes:PackedVector3Array) -> void: region_ids=ids
	func set_immersion_style(value:int) -> void: immersion_style=value
	func _get_name() -> StringName: return &"Meadow input test"
	func _is_initialized() -> bool: return true
	func _get_render_target_size() -> Vector2: return Vector2(1280,720)
	func _get_view_count() -> int: return 1
	func _get_camera_offsets(_tracker: StringName) -> Array[Transform3D]:
		return [Transform3D.IDENTITY]
	func _get_camera_projections(_tracker: StringName, aspect: float, near_: float, far_: float) -> Array[Projection]:
		var eye:=Projection.create_perspective(76.,aspect,near_,far_,false)
		return [eye]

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
	look_at_point(rig.surface.world_at_pixel(pixel))

func select_ui(pixel: Vector2) -> void:
	var action:=left if rig.left_handed else right
	point_to_ui(pixel)
	if rig.platform.controller_aim():
		var aimed:=action.get_pose(&"aim").transform
		pose(action,aimed.looking_at(rig.to_local(rig.surface.world_at_pixel(pixel))),&"aim")
		await wait_frames(2)
	pinch(action,true)
	pinch(action,false)
	await wait_frames(30 if game.hud.detail_progress!=game.hud.detail_goal else 3)

func button_pixel(id:String) -> Vector2:
	for b in game.hud.buttons:
		if b.id==id: return b.rect.get_center()
	check(false,"Missing interactive button "+id)
	return Vector2(-100,-100)

func joint(tracker:XRHandTracker,id:int,world:Vector3) -> void:
	tracker.set_hand_joint_flags(id,XRHandTracker.HAND_JOINT_FLAG_POSITION_TRACKED|XRHandTracker.HAND_JOINT_FLAG_POSITION_VALID)
	tracker.set_hand_joint_transform(id,Transform3D(Basis.IDENTITY,XRServer.get_reference_frame().affine_inverse()*rig.to_local(world)))

func touch(hand:XRHandTracker,id:String) -> void:
	var p:Vector3=rig.surface.world_at_pixel(button_pixel(id))
	joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,p)
	joint(hand,XRHandTracker.HAND_JOINT_THUMB_TIP,p+Vector3.UP*.07)
	await wait_frames(3)
	joint(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,p+rig.surface.global_basis.z*.10)
	await wait_frames(3)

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
	root.vrs_mode=Viewport.VRS_DISABLED
	await wait_frames(8)
	check(game.hud.get_parent()==rig.surface.canvas and rig.surface.mesh!=null,"HUD lives on the spatial panel")
	var original_title:Vector3=rig.surface.global_position
	pose(head,Transform3D(Basis(Vector3.UP,.42),Vector3(0,1.65,0)))
	await wait_frames(24)
	check(rig.surface.global_position.distance_to(original_title)>.45,"Title follows a turned head before entering")
	pose(head,at)
	await wait_frames(26)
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
	check(rig.weapon.is_visible_in_tree() and rig.weapon.get_parent()==rig.action_hand,"Held weapon follows the tracked pinching hand")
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
	await select_ui(button_pixel("tab0"))
	await select_ui(Vector2(750,304))
	await select_ui(Vector2(1024,311))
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
	check(is_equal_approx(rig.head.global_position.distance_to(rig.surface.global_position),1.7),"Spatial menu sits 1.7 m ahead")
	var drift_start:=Vector3(-.24,-.1,-.45)
	rig.gesture_age=1
	for i in 20:
		rig.track_gesture(drift_start+Vector3.UP*i*.009,.05,&"slow_drift")
	check(game.mode=="play","Slow wrist drift does not open spells")
	rig.gesture_age=1
	for i in 12:
		rig.track_gesture(drift_start+Vector3(.016,-.016,0)*i,.02,&"diagonal")
	check(game.mode=="play","A diagonal wrist motion does not open a menu")
	rig.gesture_age=1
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
	var target:=rig.surface.world_at_pixel(Vector2(720,569))
	var origin:=Vector3(.22,1.2,-.40)
	pose(right,Transform3D(Basis.IDENTITY,origin).looking_at(rig.to_local(target)),&"aim")
	await wait_frames()
	pinch(right,true)
	pinch(right,false)
	check(game.mode=="play","Tracked controller selects a world-space button without the eye ray")
	game.select_slot(0)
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
	var start_yaw:float=game.player.rotation.y
	var pivot:Vector3=rig.head.global_position
	right.set_input(&"primary",Vector2(.95,0))
	await wait_frames(4)
	check(is_equal_approx(game.player.rotation.y,start_yaw-PI/6.) and rig.head.global_position.distance_to(pivot)<.04,"Right stick turns 30 degrees once around the tracked head")
	right.set_input(&"primary",Vector2.ZERO)
	await wait_frames(2)
	right.set_input(&"primary",Vector2(-.92,0))
	await wait_frames(2)
	check(is_equal_approx(game.player.rotation.y,start_yaw),"Recentering the stick enables the next snap turn")
	right.set_input(&"primary",Vector2.ZERO)
	right.set_input(&"menu_button",true)
	right.set_input(&"menu_button",false)
	await wait_frames(4)
	check(game.mode=="pause","Right Options opens the system menu")
	var button:=rig.surface.world_at_pixel(Vector2(720,569))
	pose(right,Transform3D(Basis.IDENTITY,origin).looking_at(rig.to_local(button)),&"aim")
	right.set_input(&"ax_button",true)
	right.set_input(&"ax_button",false)
	check(game.mode=="play","Cross selects the button using the latest controller pose")
	right.set_input(&"grip_click",true)
	right.set_input(&"grip_click",false)
	pinch(right,true)
	check(game.held,"Right grip selects the staff and R2 starts casting")
	right.invalidate_pose(&"grip")
	await wait_frames(3)
	check(not game.held and not rig.pinching,"Losing Sense tracking cancels the held cast")
	pinch(right,false)
	game.reset_meadow()
	pose(right,Transform3D(Basis.IDENTITY,Vector3(.24,1.1,-.45)),&"grip")
	await wait_frames()
	right.set_input(&"primary_click",true)
	right.set_input(&"primary_click",false)
	check(game.slot==1,"R3 cycles to the next spell")
	left.set_input(&"primary_click",true)
	left.set_input(&"primary_click",false)
	await wait_frames()
	check(game.mode=="palette","L3 opens the nine-spell palette")
	left.set_input(&"primary",Vector2(0,-.9))
	await wait_frames(3)
	left.set_input(&"primary",Vector2.ZERO)
	await wait_frames(2)
	left.set_input(&"primary",Vector2(0,-.9))
	await wait_frames(3)
	left.set_input(&"primary",Vector2.ZERO)
	var selected:String=game.hud.hover
	pinch(right,true)
	pinch(right,false)
	check(selected.begins_with("spell") and game.mode=="play" and game.slot==selected.substr(5).to_int(),"Stick moves focus and R2 equips without aiming at a button")
	pinch(left,true)
	pinch(left,false)
	await wait_frames()
	await select_ui(button_pixel("tab0"))
	left.set_input(&"primary",Vector2(.9,0))
	await wait_frames(4)
	left.set_input(&"primary",Vector2.ZERO)
	await wait_frames(2)
	check(game.hud.hover in ["items","equipment","book"],"Right deflection moves from category into its submenu")
	left.set_input(&"primary",Vector2(-.9,0))
	await wait_frames(4)
	left.set_input(&"primary",Vector2.ZERO)
	await wait_frames(2)
	check(game.hud.hover.begins_with("tab"),"Left deflection returns to the category rail")
	await select_ui(button_pixel("tab4"))
	await select_ui(button_pixel("hands"))
	check(rig.left_handed and rig.action_hand.tracker==&"left_hand","Settings swaps casting and support hands")
	game.hud.activate("layout")
	check(rig.fan_layout,"Fan spell layout can be selected")
	game.begin()
	pinch(left,false)
	var prior_slot:int=game.slot
	left.set_input(&"primary_click",true)
	left.set_input(&"primary_click",false)
	check(game.slot==(prior_slot+1)%10,"With hands reversed L3 cycles spells")
	rig.set_left_handed(false)
	right.invalidate_pose(&"grip")
	var primary_hand:=XRHandTracker.new()
	var helper_hand:=XRHandTracker.new()
	primary_hand.name=&"/user/hand_tracker/right"
	helper_hand.name=&"/user/hand_tracker/left"
	for hand:XRHandTracker in [primary_hand,helper_hand]:
		hand.has_tracking_data=true
		XRServer.add_tracker(hand)
	var wrist:Vector3=rig.head.to_global(Vector3(-.13,-.12,-.43))
	rig.gesture_age=1
	rig.gesture_cooldown=0
	joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist)
	await wait_frames(3)
	helper_hand.set_hand_joint_flags(XRHandTracker.HAND_JOINT_WRIST,0)
	joint(helper_hand,XRHandTracker.HAND_JOINT_PALM,wrist-Vector3.UP*.20)
	await wait_frames(3)
	check(game.mode=="play","Switching from wrist to palm after tracking loss is not a swipe")
	joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist)
	await wait_frames(3)
	check(game.mode=="play","Reacquiring the wrist does not send an upstroke")
	for i in 7:
		joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist+Vector3.RIGHT*((i+1)*.016))
		await wait_frames()
	check(game.mode=="play","A horizontal lead-in does not open a menu")
	for i in 9:
		joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist+Vector3(.112,-(i+1)*.014,0))
		await wait_frames()
	check(game.mode=="pause" and game.hud.rail_only and rig.surface.hand_reach,"A short downward wrist stroke opens a reachable rail without waiting for release")
	await wait_frames(20)
	var rail_hit:=button_pixel("tab0")
	var before_tab:int=game.hud.category
	var n:Vector3=rig.surface.global_basis.z
	var probe:=rig.surface.world_at_pixel(rail_hit+Vector2(0,19))+n*.07
	joint(primary_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,probe)
	joint(primary_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,probe+Vector3.UP*.07)
	await wait_frames(9)
	check(game.hud.rail_bend_id=="tab0" and game.hud.rail_bend.y>2.,"A nearby unpinched fingertip pulls the category glass downward")
	var upward:=rig.surface.world_at_pixel(rail_hit-Vector2(0,19))+n*.07
	joint(primary_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,upward)
	joint(primary_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,upward+Vector3.UP*.07)
	await wait_frames(9)
	check(game.hud.rail_bend.y< -2. and game.hud.category==before_tab and game.hud.rail_ripple_id=="","Reversing fingertip motion flexes only the glass, without switching or rippling")
	check(rail_hit.is_equal_approx(button_pixel("tab0")),"Liquid deformation does not move category hit geometry")
	primary_hand.set_hand_joint_flags(XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,0)
	await wait_frames(15)
	check(game.hud.rail_bend.is_zero_approx() and game.hud.rail_ripple_id=="","Loss of hand tracking springs back without a ripple")
	await touch(primary_hand,"tab0")
	check(game.hud.category==0 and game.hud.rail_ripple_id=="tab0" and game.hud.rail_ripple_age>0.,"A real touch confirms the category and starts one ripple")
	var wave_age:float=game.hud.rail_ripple_age
	await wait_frames(4)
	check(game.hud.rail_ripple_age>wave_age,"Ripple advances without being retriggered by a held gesture")
	await wait_frames(23)
	rig.platform.spatial_events=false
	var look_local:=rig.global_transform.affine_inverse()*rig.head.global_transform
	look_local=look_local.looking_at(rig.to_local(rig.surface.world_at_pixel(button_pixel("tab1"))))
	pose(eyes,look_local,&"eye_gaze")
	await wait_frames(10)
	check(game.hud.hover=="tab1" and game.hud.hover_levels.get("tab1",0.)>.6 and game.hud.category==0 and game.hud.rail_ripple_age>=game.hud.RAIL_RIPPLE_TIME,"Live gaze grows only the unselected glass and does not confirm")
	rig.platform.spatial_events=true
	await touch(primary_hand,"items")
	await wait_frames(28)
	var flask:=rig.surface.world_at_pixel(button_pixel("choose_potion"))
	joint(primary_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,flask)
	joint(primary_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,flask+Vector3.RIGHT*.012)
	await wait_frames(4)
	check(rig.hands.ghost!=null and not rig.hands.ghost is Sprite3D,"Selecting a potion previews its actual 3D bottle")
	var floor_point:Vector3=game.player.position+Vector3(.22,.95,-.55)
	joint(primary_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,floor_point)
	joint(primary_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,floor_point+Vector3.RIGHT*.012)
	await wait_frames(3)
	joint(primary_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,floor_point+Vector3.RIGHT*.08)
	await wait_frames(5)
	check(game.mode=="play" and not game.gear.carried("potion") and game.gear.drops.has("potion"),"Releasing a dragged bottle places one physical item on the ground")
	check(game.gear.retrieve(game,"potion") and game.gear.carried("potion"),"The placed item can be picked back up")
	var orb=game.gear.visual(game,"map")
	check(orb.get_children().any(func(n):return n.has_meta("orb_relief")),"A large scene is represented by a moving miniature inside a clear orb")
	orb.free()
	rig.gesture_cooldown=0
	rig.gesture_age=1
	joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist-Vector3.UP*.126)
	await wait_frames(3)
	for i in 9:
		joint(helper_hand,XRHandTracker.HAND_JOINT_WRIST,wrist-Vector3.UP*(.126-(i+1)*.014))
		await wait_frames()
	check(game.mode=="palette","A short upward wrist stroke opens spells without waiting for release")
	await wait_frames(5)
	var spell:=rig.surface.world_at_pixel(button_pixel("spell6"))
	var palm:Vector3=rig.head.to_global(Vector3(.25,-.22,-.34))
	joint(primary_hand,XRHandTracker.HAND_JOINT_PALM,palm)
	joint(helper_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,spell)
	joint(helper_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,spell+Vector3.UP*.012)
	await wait_frames(4)
	joint(helper_hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP,palm)
	joint(helper_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,palm+Vector3.UP*.012)
	await wait_frames(3)
	joint(helper_hand,XRHandTracker.HAND_JOINT_THUMB_TIP,palm+Vector3.UP*.08)
	await wait_frames(3)
	check(game.mode=="play" and game.slot==6,"Support-hand spell drops into the operating palm socket")
	for hand:XRHandTracker in [primary_hand,helper_hand]: XRServer.remove_tracker(hand)
	var start_local:=rig.to_local(rig.head.global_position)+Vector3(.2,-.14,-.48)
	rig.gesture_age=1
	rig.gesture_cooldown=0
	pose(right,Transform3D(Basis.IDENTITY,start_local),&"grip")
	await wait_frames(2)
	for i in 16:
		pose(right,Transform3D(Basis.IDENTITY,start_local+Vector3.DOWN*(i+1)*.014),&"grip")
		await wait_frames(2)
	check(game.mode=="pause" and game.hud.rail_only,"A straight controller downstroke opens the rail without a button")
	await wait_frames()
	check(interface.region_ids.size()>=5,"Native compositor adapter receives authored interactive region IDs")
	var fixed:=button_pixel("tab0")
	game.hud.activate("tab0")
	await wait_frames()
	check(button_pixel("tab0").is_equal_approx(fixed),"Category glyph stays in place after expanding a submenu")
	var old_panel:Vector3=rig.surface.global_position
	var old_head:Transform3D=head.get_pose("default").transform
	pose(head,old_head.translated(Vector3(.21,0,0)))
	await wait_frames(4)
	check(rig.surface.global_position.x>old_panel.x+.18 and game.mode=="pause","Open menu follows a room-scale step")
	game.begin()
	rig.gesture_age=1
	rig.gesture_cooldown=0
	pose(left,Transform3D(Basis.IDENTITY,start_local-Vector3.UP*.23),&"grip")
	await wait_frames(2)
	for i in 16:
		pose(left,Transform3D(Basis.IDENTITY,start_local+Vector3.UP*((i+1)*.015-.23)),&"grip")
		await wait_frames(2)
	check(game.mode=="palette","A straight controller upstroke opens spells without a button")
	rig.platform.spatial_events=false
	var gaze_target:=rig.surface.world_at_pixel(button_pixel("spell3"))
	var gaze_local:=Transform3D(Basis.IDENTITY,rig.to_local(rig.head.global_position)).looking_at(rig.to_local(gaze_target))
	pose(eyes,gaze_local,&"eye_gaze")
	await wait_frames(5)
	check(game.hud.hover=="spell3" and game.slot==6,"Live OpenXR gaze highlights a spell without equipping it")
	interface.eye_supported=false
	await wait_frames(2)
	check(rig.gaze_pixel==Vector2(-1,-1),"Unsupported gaze drops cleanly back to the controller")
	rig.platform.spatial_events=true
	pose(eyes,gaze_local,&"default")
	check(rig.platform.live_gaze(rig.global_transform)==null,"A visionOS selection ray is never replayed as continuous gaze")
	game.begin()
	await wait_frames(2)
	check(interface.region_ids.is_empty(),"Gameplay clears native gaze targets")
	for tracker: XRPositionalTracker in [eyes,head,left,right]:
		XRServer.remove_tracker(tracker)
	game.queue_free()
	await wait_frames(5)
	XRServer.primary_interface=null
	XRServer.remove_interface(interface)
	print("%d XR checks, %d failed"%[checks,failed])
	quit(1 if failed else 0)
