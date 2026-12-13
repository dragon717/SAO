extends Node3D

const Art = preload("res://scripts/world/art.gd")
var bevel_meshes:Dictionary={}
var foundations:Dictionary={}
var batched:Dictionary={}
var pieces: Array[RigidBody3D] = []
var homes: Array[Transform3D] = []
var dimensions: Array[Vector3] = []
var groups: Array[String] = []
var materials: Array[Material] = []
var loose: Dictionary = {}
var hidden: Dictionary = {}
var fragments: Dictionary = {}
var anchors: Dictionary = {}
var neighbors: Dictionary = {}
var supported_initially: Dictionary = {}
var support_dirty:=false
var frozen_world := false
var rng := RandomNumberGenerator.new()
var stone: Array = []
var wood: Material
var trim: Material
var plaster: Material
var tile: Material
var glass: Material
var gold: Material
var blue: Material

func _surface(color: Color, kind: int) -> ShaderMaterial:
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/building.gdshader")
	mat.set_shader_parameter("base",color)
	mat.set_shader_parameter("surface_kind",kind)
	mat.set_shader_parameter("atlas",preload("res://art/world/meadow-surfaces.png"))
	return mat

func build(place := "meadow") -> void:
	rng.seed = 819
	for c in ["#ded1aa","#cec7a7","#e2d9b7","#c7c5a8","#ded5b5"]:
		stone.append(_surface(Color(c).darkened(.14),0))
	wood = _surface(Color("#604437"),1)
	trim = _surface(Color("#9a704e"),1)
	plaster = _surface(Color("#e0caa5"),0)
	tile = _surface(Color("#ac5145"),2)
	var window:=StandardMaterial3D.new()
	window.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	window.albedo_color=Color(.496,.731,.771,.277)
	window.roughness=.174
	window.metallic=.073
	glass=window
	gold = Art.material(Color("#d7ae63"),.5)
	blue = Art.material(Color("#287579"))
	var palette:={"timber":wood,"beam":trim,"plaster":plaster,"tile":tile,"glass":glass,"gold":gold,
		"blue":blue,"crystal":Art.material(Color("#65e8de"),.44,.43)}
	for i in stone.size():palette["stone-%d"%(i+1)]=stone[i]
	var assembly:Dictionary=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/assembly.json"))
	assert(assembly.version==1 and assembly.has(place))
	var offsets:={}
	if place=="meadow":
		var layout:Dictionary=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/meadow-layout.json"))
		for key in layout:offsets[key]=_vector(layout[key].position,0)
	# Blender owns each beam and opening. A GM move is a separate group
	# translation, applied before collision, batching and the support graph.
	for row:Array in assembly[place]:
		var family:String=row[0]
		var finish:String=row[1]
		var center:=_vector(row,2)+Vector3(offsets.get(family,Vector3.ZERO))
		var axes:=Basis(_vector(row,5),_vector(row,8),_vector(row,11))
		if family in ["cottage","farm"] and not foundations.has(family):
			var origin:Vector3=offsets[family]
			foundations[family]=Vector4(origin.x,origin.z,axes.x.x,axes.x.z)
		var i:=_block(center,_vector(row,14),palette[finish],family,axes)
		if finish=="crystal":
			var core:=pieces[i].get_child(1) as MeshInstance3D
			core.mesh=Art.gem_mesh(5)
			core.scale=_vector(row,17)
	_map_supports()

static func _vector(values:Array,start:int) -> Vector3:
	return Vector3(values[start],values[start+1],values[start+2])

