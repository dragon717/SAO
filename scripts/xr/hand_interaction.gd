extends RefCounted

var rig
var contact := {}
var approach := {}
var drag_id := ""
var drag_owner: StringName
var start := Vector3.ZERO
var moving := false
var grasped := false
var joint_pinched:=false
var hover_pixel:=Vector2(-1,-1)
var ghost: Node3D
var socket_hint: Sprite3D
var last_point:=Vector3.ZERO
var missing_time:=0.

func setup(owner) -> void:
	rig=owner
	socket_hint=Sprite3D.new()
	socket_hint.texture=rig.game.hud.MEDALLIONS
	socket_hint.hframes=3
	socket_hint.vframes=3
	socket_hint.pixel_size=.00031
	socket_hint.billboard=BaseMaterial3D.BILLBOARD_ENABLED
	socket_hint.visible=false
	rig.add_child(socket_hint)

func sample(role:XRController3D,joint:int) -> Variant:
	var side:="left" if role.tracker==&"left_hand" else "right"
	var tracker:=XRServer.get_tracker("/user/hand_tracker/"+side) as XRHandTracker
	if not tracker or not tracker.has_tracking_data: return null
	if not (tracker.get_hand_joint_flags(joint)&XRHandTracker.HAND_JOINT_FLAG_POSITION_VALID): return null
	return rig.global_transform*XRServer.get_reference_frame()*tracker.get_hand_joint_transform(joint).origin

func hand_point(role:XRController3D) -> Variant:
	if rig.platform.controller_aim() and role.get_has_tracking_data():
		var tracker:=XRServer.get_tracker(role.tracker) as XRPositionalTracker
		var pose:=tracker.get_pose(&"aim") if tracker else null
		if pose and pose.has_tracking_data: return rig.global_transform*pose.get_adjusted_transform().origin
	var tip:Variant=sample(role,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP)
	if tip!=null: return tip
	if role.get_has_tracking_data(): return role.global_position
	return null

func socket_point() -> Variant:
	var palm:Variant=sample(rig.action_hand,XRHandTracker.HAND_JOINT_PALM)
	if palm!=null: return palm
	if rig.action_hand.get_has_tracking_data(): return rig.action_hand.global_position
	return null

func _spell_icon(icon:Sprite3D,slot:int) -> void:
	var water:bool=slot==rig.game.Arts.WATER
	icon.frame=0
	icon.hframes=1 if water else 3
	icon.vframes=1 if water else 3
	icon.texture=rig.game.hud.WATER_ICON if water else rig.game.hud.MEDALLIONS
	icon.frame=0 if water else slot

func is_draggable(id:String) -> bool:
	return id.begins_with("spell") or id in ["choose_sword","choose_staff","choose_potion","choose_map"]

func press(role:XRController3D,id:String,point:Vector3,grab:=true) -> bool:
	if not is_draggable(id) or (not drag_id.is_empty() and drag_owner!=role.tracker): return false
	if drag_id==id:
		grasped=grasped or grab
		return true
	reset()
	drag_id=id
	grasped=grab
	drag_owner=role.tracker
	start=point
	last_point=point
	if id.begins_with("spell"):
		var icon:=Sprite3D.new()
		_spell_icon(icon,id.substr(5).to_int())
		icon.pixel_size=.000375
		icon.billboard=BaseMaterial3D.BILLBOARD_ENABLED
		ghost=icon
	else:
		ghost=rig.game.gear.visual(rig.game,id.trim_prefix("choose_"))
	rig.add_child(ghost)
	ghost.global_position=point
	rig.game.hud.set_focus(id)
	return true

func update_drag(point:Vector3) -> void:
	last_point=point
	if not ghost: return
	ghost.global_position=point
	if not drag_id.begins_with("spell"):
		var role:XRController3D=rig.action_hand if drag_owner==rig.action_hand.tracker else rig.support_hand
		var side:="left" if role.tracker==&"left_hand" else "right"
		var tracker:=XRServer.get_tracker("/user/hand_tracker/"+side) as XRHandTracker
		if not rig.platform.controller_aim() and tracker and tracker.get_hand_joint_flags(XRHandTracker.HAND_JOINT_PALM)&XRHandTracker.HAND_JOINT_FLAG_ORIENTATION_TRACKED:
			var palm:=tracker.get_hand_joint_transform(XRHandTracker.HAND_JOINT_PALM)
			ghost.global_basis=(rig.global_basis*XRServer.get_reference_frame().basis*palm.basis).orthonormalized()
		elif role.get_has_tracking_data(): ghost.global_basis=role.global_basis.orthonormalized()
	if grasped and point.distance_to(start)>.05: moving=true
	for node in ghost.get_children():
		if node.has_meta("orb_relief"): node.rotation.y=Time.get_ticks_msec()*.0008
	var snap:Variant=socket_point()
	if drag_id.begins_with("spell") and moving and snap!=null and point.distance_to(snap)<.14:
		ghost.global_position=snap

