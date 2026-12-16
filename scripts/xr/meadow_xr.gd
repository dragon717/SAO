extends XROrigin3D

# The player body owns the tracking origin. The device owns the camera pose.
const MenuSurface=preload("res://scripts/ui/spatial_menu_surface.gd")
const RoomSurfaces=preload("res://scripts/xr/room_surfaces.gd")
var room_surfaces:RoomSurfaces
const Adapter=preload("res://scripts/xr/platform_adapter.gd")
var platform:=Adapter.new()
var previous_virtual := "meadow"
var arrival_room:=false
var gesture_age:=1.
var gesture_cooldown:=0.
var trails:Dictionary={}
var blocked := false
var last_tip:=Vector3.ZERO
var measured_tip := false
var stick_latched := false
var casting_with_controller := false
var game
var head: XRCamera3D
var action_hand: XRController3D
var support_hand: XRController3D
var sky_depth: MeshInstance3D
var surface:MenuSurface
var helm_press:=-1.
var hands:=preload("res://scripts/xr/hand_interaction.gd").new()
var left_handed:=false
var fan_layout:=false
var gaze_enabled:=true
var gaze_pixel:=Vector2(-1,-1)
var stick_focus:=false
var focus_ray:=Vector2(-1,-1)
var repeat_direction:=Vector2.ZERO
var repeat_timer:=0.
var ui_owner:StringName
var ui_direct:=false
var panel_press_point:=Vector3.ZERO
var panel_press_pixel:=Vector2.ZERO
var stick_rearm:=false
var prefs_path:="user://space-controls.cfg"
var active := false
var travel := false
var sword_mode := false
var right_down := false
var weapon: Node3D
var pinching := false
var gaze := Transform3D.IDENTITY
var first_hand_pose := Vector3.ZERO
var stroke_start := Vector3.FORWARD
var stroke_origin := Vector3.ZERO

func setup(meadow, interface: XRInterface) -> bool:
	if not platform.initialize(interface):
		return false
	game = meadow
	head=XRCamera3D.new()
	support_hand=XRController3D.new()
	action_hand=XRController3D.new()
	active = true
	current = true
	head.near = 0.12
	head.far = 245
	add_child(head)
	head.current = true
	for hand: XRController3D in [support_hand, action_hand]:
		hand.tracker = &"left_hand" if hand == support_hand else &"right_hand"
		hand.pose = &"aim"
		add_child(hand)
	weapon = game.player.avatar.first_weapon
	weapon.reparent(action_hand,false)
	weapon.position = Vector3.ZERO
	weapon.visible = false
	support_hand.button_pressed.connect(_support_press)
	support_hand.button_released.connect(_support_release)
	action_hand.button_pressed.connect(_action_press)
	action_hand.button_released.connect(_action_release)
	surface=MenuSurface.new()
	add_child(surface)
	surface.attach(game.hud)
	hands.setup(self)
	if not OS.has_feature("visionos") and not OS.has_feature("android"): prefs_path=""
	if not prefs_path.is_empty():
		var prefs:=ConfigFile.new()
		if prefs.load(prefs_path)==OK:
			fan_layout=prefs.get_value("controls","fan",false)
			gaze_enabled=prefs.get_value("controls","gaze",true)
			set_left_handed(prefs.get_value("controls","left_handed",false),false)
	if interface.get_name()==&"visionOS":
		sky_depth=MeshInstance3D.new()
		var screen:=QuadMesh.new()
		screen.size=Vector2(2,2)
		sky_depth.mesh=screen
		sky_depth.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		sky_depth.gi_mode=GeometryInstance3D.GI_MODE_DISABLED
		var depth_material:=ShaderMaterial.new()
		depth_material.shader=preload("res://shaders/vision_sky_depth.gdshader")
		depth_material.render_priority=Material.RENDER_PRIORITY_MIN
		sky_depth.material_override=depth_material
		head.add_child(sky_depth)
		RenderingServer.instance_set_ignore_culling(sky_depth.get_instance(),true)
	get_viewport().use_xr = true
	get_viewport().vrs_mode = Viewport.VRS_XR
	get_viewport().use_hdr_2d = true
	surface.place(head.global_transform)
	if game.mode=="title" and not game.was_started:
		# Ask before the first loading frame so a mixed start doesn't flash
		# the full virtual sky. Actors are isolated once the meadow is built.
		if game.arrival.started:game.arrival.start_xr(game)
		elif supports_mixed():set_arrival_room(true)
	return true

