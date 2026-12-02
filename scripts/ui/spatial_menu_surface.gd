extends MeshInstance3D

# World-space display and hit testing share a single physical rectangle on every headset.
const PIXELS := Vector2i(1280,720)
const BASE_DISTANCE := 1.7
const BASE_SIZE := Vector2(1.78,1.00125)
const DISTANCES := [1.5,1.7,2.0]
var distance_m := BASE_DISTANCE
var world_size := BASE_SIZE
var canvas := SubViewport.new()
var glass := MeshInstance3D.new()
var shown_mode := ""
var hand_reach:=false
var has_anchor := false
var had_tracking := false
var previous_head_local:=Vector3.ZERO

func attach(hud:Control) -> void:
	canvas.size=PIXELS
	canvas.transparent_bg=true
	canvas.disable_3d=true
	canvas.render_target_update_mode=SubViewport.UPDATE_ALWAYS
	add_child(canvas)
	hud.reparent(canvas,false)
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var quad:=QuadMesh.new()
	quad.size=world_size
	mesh=quad
	var ink:=ShaderMaterial.new()
	ink.shader=preload("res://shaders/spatial_ui_ink.gdshader")
	ink.render_priority=100
	ink.set_shader_parameter("ui_texture",canvas.get_texture())
	material_override=ink
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	gi_mode=GeometryInstance3D.GI_MODE_DISABLED
	glass.mesh=quad
	glass.visible=false
	glass.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	glass.gi_mode=GeometryInstance3D.GI_MODE_DISABLED
	add_child(glass)
	hud.glass.attach_spatial(glass)

func place(head_pose:Transform3D) -> void:
	var forward:=-head_pose.basis.z.normalized()
	var up:=Vector3.UP
	if absf(forward.dot(up))>.98: up=head_pose.basis.y
	global_transform=Transform3D(Basis.looking_at(forward,up),head_pose.origin+forward*distance_m)
	has_anchor=true

func hand_anchor(head_pose:Transform3D,point:Vector3) -> void:
	var local:=head_pose.affine_inverse()*point
	local.x=clampf(local.x,-.21,.21)
	local.y=clampf(local.y,-.30,.08)
	local.z=clampf(local.z-.045,-.62,-.38)
	var center:=head_pose*local
	global_transform=Transform3D(Basis.looking_at(head_pose.origin.direction_to(center),Vector3.UP),center)
	world_size=BASE_SIZE*(head_pose.origin.distance_to(center)/BASE_DISTANCE)*1.32
	(mesh as QuadMesh).size=world_size
	hand_reach=true
	has_anchor=true

func update_anchor(head_pose:Transform3D, mode:String, tracking:bool, dt:=1./60.) -> void:
	# The HUD follows the eyes. An opened menu stays in the room across tabs and dialogs.
	if mode in ["title","loading","play"] and hand_reach:
		hand_reach=false
		world_size=BASE_SIZE*(distance_m/BASE_DISTANCE)
		(mesh as QuadMesh).size=world_size
	var head_local:=get_parent_node_3d().to_local(head_pose.origin)
	var follow:=mode in ["title","loading","play"]
	if not has_anchor or (tracking and not had_tracking) or (shown_mode=="play" and not hand_reach):
		place(head_pose)
	elif follow:
		var prior:=global_transform
		place(head_pose)
		if mode!="play" and prior.origin.distance_to(global_position)<1.5:
			global_transform=prior.interpolate_with(global_transform,1.-exp(-12.*dt))
	else:
		position+=head_local-previous_head_local
	previous_head_local=head_local
	had_tracking=tracking
	shown_mode=mode

func next_distance(head_pose:Transform3D) -> void:
	hand_reach=false
	distance_m=DISTANCES[(DISTANCES.find(distance_m)+1)%DISTANCES.size()]
	world_size=BASE_SIZE*(distance_m/BASE_DISTANCE)
	(mesh as QuadMesh).size=world_size
	place(head_pose)

func world_at_pixel(pixel:Vector2) -> Vector3:
	var uv:=pixel/Vector2(PIXELS)-Vector2(.5,.5)
	return to_global(Vector3(uv.x*world_size.x,-uv.y*world_size.y,0))

func pixel_at(ray:Transform3D, clip:=true) -> Vector2:
	var local:=global_transform.affine_inverse()*ray
	var direction:=-local.basis.z
	if direction.z>=-.0001: return Vector2(-1,-1)
	var travel:=-local.origin.z/direction.z
	if travel<0.: return Vector2(-1,-1)
	var point:=local.origin+direction*travel
	var uv:=Vector2(point.x/world_size.x+.5,.5-point.y/world_size.y)
	if clip and not Rect2(Vector2.ZERO,Vector2.ONE).has_point(uv): return Vector2(-1,-1)
	return uv*Vector2(PIXELS)
