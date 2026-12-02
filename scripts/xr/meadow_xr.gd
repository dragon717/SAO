extends XROrigin3D

# The player body owns the tracking origin. The device owns the camera pose.
const PANEL_SIZE := Vector2(1.78, 1.00125)
const RoomSurfaces=preload("res://scripts/xr/room_surfaces.gd")
var room_surfaces:RoomSurfaces
const Adapter=preload("res://scripts/xr/platform_adapter.gd")
const PANEL_DISTANCE := 1.7
var platform:=Adapter.new()
var previous_virtual := "meadow"
var gesture_origin:=Vector3.ZERO
var gesture_age:=1.
var gesture_cooldown:=0.
var blocked := false
var last_tip:=Vector3.ZERO
var measured_tip := false
const PIXELS := Vector2i(1280, 720)
var game
var head: XRCamera3D
var right: XRController3D
var left: XRController3D
var panel: MeshInstance3D
var canvas: SubViewport
var active := false
var travel := false
var sword_mode := false
var right_down := false
var weapon: Node3D
var waiting_for_head := true
var pinching := false
var gaze := Transform3D.IDENTITY
var first_hand_pose := Vector3.ZERO
var stroke_start := Vector3.FORWARD
var stroke_origin := Vector3.ZERO
var panel_mode := ""

func setup(meadow, interface: XRInterface) -> bool:
	if not platform.initialize(interface):
		return false
	game = meadow
	head=XRCamera3D.new()
	left=XRController3D.new()
	right=XRController3D.new()
	panel=MeshInstance3D.new()
	canvas=SubViewport.new()
	active = true
	current = true
	head.near = 0.12
	head.far = 245
	add_child(head)
	head.current = true
	for hand: XRController3D in [left, right]:
		hand.tracker = &"left_hand" if hand == left else &"right_hand"
		hand.pose = &"aim"
		add_child(hand)
	weapon = game.player.avatar.first_weapon
	weapon.reparent(right,false)
	weapon.position = Vector3.ZERO
	weapon.visible = false
	left.button_pressed.connect(_left_press)
	left.button_released.connect(_left_release)
	right.button_pressed.connect(_right_press)
	right.button_released.connect(_right_release)
	canvas.size = PIXELS
	canvas.transparent_bg = true
	canvas.disable_3d = true
	canvas.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(canvas)
	game.hud.reparent(canvas, false)
	game.hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var quad := QuadMesh.new()
	quad.size = PANEL_SIZE
	panel.mesh = quad
	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	material.no_depth_test = true
	material.render_priority = 100
	material.albedo_texture = canvas.get_texture()
	panel.material_override = material
	panel.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(panel)
	get_viewport().use_xr = true
	get_viewport().vrs_mode = Viewport.VRS_XR
	get_viewport().use_hdr_2d = true
	place_panel()
	return true

func place_panel() -> void:
	panel.global_transform = head.global_transform.translated_local(Vector3(0, 0, -PANEL_DISTANCE))

func supports_mixed() -> bool:
	return platform.supports_mixed()

func set_mixed(enable: bool) -> bool:
	if not platform.set_mixed(enable,get_viewport()): return false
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
	var physical:=platform.controller_aim()
	weapon.visible = (right_down or physical) and game.mode=="play" and not travel and right.get_has_tracking_data()
	_update_gesture(dt)
	if game.mode=="pause" and panel_mode=="pause" and head.global_position.distance_to(panel.global_position)>PANEL_DISTANCE+1.:
		game.begin()
	if physical and game.mode!="play" and right.get_has_tracking_data():
		game.hud.hover_at(screen_point(right.global_transform))
	if waiting_for_head or game.mode == "play" or panel_mode != game.mode:
		place_panel()
		panel_mode = game.mode
		if waiting_for_head:
			var tracker := XRServer.get_tracker(&"head") as XRPositionalTracker
			var pose := tracker.get_pose(&"default") if tracker else null
			waiting_for_head = not (pose and pose.has_tracking_data)
	if pinching and game.drawing:
		game.line_end = stroke_pixel(-aim_ray().basis.z)

func screen_point(ray: Transform3D) -> Vector2:
	var local := panel.global_transform.affine_inverse() * ray
	var direction := -local.basis.z
	if direction.z >= -0.0001: return Vector2(-1,-1)
	var distance := -local.origin.z / direction.z
	if distance < 0.: return Vector2(-1,-1)
	var hit := local.origin + direction * distance
	return Vector2(hit.x/PANEL_SIZE.x+.5, .5-hit.y/PANEL_SIZE.y) * Vector2(PIXELS)

