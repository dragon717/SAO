extends Node3D

const Art = preload("res://scripts/world/art.gd")
var bevel_meshes:Dictionary={}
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
	glass = Art.material(Color("#406777"),.25)
	gold = Art.material(Color("#d7ae63"),.5)
	blue = Art.material(Color("#287579"))
	if place=="room":
		_crystal_marker(Vector3(1.05,0,-1.35))
		_map_supports()
		return
	if place=="arena":
		_arena_arcades()
		_crystal_marker(Vector3(3.2,0,5.8))
		_map_supports()
		return
	var layout: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://art/world/meadow-layout.json"))
	_cottage(_position_from(layout, "cottage"),"cottage",.11)
	_cottage(_position_from(layout, "farm"),"farm",-.32)
	_arcade(_position_from(layout, "arcade"))
	_watchtower(_position_from(layout, "tower"))
	_bridge()
	_crystal_marker(Vector3(3.4,0,3.4))
	_map_supports()

func _position_from(layout: Dictionary, key: String) -> Vector3:
	var xyz: Array = layout[key]["position"]
	return Vector3(xyz[0], xyz[1], xyz[2])

func _arena_arcades() -> void:
	for gate in 6:
		var angle:=gate*TAU/6.
		var yaw:=Basis(Vector3.UP,angle)
		var base:=yaw*Vector3(0,0,-10.5)
		for side in [-1,1]:
			var post:=base+yaw*Vector3(side*2.12,0,0)
			_block(post+Vector3.UP*.22,Vector3(1.22,.44,1.14),stone[1],"arena",yaw)
			var layers:=3 if gate==2 and side==1 else 6
			for layer in layers:
				_block(post+Vector3.UP*(.73+layer*.57),Vector3(.76,.57,.82),stone[(gate+layer)%5],"arena",yaw)
			if layers<6: continue
			_block(post+Vector3.UP*4.04,Vector3(1.06,.37,1.03),stone[2],"arena",yaw)
			# Each arc rises toward a pointed keystone; two bays are broken open.
			var count:=3 if gate in [1,2] else 9
			for i in count:
				var t0:=i/9.
				var t1:=(i+1.)/9.
				var a:=Vector3(side*2.12*cos(t0*PI*.5),4.18+2.25*sin(t0*1.1)/sin(1.1),0)
				var b:=Vector3(side*2.12*cos(t1*PI*.5),4.18+2.25*sin(t1*1.1)/sin(1.1),0)
				var roll:=atan2((b-a).y,(b-a).x)
				_block(base+yaw*((a+b)*.5),Vector3(a.distance_to(b)+.025,.42,.72),stone[(i+gate)%5],"arena",yaw*Basis(Vector3.BACK,roll))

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

func _cottage(origin: Vector3, group: String, yaw: float) -> void:
	var yrot := Basis(Vector3.UP,yaw)
	var put := func(p: Vector3, s: Vector3, m: Material, roll := 0.0):
		return _block(origin+yrot*p,s,m,group,yrot*Basis(Vector3.BACK,roll))
	# Narrow panels leave an actual doorway in the front and two glazed windows.
	for z in [-1.8,1.8]:
		for j in 3:
			for i in 5:
				var x := (i-2)*.81
				if z>0 and i==2 and j<2:
					continue
				var is_window: bool = z>0 and (i==0 or i==4) and j==1
				put.call(Vector3(x,.45+j*.84,z),Vector3(.8,.83,.19),glass if is_window else plaster)
		for x in [-2.03,-1.18,-.44,.44,1.18,2.03]:
			put.call(Vector3(x,1.33,z+signf(z)*.105),Vector3(.13,2.62,.17),wood)
		for h in [.2,1.76,2.59]:
			put.call(Vector3(0,h,z+signf(z)*.12),Vector3(4.18,.14,.16),wood)
		for side in [-1,1]:
			put.call(Vector3(side,.96,z+signf(z)*.14),Vector3(.10,1.55,.09),trim,side*.50)
			put.call(Vector3(side*.71,3.06,z),Vector3(1.4,.69,.17),plaster)
			put.call(Vector3(side*.96,3.22,z+.02),Vector3(.13,2.30,.17),wood,side*.98)
		put.call(Vector3(0,3.38,z),Vector3(.13,1.55,.19),wood)
	for x in [-2.04,2.04]:
		for k in 3:
			put.call(Vector3(x,1.32,(k-1)*1.19),Vector3(.21,2.56,1.18),plaster)
		for k in 4:
			put.call(Vector3(x*1.04,1.3,(k-1.5)*1.13),Vector3(.2,2.6,.14),wood)
	for side in [-1,1]:
		for row in 4:
			for col in 4:
				var along := (row+.5)/4.0
				put.call(Vector3(side*(2.48*(1.-along)),2.66+along*1.68,(col-1.5)*1.09),Vector3(.83,.17,1.10),tile,-side*.596)
	for k in 4:
		put.call(Vector3(0,4.36,(k-1.5)*1.10),Vector3(.29,.22,1.13),trim)
	for i in 7:
		put.call(Vector3(1.24,2.59+i*.34,-.70),Vector3(.59,.34,.61),stone[i%stone.size()])
	put.call(Vector3(1.24,4.85,-.70),Vector3(.75,.15,.76),wood)