func release(role:XRController3D) -> bool:
	if drag_id=="" or role.tracker!=drag_owner: return false
	var id:=drag_id
	var was_moving:=moving
	var point:=last_point
	reset()
	if not was_moving:
		rig.game.hud.activate(id)
	elif id.begins_with("spell"):
		var snap:Variant=socket_point()
		if snap!=null and point.distance_to(snap)<=.14:
			rig.game.choose_spell(id.substr(5).to_int())
		else: rig.game.note("移到操作手的术式槽再松开")
	else:
		rig.game.gear.place(rig.game,id.trim_prefix("choose_"),point)
	return true

func reset() -> void:
	if is_instance_valid(ghost): ghost.queue_free()
	ghost=null
	drag_id=""
	moving=false
	grasped=false
	joint_pinched=false
	missing_time=0.

func update(dt:float,physical:bool) -> void:
	hover_pixel=Vector2(-1,-1)
	var game=rig.game
	var snap:Variant=socket_point()
	socket_hint.visible=game.mode=="palette" and snap!=null
	if socket_hint.visible:
		_spell_icon(socket_hint,game.slot)
		socket_hint.global_position=snap
		socket_hint.modulate.a=.65
	if drag_id!="" and game.mode not in ["palette","pause"]:
		reset()
	if drag_id!="":
		var role:XRController3D=rig.action_hand if drag_owner==rig.action_hand.tracker else rig.support_hand
		var point:Variant=hand_point(role)
		if point!=null:
			var thumb:Variant=sample(role,XRHandTracker.HAND_JOINT_THUMB_TIP) if not physical else null
			if thumb!=null and point.distance_to(thumb)<.027:
				joint_pinched=true
				grasped=true
			update_drag(point)
			if joint_pinched and thumb!=null and point.distance_to(thumb)>.044: release(role)
			missing_time=0.
		else:
			missing_time+=dt
			if missing_time>.20: reset()
	if game.mode not in ["palette","pause","book","techniques","confirm","tutorial","title","glass_lab"]:
		contact.clear()
		approach.clear()
		game.hud.set_rail_hand(Vector2(-1,-1))
		return
	var rail_pixel:=Vector2(-1,-1)
	for role:XRController3D in [rig.support_hand,rig.action_hand]:
		var tip:Variant=sample(role,XRHandTracker.HAND_JOINT_INDEX_FINGER_TIP)
		if tip==null:
			if rig.ui_direct and rig.ui_owner==role.tracker:
				game.hud.end_control()
				rig.ui_owner=&""
			contact.erase(role.tracker)
			approach.erase(role.tracker)
			continue
		var local:Vector3=rig.surface.to_local(tip)
		if rig.ui_direct and rig.ui_owner==role.tracker and absf(local.z)>.045:
			var thumb_pos:Variant=sample(role,XRHandTracker.HAND_JOINT_THUMB_TIP)
			if thumb_pos==null or tip.distance_to(thumb_pos)>.044:
				game.hud.end_control()
				rig.ui_owner=&""
		var uv:=Vector2(local.x/rig.surface.world_size.x+.5,.5-local.y/rig.surface.world_size.y)
		var pixel:=uv*Vector2(rig.surface.PIXELS)
		var id:String=game.hud.button_at(pixel,5.)
		var armed:bool=approach.get(role.tracker,"")==id
		if local.z>.032:approach[role.tracker]=id
		if local.z<-.045:approach.erase(role.tracker)
		if id in ["yes","item_yes","transfer_yes"] and not armed:id=""
		if not physical and drag_id=="" and local.z>=.027 and local.z<=.135:
			var thumb:Variant=sample(role,XRHandTracker.HAND_JOINT_THUMB_TIP)
			if thumb==null or tip.distance_to(thumb)>.027:
				if id!="":hover_pixel=pixel
				if role==rig.action_hand and game.mode=="pause":rail_pixel=pixel
		if local.z>=-.028 and local.z<=.018 and id!="" and not contact.has(role.tracker):
			approach.erase(role.tracker)
			contact[role.tracker]=id
			if game.hud.ui_capture!="":continue
			if game.hud.begin_control(uv*Vector2(rig.surface.PIXELS)):
				rig.ui_owner=role.tracker
				rig.ui_direct=true
			elif not is_draggable(id):
				game.hud.activate(id,pixel)
			elif drag_id=="":
				press(role,id,tip,false)
		elif absf(local.z)>.045 and contact.has(role.tracker):
			contact.erase(role.tracker)
			var thumb:Variant=sample(role,XRHandTracker.HAND_JOINT_THUMB_TIP)
			if rig.ui_direct and rig.ui_owner==role.tracker and (thumb==null or tip.distance_to(thumb)>.044):
				game.hud.end_control()
				rig.ui_owner=&""
			if drag_owner==role.tracker and thumb!=null and tip.distance_to(thumb)>.045:
				release(role)
	game.hud.set_rail_hand(rail_pixel)