func save_settings() -> void:
	if prefs_path.is_empty(): return
	var prefs:=ConfigFile.new()
	prefs.set_value("controls","left_handed",left_handed)
	prefs.set_value("controls","fan",fan_layout)
	prefs.set_value("controls","gaze",gaze_enabled)
	prefs.save(prefs_path)

func set_left_handed(enabled:bool,save:=true) -> void:
	game.keep.hand_down=false
	helm_press=-1.
	if game.place=="meadow": game.flight.let_go()
	hands.reset()
	trails.clear()
	game.cancel_cast()
	game._set_pause(game.mode!="play" or game.time_stopped)
	pinching=false
	right_down=false
	blocked=false
	casting_with_controller=false
	measured_tip=false
	stick_focus=false
	left_handed=enabled
	action_hand.tracker=&"left_hand" if enabled else &"right_hand"
	support_hand.tracker=&"right_hand" if enabled else &"left_hand"
	# Switching trackers resets XRController3D.pose to "default". Restore
	# both aim rays before accepting grip/steering input on the new hands.
	action_hand.pose=&"aim"
	support_hand.pose=&"aim"
	platform.action_tracker=action_hand.tracker
	if save: save_settings()

func set_fan_layout(enabled:bool) -> void:
	fan_layout=enabled
	save_settings()

func labels(for_right_handed:String) -> String:
	if not left_handed: return for_right_handed
	var mirrored:=for_right_handed
	for pair in [["L1","R1"],["L2","R2"],["L3","R3"],["左摇杆","右摇杆"],["左手","右手"]]:
		mirrored=mirrored.replace(pair[0],"◇").replace(pair[1],pair[0]).replace("◇",pair[1])
	return mirrored.replace(" 或 ×","")

func toggle_gaze() -> void:
	gaze_enabled=not gaze_enabled
	if gaze_enabled: platform.request_gaze_permission()
	save_settings()

func cycle_spell() -> void:
	game.choose_spell(posmod(game.slot+1,game.Arts.LIST.size()))

func update_navigation(dt:float,ray:Vector2) -> void:
	var axis:=support_hand.get_vector2(&"primary")
	if game.hud.stick_slider:
		game.hud.glass.thickness=clampf(game.hud.glass.thickness+axis.x*dt*.53,0.,1.)
		return
	var other:=action_hand.get_vector2(&"primary")
	if other.length_squared()>axis.length_squared(): axis=other
	if axis.length()<.35:
		repeat_direction=Vector2.ZERO
		stick_rearm=false
	elif not stick_rearm and axis.length()>.62:
		var direction:=Vector2(signf(axis.x),0) if absf(axis.x)>absf(axis.y) else Vector2(0,-signf(axis.y))
		repeat_timer-=dt
		if direction!=repeat_direction or repeat_timer<=0.:
			if not stick_focus: game.hud.set_focus("")
			game.hud.navigate(direction)
			stick_focus=true
			focus_ray=ray
			repeat_timer=.37 if direction!=repeat_direction else .16
			repeat_direction=direction
	if stick_focus and ray!=Vector2(-1,-1) and focus_ray!=Vector2(-1,-1) and ray.distance_to(focus_ray)>42. and axis.length()<.35:
		stick_focus=false
	if not stick_focus: game.hud.hover_at(ray)

func select_at(ray:Transform3D,role:XRController3D) -> void:
	if game.hud.ui_capture!="":return
	if hands.drag_id!="" and hands.drag_owner==role.tracker:
		hands.grasped=true
		return
	var pixel:=gaze_pixel if gaze_pixel!=Vector2(-1,-1) and role==action_hand else surface.pixel_at(ray)
	var id:String=game.hud.hover if stick_focus else game.hud.button_at(pixel,6.)
	if not stick_focus and game.hud.begin_control(pixel):
		ui_owner=role.tracker
		ui_direct=false
		panel_press_pixel=pixel
		panel_press_point=role.global_position
		return
	if hands.contact.has(role.tracker) and hands.drag_id=="": return
	var point:Variant=hands.hand_point(role)
	if hands.is_draggable(id) and point!=null and not stick_focus:
		hands.press(role,id,point)
	else: game.hud.activate(id,Vector2(-1,-1) if stick_focus else pixel)