func _masonry_mesh(size:Vector3) -> ArrayMesh:
	if bevel_meshes.has(size): return bevel_meshes[size]
	var ext:=size*.5
	var bevel:=minf(.032,minf(ext.x,minf(ext.y,ext.z))*.14)
	var inner:=ext-Vector3.ONE*bevel
	var mesh:=SurfaceTool.new()
	mesh.begin(Mesh.PRIMITIVE_TRIANGLES)
	var normals: Array[Vector3]=[Vector3.RIGHT,Vector3.LEFT,Vector3.UP,Vector3.DOWN,Vector3.FORWARD,Vector3.BACK]
	for face in normals.size():
		var n:=normals[face]
		var u:=n.cross(Vector3.BACK if absf(n.y)>.5 else Vector3.UP)
		var v:=n.cross(u)
		var width:=absf(u.dot(ext))
		var height:=absf(v.dot(ext))
		var xs:=[-width,-width+bevel,width-bevel,width]
		var ys:=[-height,-height+bevel,height-bevel,height]
		for y in 4:
			for x in 4:
				var p:=n*absf(n.dot(ext))+u*float(xs[x])+v*float(ys[y])
				var center:=p.clamp(-inner,inner)
				var normal:=(p-center).normalized()
				var uv:=Vector2(float(xs[x])/width,float(ys[y])/height)*.5+Vector2(.5,.5)
				mesh.set_normal(normal)
				mesh.set_uv(uv)
				mesh.set_uv2((Vector2(face%3,face/3)+Vector2(.02,.02)+uv*.96)/Vector2(3,2))
				mesh.add_vertex(center+normal*bevel)
		for y in 3:
			for x in 3:
				var i:=face*16+y*4+x
				for j:int in [i,i+4,i+1,i+1,i+4,i+5]: mesh.add_index(j)
	var result:=mesh.commit()
	bevel_meshes[size]=result
	return result

func _block(pos: Vector3, size: Vector3, mat: Material, group: String, basis := Basis.IDENTITY) -> int:
	var b := RigidBody3D.new()
	b.freeze = true
	b.mass = clampf(size.x*size.y*size.z*2.3,.22,18)
	b.collision_layer = 2
	b.collision_mask = 3
	b.transform = Transform3D(basis,pos)
	var shape := BoxShape3D.new()
	shape.size = size
	var collider := CollisionShape3D.new()
	collider.shape = shape
	b.add_child(collider)
	if mat in stone or mat in [wood,trim]:
		Art.model(b,_masonry_mesh(size),Vector3.ZERO,mat)
	else:
		var model:=Art.box(b,Vector3.ZERO,size,mat)
		(model.mesh as BoxMesh).add_uv2=true
	var i := pieces.size()
	b.set_meta("piece_index",i)
	add_child(b)
	pieces.append(b)
	homes.append(b.transform)
	dimensions.append(size)
	materials.append(mat)
	groups.append(group)
	return i

func release(i: int, impulse: Vector3) -> void:
	if hidden.has(i):
		return
	var b := pieces[i]
	if not loose.has(i):
		_set_individual(i,true)
		support_dirty=true
	loose[i] = true
	b.freeze = frozen_world
	b.sleeping = false
	if not frozen_world:
		b.apply_central_impulse(impulse*b.mass)
		b.apply_torque_impulse(Vector3(rng.randf_range(-1,1),.3,rng.randf_range(-1,1))*b.mass*.25)

func blast(center: Vector3, radius: float, speed: float, direction := Vector3.ZERO) -> int:
	var n := 0
	for i in pieces.size():
		if hidden.has(i):
			continue
		var offset := pieces[i].position-center
		if offset.length() > radius:
			continue
		var strength := 1.-.67*offset.length()/radius
		var push := direction if direction!=Vector3.ZERO else (offset.normalized()+Vector3.UP*.75).normalized()
		release(i,push*speed*strength)
		n+=1
	return n

