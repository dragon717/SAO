extends XROrigin3D

# The player body owns the tracking origin. The device owns the camera pose.
const PANEL_SIZE := Vector2(1.78, 1.00125)
const PIXELS := Vector2i(1280, 720)
var game
var head := XRCamera3D.new()
var right := XRController3D.new()
var left := XRController3D.new()
var panel := MeshInstance3D.new()
var canvas := SubViewport.new()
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
	if not interface or not (interface.is_initialized() or interface.initialize()):
		return false
	game = meadow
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
	panel.global_transform = head.global_transform.translated_local(Vector3(0, 0, -1.45))

func _process(_dt: float) -> void:
	if not active: return
	weapon.visible = right_down and game.mode=="play" and not travel and right.get_has_tracking_data()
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
	first_hand_pose = hand_position()
	pinching = true

func hand_position() -> Vector3:
	var hand := XRServer.get_tracker(right.tracker) as XRPositionalTracker
	var aim := hand.get_pose(&"aim") if hand else null
	return to_global(aim.get_adjusted_transform().origin) if aim and aim.has_tracking_data else right.global_position

func _left_press(action: StringName) -> void:
	if action != &"trigger_click": return
	pinching = false
	travel = false
	if game.mode == "confirm":
		game.dismiss_reset()
	elif game.mode == "play":
		game.menu()
	elif game.was_started:
		game.begin()

func _right_press(action: StringName) -> void:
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
		game.swing_sword()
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
	if absf(foot.x)>52. or absf(foot.z)>52.: return false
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