func supports_mixed() -> bool:
	return platform.supports_mixed()

# The title clearing uses the compositor without creating a room trial.
func set_arrival_room(enable:bool) -> bool:
	if enable==arrival_room: return true
	if game.was_started or game.place!="meadow" or (enable and game.mode!="title"): return false
	if not platform.set_mixed(enable,get_viewport()): return false
	arrival_room=enable
	if sky_depth: sky_depth.visible=not enable
	game.environment.background_mode=Environment.BG_COLOR if enable else Environment.BG_SKY
	game.environment.fog_enabled=not enable
	if game.arrival.started:game.arrival.isolate(game,enable)
	game.hud.queue_redraw()
	return true

func set_mixed(enable: bool) -> bool:
	if not platform.set_mixed(enable,get_viewport()): return false
	if sky_depth: sky_depth.visible=not enable
	if enable:
		previous_virtual=game.place
		room_surfaces=RoomSurfaces.new()
		game.add_child(room_surfaces)
		room_surfaces.start(game,self)
	elif room_surfaces:
		room_surfaces.stop()
		room_surfaces=null
	return true

func _process(dt: float) -> void:
	if not active: return
	var show_hud:bool=game.keep.cabin.active() or game.keep.engaged() or game.mode!="play" or game.trial.active() or game.status_time>0. or game.cleave_mode or (game.rite.running() and not game.rite.releasing()) or (not game.local_prompt().is_empty() and (game.place!="coast" or not game.site.controls_motion() or game.land.train.clock-game.land.last_board<4.2))
	if game.link.active:show_hud=game.link.clock<1.04
	if surface.visible!=show_hud:
		surface.visible=show_hud
		surface.canvas.render_target_update_mode=SubViewport.UPDATE_ALWAYS if show_hud else SubViewport.UPDATE_DISABLED
	var physical:=platform.controller_aim()
	if casting_with_controller and (not physical or not action_hand.get_has_tracking_data()):
		casting_with_controller=false
		pinching=false
		right_down=false
		game.cancel_cast()
	if blocked and not support_hand.get_has_tracking_data(): blocked=false
	if game.place=="meadow" and game.flight.carrier==&"call" and not support_hand.get_has_tracking_data():
		game.flight.let_go()
	weapon.visible = game.gear.carried("sword" if sword_mode else "staff") and (right_down or physical) and game.mode=="play" and not game.keep.cabin.aboard() and not travel and action_hand.get_has_tracking_data()
	if not game.keep.engaged() and not game.keep.cabin.aboard():_update_gesture(dt)
	if ui_owner!=&"" and game.hud.ui_capture!="":
		var owner_hand:=action_hand if ui_owner==action_hand.tracker else support_hand
		if ui_direct:
			var t:Variant=hands.hand_point(owner_hand)
			if t!=null:
				var local:=surface.to_local(t)
				game.hud.move_control((Vector2(local.x/surface.world_size.x,-local.y/surface.world_size.y)+Vector2(.5,.5))*Vector2(surface.PIXELS))
		elif physical:
			var pixel:=surface.pixel_at(owner_hand.global_transform,false)
			if pixel!=Vector2(-1,-1): game.hud.move_control(pixel)
		else:
			var delta:=surface.global_basis.inverse()*(owner_hand.global_position-panel_press_point)
			game.hud.move_control(panel_press_pixel+Vector2(delta.x/surface.world_size.x,-delta.y/surface.world_size.y)*Vector2(surface.PIXELS))

	gaze_pixel=Vector2(-1,-1)
	if gaze_enabled and game.mode!="play" and game.hud.ui_capture=="" and hands.drag_id=="":
		var eye_ray:Variant=platform.live_gaze(global_transform)
		if eye_ray!=null: gaze_pixel=surface.pixel_at(eye_ray)
	if physical and game.mode!="play" and game.hud.ui_capture=="":
		var pointer:=surface.pixel_at(right_aim_pose()) if action_hand.get_has_tracking_data() else Vector2(-1,-1)
		update_navigation(dt,gaze_pixel if gaze_pixel!=Vector2(-1,-1) else pointer)
	elif gaze_pixel!=Vector2(-1,-1): game.hud.hover_at(gaze_pixel)
	elif game.mode=="play":
		stick_focus=false
	hands.update(dt,physical)
	var head_tracker:=XRServer.get_tracker(&"head") as XRPositionalTracker
	var pose:=head_tracker.get_pose(&"default") if head_tracker else null
	surface.update_anchor(head.global_transform,game.mode,pose!=null and pose.has_tracking_data,dt)
	if not physical and game.mode!="play" and game.hud.ui_capture=="" and gaze_pixel==Vector2(-1,-1):
		var preview:Vector2=hands.hover_pixel
		# Standard visionOS only reports a selection ray on pinch. In the
		# absence of a system hover effect offer a visual head-aim fallback.
		# It never becomes gaze_pixel or the source of a selection.
		if preview==Vector2(-1,-1) and gaze_enabled and platform.interface.get_name()==&"visionOS" and not platform.interface.has_method("set_menu_hover_regions") and pose and pose.has_tracking_data:
			preview=surface.pixel_at(head.global_transform)
		if preview!=Vector2(-1,-1) or game.hud.hover!="":game.hud.hover_at(preview)
	platform.submit_system_hover(self,surface,game.hud.buttons,gaze_enabled and game.mode!="play" and game.hud.drawn_mode==game.mode)
	if pinching and game.drawing:
		game.line_end = stroke_pixel(-aim_ray().basis.z)