func vortex(center: Vector3, radius: float, dt: float, spin: bool) -> void:
	for i in pieces.size():
		if hidden.has(i):
			continue
		var b := pieces[i]
		var delta := center-b.position
		if delta.length() > radius:
			continue
		if not loose.has(i):
			if spin:
				var heavy:=clampf(b.mass/10.,0.,1.)
				if materials[i] in [wood,trim]: heavy*=.42
				if delta.length()>radius*lerpf(1.,.57,heavy): continue
			release(i,Vector3.UP)
		var side := Vector3(-delta.z,0,delta.x).normalized()
		var wanted := delta.normalized()*minf(delta.length()*2.8,13.)
		if spin:
			wanted += side*11.+Vector3.UP*4.
		b.linear_velocity = b.linear_velocity.lerp(wanted,1.-exp(-dt*5.))

# Intersect each local cuboid with a true camera-defined plane. Both halves get a cap and a convex collider.
func cleave(point: Vector3, normal: Vector3, aim: Vector3, radius: float, first_ray: Vector3, last_ray: Vector3) -> int:
	var count := 0
	var affected_groups := {}
	var before := pieces.size()
	for i in before:
		if hidden.has(i) or dimensions[i].length()<.27:
			continue
		var b := pieces[i]
		if b.position.distance_to(aim)>radius:
			continue
		var d := (b.position-point).dot(normal)
		if absf(d)>dimensions[i].length()*.51:
			continue
		var bound:=dimensions[i].length()*.5
		var offset:=b.position-point
		if offset.dot(normal.cross(first_ray)) < -bound or offset.dot(last_ray.cross(normal)) < -bound:
			continue
		var local_n := b.basis.inverse()*normal
		var faces:Array=fragments[i] if fragments.has(i) else _box_faces(dimensions[i]*.5)
		var halves := _split_faces(faces,local_n,d)
		if halves.size()!=2:
			continue
		_hide(i)
		for k in 2:
			_shard(i,halves[k],normal*(-1. if k==0 else 1.))
		affected_groups[groups[i]] = true
		count+=1
	# Free the severed section only in the intersected structure and within the slash's reach.
	for i in before:
		if hidden.has(i) or not affected_groups.has(groups[i]):
			continue
		var p := pieces[i].position
		var d := (p-point).dot(normal)
		if p.distance_to(aim)<radius and d*(1. if normal.y>=0 else -1.)>0.02:
			release(i,normal*signf(d)*1.3+Vector3.UP*.8)
	return count

func _box_faces(h: Vector3) -> Array:
	var vertices := []
	for z in [-1,1]:
		for y in [-1,1]:
			for x in [-1,1]:
				vertices.append(Vector3(x*h.x,y*h.y,z*h.z))
	var faces := [[0,1,3,2],[4,6,7,5],[0,4,5,1],[2,3,7,6],[0,2,6,4],[1,5,7,3]]
	var polygons: Array=[]
	for face: Array in faces:
		var coords: Array=[]
		for index in face:
			coords.append(vertices[index])
		polygons.append(coords)
	return polygons

func _split_faces(faces: Array, n: Vector3, d: float) -> Array:
	var halves := []
	for side in [-1,1]:
		var polygons := []
		var cap: Array[Vector3] = []
		for face: Array in faces:
			var poly := []
			for k in face.size():
				var a: Vector3 = face[k]
				var b: Vector3 = face[(k+1)%face.size()]
				var da: float = (n.dot(a)+d)*side
				var db: float = (n.dot(b)+d)*side
				if da>=0:
					poly.append(a)
				if absf(da)<.00001 and cap.all(func(q): return q.distance_squared_to(a)>.0000001):
					cap.append(a)
				if (da>0 and db<0) or (da<0 and db>0):
					var v := a.lerp(b,da/(da-db))
					poly.append(v)
					if cap.all(func(q): return q.distance_squared_to(v)>.0000001):
						cap.append(v)
			if poly.size()>=3:
				polygons.append(poly)
		if cap.size()<3:
			return []
		var center := Vector3.ZERO
		for v in cap:
			center+=v
		center /= cap.size()
		var u := (cap[0]-center).normalized()
		var v_axis := n.cross(u)
		cap.sort_custom(func(a,b): return atan2((a-center).dot(v_axis),(a-center).dot(u)) < atan2((b-center).dot(v_axis),(b-center).dot(u)))
		polygons.append(cap)
		halves.append(polygons)
	return halves

