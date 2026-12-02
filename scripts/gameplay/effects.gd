extends Node3D

const Art = preload("res://scripts/world/art.gd")
var rng := RandomNumberGenerator.new()
var ephemeral: Array[Dictionary] = []
var motions: Array[Dictionary] = []
var active_fields: Array[Node3D] = []
var gem_mesh: Mesh = Art.gem_mesh()
var cache := {}

func _mat(c: Color) -> Material:
	if not cache.has(c):
		cache[c]=Art.material(c,.10,.72)
	return cache[c]

func spark(p: Vector3, v: Vector3, c: Color, size: float, life: float, gravity := 3.0) -> void:
	if ephemeral.size()>480:
		return
	var n := Art.model(self,gem_mesh,p,_mat(c))
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var s := Vector3(size,size*1.6,size)
	n.scale=s
	ephemeral.append({"node":n,"v":v,"t":0.0,"max":life,"s":s,"g":gravity})

func burst(p: Vector3, c: Color, scale_factor := 1.0) -> void:
	for i in 29:
		var dir := Vector3(rng.randf_range(-1,1),rng.randf_range(.12,1.4),rng.randf_range(-1,1)).normalized()
		spark(p,dir*rng.randf_range(2.1,7.8)*scale_factor,c,rng.randf_range(.045,.14)*scale_factor,rng.randf_range(.29,.78),5.)

func flame(p: Vector3, large := false) -> void:
	var c:=Color("#ff9d35") if rng.randf()>.4 else Color("#ffde70")
	var v:=Vector3(rng.randf_range(-.3,.3),rng.randf_range(1.3,2.5),rng.randf_range(-.3,.3))
	spark(p+Vector3.UP*.22,v,c, .38 if large else .18,.58,-.75)

func lines(parent: Node3D, segments: PackedVector3Array, c: Color) -> MeshInstance3D:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in range(0,segments.size(),2):
		var a:=segments[i]
		var b:=segments[i+1]
		var width:=maxf(.024,maxf(a.length(),b.length())*.008)
		var side:=(b-a).cross(Vector3.UP).normalized()*width
		var vertical:=(b-a).normalized().cross(side)
		for perpendicular:Vector3 in [side,vertical]:
			for v in [a-perpendicular,b-perpendicular,b+perpendicular,a-perpendicular,b+perpendicular,a+perpendicular]:
				st.set_normal(Vector3.UP)
				st.add_vertex(v)
	var mat:=Art.material(c,.1,.45)
	mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.cull_mode=BaseMaterial3D.CULL_DISABLED
	return Art.model(parent,st.commit(),Vector3.ZERO,mat)

func sigil(radius: float, c: Color, elaborate := true) -> Node3D:
	var root := Node3D.new()
	add_child(root)
	var segs := PackedVector3Array()
	var circle := func(r: float, n: int, start := 0.):
		for i in n:
			for k in [i,i+1]:
				var a: float = start+TAU*k/n
				segs.append(Vector3(cos(a)*r,0,sin(a)*r))
	circle.call(radius,112)
	circle.call(radius*.95,112)
	circle.call(radius*.74,80)
	if elaborate:
		circle.call(radius*.72,6)
		circle.call(radius*.72,6,PI/6)
		circle.call(radius*.38,6)
		for i in 24:
			var a:=TAU*i/24
			var d:=Vector3(cos(a),0,sin(a))
			var t:=Vector3(-d.z,0,d.x)
			var p:=d*radius*.84
			var s:=radius*.037
			segs.append_array(PackedVector3Array([p-d*s,p+t*s,p+t*s,p+d*s,p+d*s,p-t*s,p-t*s,p-d*s]))
	lines(root,segs,c)
	return root

func pulse(pos: Vector3, c: Color, radius: float, life := .63) -> void:
	var n:=sigil(radius,c)
	n.position=pos+Vector3.UP*.12
	motions.append({"node":n,"from":n.position,"to":n.position+Vector3.UP*.14,"t":0.,"max":life,"grow":true})

func bolt(start: Vector3, end: Vector3, c: Color, size: float, duration: float) -> void:
	var n:=Art.model(self,gem_mesh,start,_mat(c))
	n.scale=Vector3(size,size,size*1.55)
	motions.append({"node":n,"from":start,"to":end,"t":0.,"max":duration,"grow":false,"c":c})