func _exit_tree() -> void:
	if active and platform.interface and platform.interface.has_method("set_menu_hover_regions"):
		platform.interface.call("set_menu_hover_regions",PackedVector3Array(),PackedInt32Array(),PackedVector3Array())

func stroke_pixel(ray_dir: Vector3) -> Vector2:
	return surface.pixel_at(Transform3D(Basis.looking_at(ray_dir),stroke_origin),false)

func right_aim_pose() -> Transform3D:
	var tracker:=XRServer.get_tracker(action_hand.tracker) as XRPositionalTracker
	var pose:=tracker.get_pose(&"aim") if tracker else null
	if pose and pose.has_tracking_data:
		return global_transform*pose.get_adjusted_transform()
	return action_hand.global_transform

func uses_sense_layout() -> bool:
	return platform.spatial_events and platform.controller_aim() and action_hand.get_has_tracking_data()

func turn_with_stick() -> void:
	if not platform.controller_aim() or not action_hand.get_has_tracking_data():
		stick_latched=false
		return
	var axis:=action_hand.get_vector2(&"primary").x
	if absf(axis)<.35:
		stick_latched=false
	elif absf(axis)>.75 and not stick_latched:
		stick_latched=true
		if game.mode!="play" or game.place=="room" or game.held or game.cleave_mode: return
		var pivot:=head.global_position
		game.player.rotate_y(-signf(axis)*PI/6.)
		var offset:=pivot-head.global_position
		game.player.global_position+=Vector3(offset.x,0,offset.z)
		measured_tip=false

func aim_ray() -> Transform3D:
	if platform.controller_aim() and action_hand.get_has_tracking_data(): return right_aim_pose()
	if not pinching:
		return head.global_transform
	var offset := hand_position() - first_hand_pose
	var direction := (-gaze.basis.z * .70 + offset).normalized()
	return Transform3D(Basis.looking_at(direction), gaze.origin)

func _begin_pinch() -> void:
	var tracker := XRServer.get_tracker(&"/user/eyes_ext") as XRPositionalTracker
	var pose := tracker.get_pose(&"default") if tracker else null
	gaze = global_transform * pose.get_adjusted_transform() if pose and pose.has_tracking_data else head.global_transform
	# Input signals can precede XRNode3D's per-frame transform update.
	if (platform.controller_aim() or not platform.spatial_events) and action_hand.get_has_tracking_data(): gaze=right_aim_pose()
	first_hand_pose = hand_position()
	pinching = true

func hand_position() -> Vector3:
	var hand := XRServer.get_tracker(action_hand.tracker) as XRPositionalTracker
	var aim := hand.get_pose(&"aim") if hand else null
	return to_global(aim.get_adjusted_transform().origin) if aim and aim.has_tracking_data else action_hand.global_position

