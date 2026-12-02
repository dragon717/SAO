extends RefCounted

var interface: XRInterface
var action_tracker: StringName=&"right_hand"
var mixed := false
var spatial_events := false
var cached_native_points:=PackedVector3Array()
var cached_native_ids:=PackedInt32Array()
var cached_native_shapes:=PackedVector3Array()

static func runtime() -> XRInterface:
	if OS.has_feature("visionos"): return XRServer.find_interface("visionOS")
	if OS.has_feature("android"): return XRServer.find_interface("OpenXR")
	return null

func initialize(candidate: XRInterface) -> bool:
	if not candidate or not (candidate.is_initialized() or candidate.initialize()): return false
	interface=candidate
	spatial_events=interface.get_name()!=&"OpenXR"
	if interface.has_method("get_available_display_refresh_rates"):
		var rates: Array=interface.call("get_available_display_refresh_rates")
		if 90. in rates: interface.call("set_display_refresh_rate",90.)
	return true

func supports_mixed() -> bool:
	if not interface: return false
	return interface.has_method("set_immersion_style") or XRInterface.XR_ENV_BLEND_MODE_ALPHA_BLEND in interface.get_supported_environment_blend_modes()

func set_mixed(enable: bool, viewport: Viewport) -> bool:
	if enable==mixed: return true
	if not supports_mixed(): return false
	if interface.has_method("set_immersion_style"):
		interface.set("immersion_style",1 if enable else 0)
	else:
		var mode:=XRInterface.XR_ENV_BLEND_MODE_ALPHA_BLEND if enable else XRInterface.XR_ENV_BLEND_MODE_OPAQUE
		if mode not in interface.get_supported_environment_blend_modes(): return false
		interface.environment_blend_mode=mode
		if interface.environment_blend_mode!=mode: return false
	viewport.transparent_bg=enable
	mixed=enable
	return true

func controller_aim() -> bool:
	var hand:=XRServer.get_tracker(action_tracker) as XRPositionalTracker
	if not spatial_events:
		return hand!=null and not str(hand.profile).contains("hand_interaction")
	var grip:=hand.get_pose(&"grip") if hand else null
	return grip!=null and grip.has_tracking_data

# A visionOS selection ray is valid for that spatial event only. Continuous focus is
# read exclusively from a live OpenXR eye-gaze action, never from the last pinch.
func live_gaze(origin:Transform3D) -> Variant:
	if not interface or spatial_events: return null
	if not interface.has_method("is_eye_gaze_interaction_supported") or not interface.call("is_eye_gaze_interaction_supported"): return null
	var eyes:=XRServer.get_tracker(&"/user/eyes_ext") as XRPositionalTracker
	if not eyes: return null
	for action:StringName in [&"eye_gaze",&"eye_gaze_pose"]:
		var pose:=eyes.get_pose(action)
		if pose and pose.has_tracking_data and pose.tracking_confidence!=XRPose.XR_TRACKING_CONFIDENCE_NONE:
			return origin*pose.get_adjusted_transform()
	return null

func request_gaze_permission() -> void:
	if not OS.has_feature("android") or not interface or not interface.has_method("is_eye_gaze_interaction_supported"): return
	if not interface.call("is_eye_gaze_interaction_supported"): return
	var permission:="com.oculus.permission.EYE_TRACKING" if OS.has_feature("meta") else "com.picovr.permission.EYE_TRACKING"
	if permission not in OS.get_granted_permissions(): OS.request_permission(permission)

# Pass only authored UI geometry to a renderer that offers Apple's system hover path.
# No gaze coordinate or hover target comes back from Compositor Services.
func submit_system_hover(origin:XROrigin3D,surface,buttons:Array,enabled:bool) -> void:
	if not interface or not interface.has_method("set_menu_hover_regions"): return
	var points:=PackedVector3Array()
	var ids:=PackedInt32Array()
	var shapes:=PackedVector3Array()
	if enabled:
		var tracking_from_world:=XRServer.get_reference_frame().affine_inverse()*origin.global_transform.affine_inverse()
		var world_scale:=maxf(.001,XRServer.world_scale)
		for button in buttons:
			if ids.size()>=32: break
			var rect:Rect2=button.rect
			var a:Vector3=tracking_from_world*surface.world_at_pixel(rect.position)/world_scale
			var b:Vector3=tracking_from_world*surface.world_at_pixel(rect.position+Vector2(rect.size.x,0))/world_scale
			var c:Vector3=tracking_from_world*surface.world_at_pixel(rect.position+Vector2(0,rect.size.y))/world_scale
			points.append_array(PackedVector3Array([a,b-a,c-a]))
			ids.append(1+int(str(button.id).hash()%2147483646))
			shapes.append(Vector3(rect.size.x,rect.size.y,button.get("radius",minf(12.,rect.size.y*.25))))
	if points!=cached_native_points or ids!=cached_native_ids or shapes!=cached_native_shapes:
		interface.call("set_menu_hover_regions",points,ids,shapes)
		cached_native_points=points
		cached_native_ids=ids
		cached_native_shapes=shapes
