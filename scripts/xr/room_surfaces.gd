extends Node3D

var folder := ""
var token := ""
var revision := ""
var last_status := ""
var previous := {}
var openxr_planes := {}
var elapsed := .3
var xr: XROrigin3D
var game
var material := ShaderMaterial.new()

func start(owner_game, rig:XROrigin3D) -> void:
	game=owner_game
	xr=rig
	material.shader=preload("res://shaders/contact_shadow.gdshader")
	if xr.platform.interface.get_name()==&"OpenXR":
		XRServer.tracker_added.connect(_tracker_added)
		XRServer.tracker_removed.connect(_tracker_removed)
		for name_ in XRServer.get_trackers(XRServer.TRACKER_ANY):
			_tracker_added(name_,0)
	if OS.has_feature("visionos"):
		folder=OS.get_environment("TMPDIR").path_join("sao-room")
		DirAccess.make_dir_recursive_absolute(folder)
		token=str(Time.get_ticks_usec())
		var request:=FileAccess.open(folder.path_join("request"),FileAccess.WRITE)
		if request: request.store_string(token)

func _process(dt:float) -> void:
	if not is_instance_valid(xr): return
	global_transform=xr.global_transform
	for id in openxr_planes:
		var entry:Dictionary=openxr_planes[id]
		var pose:XRPose=entry.tracker.get_pose(&"default")
		var tracked:=pose!=null and pose.has_tracking_data
		entry.body.visible=tracked
		entry.body.collision_layer=1 if tracked else 0
		if tracked:
			entry.body.transform=pose.get_adjusted_transform()*entry.tracker.get_mesh_offset()
	if not openxr_planes.is_empty(): _update_floor()
	if folder.is_empty(): return
	global_transform*=XRServer.get_reference_frame()
	elapsed+=dt
	if elapsed<.25: return
	elapsed=0
	var status_file:=folder.path_join("status")
	if FileAccess.file_exists(status_file):
		var state:=FileAccess.get_file_as_string(status_file)
		if state!=last_status and state in ["denied","unavailable"]:
			game.note("现实平面不可用 · 使用水平参考地面")
		last_status=state
	var marker:=folder.path_join("revision")
	if not FileAccess.file_exists(marker): return
	var stamp:=FileAccess.get_file_as_string(marker)
	if stamp==revision or not stamp.begins_with(token+"-"): return
	var payload:Variant=JSON.parse_string(FileAccess.get_file_as_string(folder.path_join("planes")))
	if payload is Dictionary:
		apply_planes(payload)
		revision=stamp

func apply_planes(planes: Dictionary) -> void:
	for id in previous.keys():
		if not planes.has(id):
			previous[id].body.queue_free()
			previous.erase(id)
	for id in planes:
		var data: Dictionary=planes[id]
		var signature:=hash(data)
		if previous.has(id) and previous[id].signature==signature: continue
		var coords: Array=data.get("vertices",[])
		var indices: Array=data.get("indices",[])
		if coords.size()%3!=0 or indices.is_empty() or indices.size()%3!=0: continue
		var vertices:=PackedVector3Array()
		for i in range(0,coords.size(),3):
			vertices.append(Vector3(coords[i],coords[i+1],coords[i+2]))
		var triangles:=PackedVector3Array()
		for j in indices:
			if int(j)<0 or int(j)>=vertices.size(): break
			triangles.append(vertices[int(j)])
		if triangles.size()!=indices.size(): continue
		if previous.has(id): previous[id].body.queue_free()
		var body:=StaticBody3D.new()
		var collider:=CollisionShape3D.new()
		var shape:=ConcavePolygonShape3D.new()
		shape.backface_collision=true
		shape.set_faces(triangles)
		collider.shape=shape
		body.add_child(collider)
		var surface:=SurfaceTool.new()
		surface.begin(Mesh.PRIMITIVE_TRIANGLES)
		for v in triangles: surface.add_vertex(v)
		surface.generate_normals()
		var receiver:=MeshInstance3D.new()
		receiver.mesh=surface.commit()
		receiver.material_override=material
		receiver.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		body.add_child(receiver)
		add_child(body)
		previous[id]={"body":body,"signature":signature,"horizontal":data.get("floor",false)}
	_update_floor()

func _tracker_added(id:StringName,_type:int) -> void:
	var tracker:=XRServer.get_tracker(id)
	if not tracker or not tracker.is_class("OpenXRPlaneTracker") or openxr_planes.has(id): return
	var body:=StaticBody3D.new()
	var mesh:=MeshInstance3D.new()
	mesh.material_override=material
	mesh.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var collision:=CollisionShape3D.new()
	body.add_child(mesh)
	body.add_child(collision)
	add_child(body)
	openxr_planes[id]={"tracker":tracker,"body":body,"mesh":mesh,"collision":collision}
	tracker.connect("mesh_changed",_update_tracker_mesh.bind(id))
	_update_tracker_mesh(id)

func _update_tracker_mesh(id:StringName) -> void:
	if not openxr_planes.has(id): return
	var entry:Dictionary=openxr_planes[id]
	var mesh:Mesh=entry.tracker.get_mesh()
	entry.mesh.mesh=mesh
	var collision:ConcavePolygonShape3D=mesh.create_trimesh_shape() if mesh else null
	if collision: collision.backface_collision=true
	entry.collision.shape=collision

func _tracker_removed(id:StringName,_type:int) -> void:
	if openxr_planes.has(id):
		openxr_planes[id].body.queue_free()
		openxr_planes.erase(id)
		_update_floor()

func _update_floor() -> void:
	if not game or game.place!="room": return
	var mapped_floor:=previous.values().any(func(v):return v.horizontal)
	for entry:Dictionary in openxr_planes.values():
		if entry.body.visible and entry.mesh.mesh and entry.tracker.get_plane_label()==2:
			mapped_floor=true
			break
	game.land.fallback_floor.collision_layer=0 if mapped_floor else 1
	game.land.receiver.visible=not mapped_floor

func stop() -> void:
	if not folder.is_empty():
		DirAccess.remove_absolute(folder.path_join("request"))
	queue_free()