func stroke_pixel(ray_dir: Vector3) -> Vector2:
	return screen_point(Transform3D(Basis.looking_at(ray_dir), stroke_origin))

func aim_ray() -> Transform3D:
	if platform.controller_aim() and right.get_has_tracking_data(): return right.global_transform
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
	if platform.controller_aim() and right.get_has_tracking_data(): gaze=right.global_transform
	first_hand_pose = hand_position()
	pinching = true

func hand_position() -> Vector3:
	var hand := XRServer.get_tracker(right.tracker) as XRPositionalTracker
	var aim := hand.get_pose(&"aim") if hand else null
	return to_global(aim.get_adjusted_transform().origin) if aim and aim.has_tracking_data else right.global_position

func _left_press(action: StringName) -> void:
	if action==&"grip_click":
		blocked=game.mode=="play"
		return
	if action not in [&"trigger_click",&"menu_button",&"ax_button"]: return
	pinching = false
	travel = false
	if game.mode == "confirm":
		game.dismiss_reset()
	elif game.mode=="tutorial":
		game.close_tutorial()
	elif game.mode == "play":
		game.menu()
	elif game.was_started:
		game.begin()

func _left_release(action:StringName) -> void:
	if action==&"grip_click": blocked=false

func _update_gesture(dt:float) -> void:
	gesture_cooldown=maxf(0.,gesture_cooldown-dt)
	var sample: Vector3
	var hand:=XRServer.get_tracker(&"/user/hand_tracker/left") as XRHandTracker
	if hand and hand.has_tracking_data and (hand.get_hand_joint_flags(XRHandTracker.HAND_JOINT_WRIST)&XRHandTracker.HAND_JOINT_FLAG_POSITION_TRACKED):
		sample=to_global(hand.get_hand_joint_transform(XRHandTracker.HAND_JOINT_WRIST).origin)
	elif platform.controller_aim() and left.get_has_tracking_data():
		sample=left.global_position
	else:
		gesture_age=1.
		return
	track_gesture(head.to_local(sample),dt)

func track_gesture(point:Vector3,dt:float) -> void:
	gesture_age+=dt
	if gesture_age>.48 or gesture_cooldown>0. or point.z>-.1:
		gesture_origin=point
		gesture_age=0.
		return
	var delta:=point-gesture_origin
	var opening:bool=game.mode=="play" and delta.y<-.15 and absf(delta.x)<.09 and not game.held and not game.cleave_mode
	var closing:bool=game.mode=="pause" and delta.x<-.18 and absf(delta.y)<.11
	if opening or closing:
		gesture_cooldown=.55
		gesture_origin=point
		if opening: game.menu()
		else: game.begin()

func _right_press(action: StringName) -> void:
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
	_begin_pinch()
	if game.mode != "play":
		game.hud.click(screen_point(gaze))
		pinching = false
	elif travel:
		if teleport(gaze):
			travel = false
		else:
			game.note("请选择附近空旷的地面")
		pinching = false
	elif sword_mode:
		if not platform.controller_aim(): game.swing_sword()
		pinching = false
	elif game.cleave_mode:
		game.drawing = true
		stroke_origin = gaze.origin
		stroke_start = -gaze.basis.z
		game.line_start = stroke_pixel(stroke_start)
		game.line_end = game.line_start
	else:
		game.start_cast()

func _right_release(action: StringName) -> void:
	if action != &"trigger_click": return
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
	game.note("看向地面并捏合转移 · 左手取消")

func sample_swing(dt: float) -> void:
	if not (sword_mode and right.get_has_tracking_data() and platform.controller_aim()) or dt<=0:
		measured_tip=false
		return
	var tip:=weapon.to_global(Vector3.UP*1.15)
	if measured_tip and tip.distance_to(last_tip)/dt>1.55 and game.trial.active() and not game.time_stopped and game.trial.melee_cd<=0:
		var target:Vector3=game.trial.actor.global_position+Vector3.UP*.65
		var closest:=Geometry3D.get_closest_point_to_segment(target,last_tip,tip)
		if closest.distance_to(target)<.76:
			game.trial.strike(target,1.4,27.)
			game.trial.melee_cd=.37
			right.trigger_haptic_pulse("haptic",0,.45,.06,0)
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
	var hit: Dictionary = player.trace(ray.origin,ray.origin-ray.basis.z*18.,3)
	if hit.is_empty() or hit.normal.y < .85: return false
	var foot: Vector3 = hit.position
	if game.place=="room" or absf(foot.x)>52. or absf(foot.z)>52.: return false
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