func _arcade(origin: Vector3) -> void:
	for p in 4:
		var x := p*2.90-4.35
		_block(origin+Vector3(x,.19,0),Vector3(.91,.38,1.12),stone[3],"arcade")
		for k in 5:
			_block(origin+Vector3(x,.63+.51*k,0),Vector3(.65,.50,.88),stone[(p+k)%5],"arcade")
		_block(origin+Vector3(x,2.99,0),Vector3(.94,.27,1.11),stone[2],"arcade")
	for p in 3:
		var center := origin+Vector3((p-1)*2.90,2.94,0)
		for k in 11:
			var angle := (k+.5)*PI/11
			var keystone := k==5
			var pos := center+Vector3(cos(angle)*1.45,sin(angle)*1.45,0)
			_block(pos,Vector3(.43,.43 if not keystone else .59,.84 if not keystone else 1.04),stone[(p+k)%5],"arcade",Basis(Vector3.BACK,angle-PI/2))
		for k in 3:
			_block(center+Vector3((k-1)*.94,1.86,0),Vector3(.94,.31,.91),stone[(p+2*k)%5],"arcade")

func _watchtower(origin: Vector3) -> void:
	for k in 12:
		for i in 8:
			if (i==0 or i==4) and (k in [5,6,7]):
				continue
			var a := i*TAU/8
			var s := 1.54 if k==0 or k==9 else 1.42
			_block(origin+Vector3(sin(a)*s,.26+k*.52,cos(a)*s),Vector3(1.33 if k==0 or k==9 else 1.21,.515,.42),stone[(i+k)%5],"tower",Basis(Vector3.UP,a))
	for i in 8:
		var a := i*TAU/8
		_block(origin+Vector3(sin(a)*1.48,6.45,cos(a)*1.48),Vector3(.69,.51,.53),stone[1],"tower",Basis(Vector3.UP,a))
	_block(origin+Vector3(.3,6.9,0),Vector3(.09,2.7,.09),wood,"tower")
	_block(origin+Vector3(.93,7.77,0),Vector3(1.25,.61,.055),blue,"tower")

func _bridge() -> void:
	var z := -4.8
	var x := 13.+2.8*sin(z*.13)
	for i in 13:
		var p := Vector3(x+(i-6)*.58,.1,z)
		if i==0 or i==12:
			var angle:=.35 if i==0 else -.35
			_block(p-Vector3.UP*.105,Vector3(.62,.21,2.22),trim,"bridge",Basis(Vector3.BACK,angle))
		else:
			_block(p,Vector3(.57,.21,2.22),trim,"bridge")
		if i%3==0:
			for side in [-1,1]:
				_block(p+Vector3(0,.48,side*1.07),Vector3(.16,1.12,.16),wood,"bridge")
	for side in [-1,1]:
		for i in 3:
			_block(Vector3(x+(i-1)*2.35,.98,z+side*1.07),Vector3(2.36,.1,.12),trim,"bridge")

func _crystal_marker(p: Vector3) -> void:
	for k in 3:
		var w := 1.18-.19*k
		_block(p+Vector3.UP*(.11+.21*k),Vector3(w,.21,w),stone[k],"waystone",Basis(Vector3.UP,PI/4))
	_block(p+Vector3.UP*.8,Vector3(.40,.38,.40),gold,"waystone",Basis(Vector3.UP,PI/4))
	var crystal := Art.material(Color("#65e8de"),.44,.43)
	var core := _block(p+Vector3.UP*1.48,Vector3(.32,1.02,.32),crystal,"waystone",Basis(Vector3.UP,PI/4))
	var cube := pieces[core].get_child(1) as MeshInstance3D
	cube.mesh = Art.gem_mesh(5)
	cube.scale = Vector3(.33,.71,.33)

func release(i: int, impulse: Vector3) -> void:
	if hidden.has(i):
		return
	var b := pieces[i]
	if not loose.has(i):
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
		var b := pieces[i]
		if i>=frame.count or frame.hidden.has(i):
			_hide(i)
			continue
		b.freeze=true
		b.visible=true
		b.collision_layer=2
		b.collision_mask=3
		hidden.erase(i)
		if frame.moving.has(i):
			var state: Array=frame.moving[i]
			loose[i]=true
			b.transform=state[0]
			b.linear_velocity=state[1]
			b.angular_velocity=state[2]
			b.freeze=frozen_world
		else:
			loose.erase(i)
			b.transform=homes[i]
			b.linear_velocity=Vector3.ZERO
			b.angular_velocity=Vector3.ZERO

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

func _map_supports() -> void:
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