func field(kind: int, p: Vector3, color: Color) -> Node3D:
	const Arts = preload("res://scripts/gameplay/arts.gd")
	var n:=Node3D.new()
	add_child(n)
	n.position=p
	active_fields.append(n)
	if kind==Arts.SINGULARITY:
		var dark:=Art.material(Color("#0b081b"))
		dark.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
		var sphere:=SphereMesh.new()
		sphere.radius=1.35
		sphere.height=2.70
		Art.model(n,sphere,Vector3.UP*6.3,dark)
		var halo:=TorusMesh.new()
		halo.inner_radius=1.51
		halo.outer_radius=1.91
		Art.model(n,halo,Vector3.UP*6.3,_mat(color)).rotation.z=-.26
		for k in 3:
			var ring:=sigil(2.7+k*1.04,color,k==2)
			ring.reparent(n,false)
			ring.position.y=6.3
			ring.rotation.z=(k-1)*.28
			ring.rotation.x=.21
	elif kind==Arts.TORNADO:
		var mist:=ShaderMaterial.new()
		mist.shader=preload("res://shaders/vortex.gdshader")
		Art.spindle(n,Vector3.UP*3.85,3.12,.22,7.7,mist,38).cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		var segs:=PackedVector3Array()
		for strand in 9:
			for i in 68:
				for k in [i,i+1]:
					var v: float=k/68.
					var a:=v*TAU*2.5+TAU*strand/9
					var r:=.23+v*2.8
					segs.append(Vector3(cos(a)*r,7.7*v,sin(a)*r))
		lines(n,segs,color)
	else:
		for k in 3:
			var ring:=sigil(3.3+k*1.1,color,k!=1)
			ring.reparent(n,false)
			ring.position.y=.08+k*2.8
	return n

func end_field(n: Node3D) -> void:
	if is_instance_valid(n):
		active_fields.erase(n)
		n.queue_free()

func step(dt: float) -> void:
	flame_time+=dt
	flame_material.set_shader_parameter("simulation_time",flame_time)
	for k in range(ephemeral.size()-1,-1,-1):
		var e:=ephemeral[k]
		e.t+=dt
		if e.t>=e.max:
			e.node.queue_free()
			ephemeral.remove_at(k)
		else:
			e.node.position+=e.v*dt
			e.v.y-=e.g*dt
			e.node.scale=e.s*(1.-e.t/e.max)
	for k in range(motions.size()-1,-1,-1):
		var e:=motions[k]
		e.t+=dt
		var u:=clampf(e.t/e.max,0,1)
		e.node.position=e.from.lerp(e.to,u)
		if e.grow:
			e.node.scale=Vector3.ONE*(.18+.82*u)
			e.node.rotation.y+=dt*.9
		elif rng.randf()<.6:
			spark(e.node.position,Vector3.UP*.2,e.c,.085,.28)
		if u>=1:
			e.node.queue_free()
			motions.remove_at(k)
	for n in active_fields:
		n.rotate_y(dt*1.7)

func clear_transients() -> void:
	for e in ephemeral:
		e.node.queue_free()
	for e in motions:
		e.node.queue_free()
	ephemeral.clear()
	motions.clear()

var flame_batch:=MultiMesh.new()
var flame_material:=ShaderMaterial.new()
var flame_time:=0.

func _ready() -> void:
	var quad:=QuadMesh.new()
	quad.size=Vector2(1.8,1.85)
	quad.center_offset=Vector3.UP*.925
	flame_material.shader=preload("res://shaders/flame.gdshader")
	flame_batch.transform_format=MultiMesh.TRANSFORM_3D
	flame_batch.mesh=quad
	var n:=MultiMeshInstance3D.new()
	n.multimesh=flame_batch
	n.material_override=flame_material
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(n)

func show_fire(land) -> void:
	flame_batch.instance_count=land.fires.size()
	var i:=0
	for c:Vector2i in land.fires:
		var p:=Vector3(c.x-63.5,0,c.y-63.5)
		p.y=land.height_at(p.x,p.z)
		var s:=minf(1.,float(land.fires[c])*.82)
		flame_batch.set_instance_transform(i,Transform3D(Basis.from_scale(Vector3(.95,maxf(.05,s),1.)),p))
		i+=1