func _support_press(action: StringName) -> void:
	if game.mode=="play" and game.place=="meadow" and game.keep.cabin.aboard():
		if action==&"ax_button" and game.keep.cabin.inside():game.keep.cabin.crossing.invite(game)
		elif action in [&"menu_button",&"trigger_click"]:game.menu()
		elif action==&"by_button" and game.keep.cabin.inside():
			game.keep.cabin.space.hearth.hand_held=true
		return
	if game.mode=="play" and game.place=="meadow" and not game.keep.cabin.aboard() and (game.keep.pilot or game.keep.nearby(game)):
		if action==&"ax_button" or (action==&"grip_click" and game.keep.pilot and platform.controller_aim() and not game.keep.grasp.active()):
			game.keep.cabin.call_lift(game)
			return
	if game.mode=="play" and game.keep.pilot and action!=&"menu_button":
		if action==&"trigger_click":
			if platform.controller_aim():game.menu()
			elif game.keep.hand_down:
				game.keep.hand_down=false
				var point:Variant=hands.hand_point(action_hand)
				if point!=null:
					var local:=head.to_local(point)
					if local.y>.243:
						if local.x>.0:game.keep.spell.request(game)
						else:game.keep.spell.salute(game)
					else:game.keep.grasp.request(game,(2 if local.y>-.14 else 0)+(1 if local.x>.05 else 0))
			else:game.keep.release(game)
		return
	if action==&"by_button" and game.place=="meadow" and game.mode=="play":
		game.flight.call_bird(game)
		return
	if action==&"primary_click" and game.mode=="play":
		game.open_spell_palette()
		return
	if action==&"trigger_click" and not platform.controller_aim() and game.mode in ["pause","palette","book"]:
		if hands.drag_id!="": return
		var eyes:=XRServer.get_tracker(&"/user/eyes_ext") as XRPositionalTracker
		var pose:=eyes.get_pose(&"default") if eyes else null
		var ray:Transform3D=global_transform*pose.get_adjusted_transform() if pose and pose.has_tracking_data else head.global_transform
		if game.hud.button_at(surface.pixel_at(ray))!="" or hands.contact.has(support_hand.tracker):
			select_at(ray,support_hand)
			return
	if action==&"grip_click":
		blocked=game.mode=="play"
		return
	if action not in [&"trigger_click",&"menu_button",&"ax_button"]: return
	pinching = false
	travel = false
	if game.mode=="pause" and game.hud.picture_panel.opened:
		game.hud.picture_panel.close(game.hud)
	elif game.mode=="pause" and game.hud.pending_destination!="":
		game.hud.pending_destination=""
	elif game.mode=="pause" and game.hud.pending_item!="":
		game.hud.pending_item=""
	elif game.mode == "confirm":
		game.dismiss_reset()
	elif game.mode=="glass_lab":
		game.close_glass_lab()
	elif game.mode=="tutorial":
		game.close_tutorial()
	elif game.mode == "play":
		stick_rearm=true
		game.menu()
	elif game.was_started:
		game.begin()

func _support_release(action:StringName) -> void:
	if action==&"by_button" and game.place=="meadow" and game.keep.cabin.aboard():
		if game.keep.cabin.space.hearth:game.keep.cabin.space.hearth.hand_held=false
		return
	if action==&"by_button" and game.place=="meadow" and game.flight.carrier==&"call":
		game.flight.send(game)
		return
	if action==&"trigger_click":
		if ui_owner==support_hand.tracker:
			game.hud.end_control()
			ui_owner=&""
		hands.release(support_hand)
	if action==&"grip_click": blocked=false

func _sample_bird(dt:float) -> bool:
	if game.place!="meadow" or game.mode not in ["title","play"] or not game.flight.is_inside_tree(): return false
	var flight=game.flight
	if flight.carrier==&"call": return true
	if game.mode=="play" and not (pinching or travel or blocked):
		var contact:=false
		for hand:XRController3D in [support_hand,action_hand]:
			var point:Variant=hands.hand_point(hand)
			if game.guests.touch(game,hand.tracker,point): contact=true
		if contact:
			gesture_cooldown=.22
			return true
	for hand:XRController3D in [support_hand,action_hand]:
		var palm:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_PALM)
		var other:=action_hand if hand==support_hand else support_hand
		var tip:Variant=hands.sample(other,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP)
		flight.sample(game,dt,hand.tracker,palm,tip)
		if flight.phase==flight.Phase.PALM and flight.carrier==hand.tracker:
			gesture_cooldown=.34
			return true
	return false