func _shard(parent_index: int, polygons: Array, away: Vector3) -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var points := PackedVector3Array()
	for poly: Array in polygons:
		points.append_array(PackedVector3Array(poly))
	var center := Vector3.ZERO
	for v in points:
		center+=v
	center /= points.size()
	for poly: Array in polygons:
		for k in range(1,poly.size()-1):
			var a: Vector3=poly[0]-center
			var b: Vector3=poly[k]-center
			var c: Vector3=poly[k+1]-center
			var face := (c-a).cross(b-a)
			if face.dot(a)<0:
				var temp:=b
				b=c
				c=temp
				face=-face
			for v in [a,b,c]:
				st.set_normal(face.normalized())
				st.add_vertex(v)
	var mesh := st.commit()
	var b := RigidBody3D.new()
	b.mass = maxf(.06,pieces[parent_index].mass*.5)
	b.collision_layer = 2
	b.collision_mask = 3
	var col := CollisionShape3D.new()
	col.shape = mesh.create_convex_shape()
	b.add_child(col)
	Art.model(b,mesh,Vector3.ZERO,materials[parent_index])
	b.transform = pieces[parent_index].transform.translated_local(center)
	add_child(b)
	var i := pieces.size()
	b.set_meta("piece_index",i)
	pieces.append(b)
	homes.append(b.transform)
	dimensions.append(mesh.get_aabb().size)
	materials.append(materials[parent_index])
	groups.append(groups[parent_index])
	var local_faces: Array=[]
	for face: Array in polygons:
		var local: Array=[]
		for v:Vector3 in face:
			local.append(v-center)
		local_faces.append(local)
	fragments[i]=local_faces
	release(i,away*2.2+Vector3.UP*1.35)

func _hide(i: int) -> void:
	_set_individual(i,true)
	var b := pieces[i]
	support_dirty=true
	hidden[i]=true
	loose.erase(i)
	b.freeze=true
	b.visible=false
	b.collision_layer=0
	b.collision_mask=0

func set_stopped(value: bool) -> void:
	frozen_world=value
	for i: int in loose:
		pieces[i].freeze=value

func capture() -> Dictionary:
	var moving := {}
	for i: int in loose:
		var b := pieces[i]
		moving[i]=[b.transform,b.linear_velocity,b.angular_velocity]
	return {"moving":moving,"hidden":hidden.duplicate(),"count":pieces.size()}

func restore(frame: Dictionary) -> void:
	for i in pieces.size():
		if i>=frame.count or frame.hidden.has(i):
			if not hidden.has(i): _hide(i)
			continue
		var moving:bool=frame.moving.has(i)
		# Stationary, visible members are already at their authored poses.
		# Don't resubmit hundreds of unmoved colliders on each rewind tick.
		if not moving and not loose.has(i) and not hidden.has(i): continue
		var b := pieces[i]
		b.freeze=true
		b.visible=true
		b.collision_layer=2
		b.collision_mask=3
		hidden.erase(i)
		_set_individual(i,moving)
		if moving:
			var state: Array=frame.moving[i]
			loose[i]=true
			b.transform=state[0]
			b.linear_velocity=state[1]
			b.angular_velocity=state[2]
		else:
			loose.erase(i)
			b.transform=homes[i]
			b.linear_velocity=Vector3.ZERO
			b.angular_velocity=Vector3.ZERO
		# Reset can arrive between drawing and the next physics tick. Flush
		# the teleport before a pending body sync restores the old pose.
		b.force_update_transform()
		if moving:
			b.freeze=frozen_world

func trim_future(count: int) -> void:
	while pieces.size()>count:
		var i:=pieces.size()-1
		pieces.pop_back().queue_free()
		homes.pop_back()
		dimensions.pop_back()
		groups.pop_back()
		materials.pop_back()
		hidden.erase(i)
		loose.erase(i)
		fragments.erase(i)

