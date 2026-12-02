extends RefCounted

var interface: XRInterface
var action_tracker: StringName=&"right_hand"
var mixed := false
var spatial_events := false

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
	if not spatial_events: return true
	var hand:=XRServer.get_tracker(action_tracker) as XRPositionalTracker
	var grip:=hand.get_pose(&"grip") if hand else null
	return grip!=null and grip.has_tracking_data