func _update_gesture(dt:float) -> void:
	gesture_cooldown=maxf(0.,gesture_cooldown-dt)
	if hands.drag_id!="" or game.hud.ui_capture!="" or not hands.contact.is_empty() or _sample_bird(dt):
		trails.clear()
		return
	if not _can_stroke():
		trails.clear()
		return
	for hand:XRController3D in [support_hand,action_hand]:
		var tracker:=XRServer.get_tracker(hand.tracker) as XRPositionalTracker
		var grip:=tracker.get_pose(&"grip") if tracker else null
		var wrist:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_WRIST)
		var palm:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_PALM) if wrist==null else null
		var point:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP)
		var thumb:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_THUMB_TIP)
		var gripping:bool=point!=null and thumb!=null and point.distance_to(thumb)<.032
		var hardware:Variant=null
		if grip and grip.has_tracking_data and wrist==null and palm==null and not gripping:
			hardware=global_transform*grip.get_adjusted_transform().origin
		_feed_stroke(hand.tracker+"_controller",hardware,dt,true)
		var intentional:=false
		if point!=null and wrist!=null and not gripping:
			var middle:Variant=hands.sample(hand,XRHandTracker.HAND_JOINT_MIDDLE_FINGER_TIP)
			intentional=middle!=null and point.distance_to(middle)<.065 and wrist.distance_to(point)>.126 and wrist.distance_to(middle)>.126
		# Never bridge data from different joints, or combine hand tracking
		# and an emulated controller pose into a single stroke.
		_feed_stroke(hand.tracker+"_wrist",null if gripping else wrist,dt,false,intentional)
		_feed_stroke(hand.tracker+"_palm",null if gripping else palm,dt,false)

func _can_stroke() -> bool:
	if pinching or blocked or travel or right_down or game.held or game.cleave_mode:return false
	if game.link.active or game.rite.running() or game.dance.playing() or game.hud.pending_item!="" or game.hud.pending_destination!="":return false
	return game.mode in ["play","pause","palette","book","techniques"]

func _feed_stroke(source:StringName,sample:Variant,dt:float,controller:bool,deliberate:=false) -> void:
	if sample==null:
		trails.erase(source)
		return
	var relative:Vector3=sample-head.global_position
	var level:=relative.rotated(Vector3.UP,-head.global_rotation.y)
	track_gesture(level,dt,source,sample,controller,deliberate)

func track_gesture(point:Vector3,dt:float,source:StringName=&"test",world:Variant=null,controller:=false,deliberate:=false) -> void:
	if gesture_age>=1.:
		trails.clear()
		gesture_age=0.
	if not _can_stroke() or gesture_cooldown>0. or point.z>-.115 or point.z< -1.24 or absf(point.x)>.96 or absf(point.y)>.81:
		trails.erase(source)
		return
	var real:Vector3=point if world==null else world
	var trail:Dictionary=trails.get(source,{"time":0.,"samples":[]})
	var samples:Array=trail.samples
	trail.time+=dt
	# A missed tracking interval is not a fast stroke.
	if not samples.is_empty() and (dt>.145 or real.distance_to(samples[-1].world)>.055+dt*3.65):
		samples.clear()
	while not samples.is_empty() and trail.time-samples[0].t>.55:samples.pop_front()
	trails[source]=trail
	if not samples.is_empty() and point.distance_to(samples[-1].p)<.003:return
	samples.append({"p":point,"world":real,"t":trail.time,"pointing":deliberate})
	var opening:bool=game.mode=="play"
	var path:=0.
	for i in range(samples.size()-2,-1,-1):
		var start:Dictionary=samples[i]
		var delta:Vector3=point-start.p
		var age:float=trail.time-start.t
		path+=Vector3(samples[i+1].p).distance_to(start.p)
		if age<.061:continue
		var travel_m:=absf(delta.y) if opening else -delta.x
		var threshold:=.15 if controller else (.084 if deliberate and start.pointing else .109)
		if not opening:threshold=.15
		if travel_m<threshold or travel_m<path*.76 or travel_m<age*.235:continue
		if absf(delta.z)>travel_m*.59:continue
		# A nod or a sidestep can move a hand in view space. Check the
		# measured hand also travelled in the intended world direction.
		var absolute:Vector3=real-start.world
		if world!=null:absolute=absolute.rotated(Vector3.UP,-head.global_rotation.y)
		var along:=absolute.y*signf(delta.y) if opening else -absolute.x
		if along<travel_m*.65:continue
		gesture_cooldown=.50
		trails.clear()
		if not opening:
			game.begin()
		elif delta.y<0.:
			game.menu()
			game.hud.show_droplets()
		else:game.open_spell_palette()
		if opening and not controller:surface.hand_anchor(head.global_transform,world if world!=null else head.to_global(point))
		return