# Identical stationary pieces share a draw. Their original rigid bodies keep
# collision and support indices. A broken piece leaves the batch before moving.
func _batch_masonry() -> void:
	var sets:={}
	for i in pieces.size():
		if materials[i] not in stone and materials[i] not in [wood,trim]: continue
		var model:=pieces[i].get_child(1) as MeshInstance3D
		var key:=[groups[i],model.mesh,materials[i]]
		if not sets.has(key): sets[key]=[]
		sets[key].append(i)
	for key:Array in sets:
		var ids:Array=sets[key]
		if ids.size()<3: continue
		var node:=MultiMeshInstance3D.new()
		node.material_override=key[2]
		var multi:=MultiMesh.new()
		multi.mesh=key[1]
		multi.transform_format=MultiMesh.TRANSFORM_3D
		multi.instance_count=ids.size()
		multi.visible_instance_count=ids.size()
		node.multimesh=multi
		add_child(node)
		for slot in ids.size():
			var i:int=ids[slot]
			multi.set_instance_transform(slot,homes[i])
			pieces[i].get_child(1).visible=false
			batched[i]={"multi":multi,"ids":ids,"slot":slot}

func _set_individual(i:int,individual:bool) -> void:
	if not batched.has(i): return
	var entry:Dictionary=batched[i]
	var multi:MultiMesh=entry.multi
	var n:=multi.visible_instance_count
	var old:int=entry.slot
	if individual==(old>=n): return
	var new_slot:=n-1 if individual else n
	var other:int=entry.ids[new_slot]
	entry.ids[old]=other
	entry.ids[new_slot]=i
	batched[other].slot=old
	entry.slot=new_slot
	multi.set_instance_transform(old,homes[other])
	multi.set_instance_transform(new_slot,homes[i])
	multi.visible_instance_count=n-1 if individual else n+1
	pieces[i].get_child(1).visible=individual

func _map_supports() -> void:
	_batch_masonry()
	var bounds: Array[AABB]=[]
	for i in pieces.size():
		var world_box:AABB=homes[i]*AABB(-dimensions[i]*.5,dimensions[i])
		bounds.append(world_box.grow(.095))
		neighbors[i]=[]
		if world_box.position.y<.24 or groups[i]=="bridge" and world_box.position.y<.35:
			anchors[i]=true
	for i in pieces.size():
		for j in range(i):
			if groups[i]==groups[j] and bounds[i].intersects(bounds[j]):
				neighbors[i].append(j)
				neighbors[j].append(i)
	supported_initially=_supported()

func _supported() -> Dictionary:
	var visited: Dictionary={}
	var queue: Array=[]
	for i:int in anchors:
		if not loose.has(i) and not hidden.has(i):
			queue.append(i)
			visited[i]=true
	var at:=0
	while at<queue.size():
		var i:int=queue[at]
		at+=1
		for j:int in neighbors[i]:
			if not visited.has(j) and not loose.has(j) and not hidden.has(j):
				visited[j]=true
				queue.append(j)
	return visited

func settle_supports() -> void:
	if not support_dirty: return
	var supported:=_supported()
	for i:int in supported_initially:
		if not supported.has(i) and not loose.has(i) and not hidden.has(i):
			release(i,Vector3.DOWN*.14)
	support_dirty=false

func burn_timber(fires: Dictionary) -> void:
	for i in pieces.size():
		if hidden.has(i) or loose.has(i) or materials[i] not in [wood,trim,plaster,tile]:
			continue
		var p:=pieces[i].position
		var c:=Vector2i(floori(p.x)+64,floori(p.z)+64)
		if fires.has(c) and rng.randf()<.10:
			release(i,Vector3(rng.randf_range(-1.,1.),.8,rng.randf_range(-1.,1.)))