func _action_press(action: StringName) -> void:
	if game.mode=="play" and game.place=="meadow":
		var cabin=game.keep.cabin
		if cabin.aboard():
			if action==&"menu_button":game.menu()
			elif cabin.inside():
				if action==&"grip_click":cabin.crossing.request(game)
				elif action==&"ax_button":cabin.toggle_flight(game)
				elif action==&"by_button":travel=not travel
				elif action==&"trigger_click":
					var ray:=aim_ray()
					cabin.space.see(game)
					cabin.space.prompt(cabin.local_player(game))
					if not travel and not cabin.space.action_id.is_empty() and -ray.basis.z.y<-.36:
						cabin.action(game)
					elif not platform.controller_aim() and not travel and not cabin.crossing.candidate(game).is_empty() and -ray.basis.z.y>.22:
						cabin.crossing.request(game)
					elif travel or (not platform.controller_aim() and -ray.basis.z.y<-.36):
						if teleport(ray):travel=false
					else:cabin.action(game)
			return
		if action==&"trigger_click" and cabin.at_gate(game):
			cabin.board(game)
			return
		if action==&"trigger_click" and not platform.controller_aim() and game.keep.nearby(game) and -head.global_basis.z.y>.33:
			cabin.call_lift(game)
			return
	if game.mode=="play" and game.keep.pilot:
		if action==&"primary_click" and support_hand.get_has_tracking_data() and support_hand.get_vector2(&"primary").y>.5:
			game.keep.spell.request(game)
		elif action==&"primary_click" and support_hand.get_has_tracking_data() and support_hand.get_vector2(&"primary").y<-.5:
			game.keep.spell.salute(game)
		elif action in [&"ax_button",&"grip_click"]:
			var other:=support_hand.get_has_tracking_data() and support_hand.get_vector2(&"primary").x>.45
			game.keep.grasp.request(game,(2 if action==&"grip_click" else 0)+(1 if other else 0))
		elif action==&"primary_click":game.keep.grasp.gust(game)
		elif action==&"by_button":game.keep.release(game)
		elif action==&"menu_button":game.menu()
		elif action==&"trigger_click":
			if platform.controller_aim():game.keep.toggle(game)
			else:
				helm_press=game.keep.clock
				game.keep.hand_down=true
		return
	if game.link.active and action==&"trigger_click":
		game.link.stop()
		return
	if game.mode=="play" and game.rite.running():
		if action==&"trigger_click" and not pinching:
			pinching=true
			game.rite.press(game)
		elif action in [&"by_button",&"menu_button"]:
			pinching=false
			game.cancel_cast()
		return
	if action==&"trigger_click" and game.hud.stick_slider:
		game.hud.end_control()
		return
	if action==&"primary_click" and game.mode=="play":
		cycle_spell()
		return
	if action==&"menu_button":
		_support_press(action)
		return
	if action==&"ax_button" and game.mode!="play" and not pinching and platform.controller_aim():
		if stick_focus: game.hud.activate(game.hud.hover)
		else: game.hud.click(gaze_pixel if gaze_pixel!=Vector2(-1,-1) else surface.pixel_at(right_aim_pose()))
		return
	if action==&"grip_click" and game.mode=="play":
		if sword_mode:
			game.select_slot(game.slot)
		else:
			game.equip_sword()
		return
	if action==&"by_button" and game.mode=="play" and game.place!="room":
		arm_travel()
		return
	if action != &"trigger_click" or pinching: return
	right_down = game.mode=="play"
	casting_with_controller=right_down and platform.controller_aim()
	_begin_pinch()
	if game.mode != "play":
		select_at(gaze,action_hand)
		pinching = false
	elif game.gear.retrieve(game,game.gear.nearest(game,hand_position(),.28,gaze)):
		pinching=false
	elif travel:
		if teleport(gaze):
			travel = false
		else:
			game.note("请选择附近空旷的地面")
		pinching = false
	elif not game.local_prompt().is_empty() and game.local_action():
		pinching=false
		right_down=false
		casting_with_controller=false
	elif game.place=="meadow" and not sword_mode and game.slot!=game.Arts.WATER and game.guests.interact(game,game.guests.nearby(gaze,true)):
		pinching=false
		right_down=false
		casting_with_controller=false
	elif sword_mode:
		if not platform.controller_aim() or game.dance.selected>=0: game.swing_sword()
		pinching = false
	elif game.cleave_mode:
		game.drawing = true
		stroke_origin = gaze.origin
		stroke_start = -gaze.basis.z
		game.line_start = stroke_pixel(stroke_start)
		game.line_end = game.line_start
	else:
		game.start_cast()

func _action_release(action: StringName) -> void:
	if action==&"trigger_click" and game.keep.hand_down:
		game.keep.hand_down=false
		if game.mode=="play" and game.keep.pilot and game.keep.clock-helm_press<.27:game.keep.toggle(game)
		return
	if action != &"trigger_click": return
	if ui_owner==action_hand.tracker:
		game.hud.end_control()
		ui_owner=&""
	if hands.release(action_hand):
		pinching=false
		right_down=false
		casting_with_controller=false
		return
	casting_with_controller=false
	right_down = false
	if not pinching: return
	if game.mode == "play":
		if game.drawing:
			var end_dir := -aim_ray().basis.z
			game.line_end = stroke_pixel(end_dir)
			if stroke_start.angle_to(end_dir) > .035:
				game.cut_rays(stroke_origin, stroke_start, end_dir)
			else:
				game.drawing = false
				game.note("请横向划出更长的斩线")
		else:
			game.release_cast()
	pinching = false

func arm_travel() -> void:
	game.begin()
	travel = true
	game.note("指向地面，按 R2 转移 · L2 取消" if uses_sense_layout() else "看向地面并捏合转移 · 左手取消")

func sample_swing(dt: float) -> void:
	if game.dance.playing() or not (sword_mode and action_hand.get_has_tracking_data() and platform.controller_aim()) or dt<=0:
		measured_tip=false
		return
	var tip:=weapon.to_global(Vector3.UP*1.15)
	if measured_tip and tip.distance_to(last_tip)/dt>1.55 and game.trial.active() and not game.time_stopped and game.trial.melee_cd<=0:
		var target:Vector3=game.trial.actor.global_position+Vector3.UP*.65
		var closest:=Geometry3D.get_closest_point_to_segment(target,last_tip,tip)
		if closest.distance_to(target)<.76:
			game.trial.strike(target,1.4,27.)
			game.trial.melee_cd=.37
			action_hand.trigger_haptic_pulse("haptic",0,.45,.06,0)
	last_tip=tip
	measured_tip=true

func sync_body() -> void:
	# Consume room-scale tracking displacement once, with the same collision as locomotion.
	var body := game.player as CharacterBody3D
	var delta := head.global_position-body.global_position
	delta.y = 0
	if delta.length_squared()<.000001: return
	body.move_and_collide(delta)
	global_position -= delta

func teleport(ray: Transform3D) -> bool:
	var player = game.player
	var indoors:bool=game.keep.cabin.inside()
	if game.keep.cabin.aboard() and (not indoors or game.keep.cabin.crossing.hero.busy() or game.keep.cabin.crossing.hero.landed):return false
	var hit: Dictionary = player.trace(ray.origin,ray.origin-ray.basis.z*(5.5 if indoors else 18.),32 if indoors else 3)
	if hit.is_empty() or hit.normal.y < .85: return false
	var foot: Vector3 = hit.position
	if indoors:
		var target:Vector3=game.keep.cabin.deck_frame.affine_inverse()*foot
		if not game.keep.cabin.walk_surface(target):return false
	elif game.place=="room" or (game.site and game.site.controls_motion()) or absf(foot.x)>player.max_extent or absf(foot.z)>player.max_extent:return false
	if game.place=="arena" and Vector2(foot.x,foot.z).length()>12.25: return false
	var col := player.get_child(0) as CollisionShape3D
	var q := PhysicsShapeQueryParameters3D.new()
	q.shape = col.shape
	q.transform = Transform3D(player.global_basis,foot+col.position+Vector3.UP*.04)
	q.collision_mask = player.collision_mask
	q.exclude = [player.get_rid()]
	if not player.get_world_3d().direct_space_state.intersect_shape(q,1).is_empty(): return false
	player.global_position = foot + Vector3.UP*.03
	player.velocity = Vector3.ZERO
	return true
