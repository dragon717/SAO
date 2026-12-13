extends Node3D

const Art = preload("res://scripts/world/art.gd")
var rng := RandomNumberGenerator.new()
var ephemeral: Array[Dictionary] = []
var motions: Array[Dictionary] = []
var sorcery:=preload("res://scripts/gameplay/sorcery_fx.gd").new()
var fading_fields: Array[Dictionary] = []
var gem_mesh: Mesh = Art.gem_mesh()
var chips:Array[ArrayMesh]=[]
var cache := {}

func _mat(c: Color) -> Material:
	if not cache.has(c):
		cache[c]=Art.material(c,.10,.72)
	return cache[c]

func _spark(p: Vector3, v: Vector3, c: Color, size: float, life: float) -> void:
	if ephemeral.size()>480:
		return
	var n := Art.model(self,gem_mesh,p,_mat(c))
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var s := Vector3(size,size*1.6,size)
	n.scale=s
	ephemeral.append({"node":n,"v":v,"t":0.0,"max":life,"s":s})

func shard(p:Vector3,v:Vector3,size:float,life:float,seed_:int) -> void:
	if chips.is_empty():
		var r:=RandomNumberGenerator.new()
		r.seed=3827
		for i in 5:
			var hull:=ConvexPolygonShape3D.new()
			var points:=PackedVector3Array()
			for n in 14:
				var a:=2.39996*n
				var point:=Vector3(cos(a),r.randf_range(-1.,1.),sin(a))
				points.append(point*Vector3(1.,.62,.81)*r.randf_range(.63,1.07))
			hull.points=points
			var st:=SurfaceTool.new()
			st.begin(Mesh.PRIMITIVE_TRIANGLES)
			for q in hull.get_debug_mesh().get_faces(): st.add_vertex(q)
			st.generate_normals()
			chips.append(st.commit())
	var stone:=Art.model(self,chips[seed_%chips.size()],p,_mat(Color("#42332e")))
	stone.scale=Vector3.ONE*size
	ephemeral.append({"node":stone,"v":v,"t":0.,"max":life,"s":stone.scale,"spin":Vector3(3.4+cos(seed_),2.71,4.21)})

func burst(p: Vector3, c: Color, scale_factor := 1.0) -> void:
	for i in 29:
		var dir := Vector3(rng.randf_range(-1,1),rng.randf_range(.12,1.4),rng.randf_range(-1,1)).normalized()
		_spark(p,dir*rng.randf_range(2.1,7.8)*scale_factor,c,rng.randf_range(.045,.14)*scale_factor,rng.randf_range(.29,.78))

func flame(p: Vector3) -> void:
	var v:=Vector3(rng.randf_range(-.3,.3),rng.randf_range(1.3,2.5),rng.randf_range(-.3,.3))
	sorcery.particles.grain(sorcery.particles.FLAME,p+Vector3.UP*.22,v,.58,Vector2(.16,.24),Color.WHITE)
	sorcery.particles.grain(sorcery.particles.SPARK,p+Vector3.UP*.3,v*.85,.74,Vector2(.032,.01),Color(1,.6,.15))

func pulse(pos: Vector3, c: Color, radius: float, life := .63) -> void:
	const Arts=preload("res://scripts/gameplay/arts.gd")
	var slot:=Arts.EXPLOSION
	for i in Arts.LIST.size():
		if c==Arts.tint(i): slot=i
	var n:=sorcery.seal(self,radius,slot)
	n.position=pos+Vector3.UP*.12
	motions.append({"node":n,"from":n.position,"to":n.position+Vector3.UP*.14,"t":0.,"max":life,"grow":true})

func slash_trace(center:Vector3,axis:Vector3,length_:float) -> void:
	var post:=sorcery.Forms.cut_instant(self,center-axis*length_*.5,center+axis*length_*.5)
	motions.append({"node":post,"from":center,"to":center,"t":0.,"max":13./30.,"grow":false,"cut_post":true})
	var slash:=sorcery.Forms.blade(self)
	slash.position=center
	var x:=axis.normalized()
	var camera:=get_viewport().get_camera_3d()
	var normal:=center.direction_to(camera.global_position) if camera else Vector3.BACK
	var y:=normal.cross(x).normalized()
	if y.length_squared()<.001: y=x.cross(Vector3.UP).normalized()
	slash.basis=Basis(x,y,x.cross(y)).scaled_local(Vector3(length_,maxf(.15,length_*.067),1.))
	motions.append({"node":slash,"from":center,"to":center,"t":0.,"max":1.2,"grow":false,"slash":true})

func field(kind: int, p: Vector3) -> Node3D:
	const Arts = preload("res://scripts/gameplay/arts.gd")
	var n:=Node3D.new()
	add_child(n)
	n.position=p
	n.set_meta("kind",kind)
	if kind==Arts.SINGULARITY:
		var rig:=sorcery.Forms.black_hole(n,6.3)
		var eye:=get_viewport().get_camera_3d()
		if eye:
			var offset:=rig.global_position-eye.global_position
			var horizontal:=Vector2(offset.x,offset.z)
			var tip:=clampf(.13-atan2(offset.y,horizontal.length()),-.6,0.)
			var direction:=horizontal.normalized()*sin(tip)
			rig.quaternion=Quaternion(Vector3.UP,Vector3(direction.x,cos(tip),direction.y).normalized())
		sorcery.Forms.hole_step(rig,0.,sorcery.Emission.FIELD_SCALE)
	elif kind==Arts.TORNADO:
		sorcery.Forms.tornado(n)
		sorcery.wind(n,0.,false)
	else:
		var rings:=Node3D.new()
		rings.name="Rings"
		n.add_child(rings)
		for i in sorcery.Emission.HEIGHTS.size():
			var ring:=sorcery.seal(rings,sorcery.Emission.RADII[i]*sorcery.Emission.FIELD_SCALE,Arts.EXPLOSION)
			ring.position.y=sorcery.Emission.HEIGHTS[i]*sorcery.Emission.FIELD_SCALE
			ring.set_instance_shader_parameter("sides",float(sorcery.Emission.SIDES[i]))
			ring.visible=false
		sorcery.Forms.rune_wall(n)
		var omen:=sorcery.meteor(n)
		omen.name="Omen"
		omen.visible=false
	return n

func end_field(n: Node3D, held_for := 0.) -> void:
	var heat:=sorcery.heat
	sorcery.finish_field()
	if not is_instance_valid(n): return
	var kind:int=n.get_meta("kind")
	if held_for>0 and kind in [5,6]:
		var entry:={"node":n,"kind":kind,"age":0.,"held":held_for,"heat":heat}
		if kind==5:
			entry.radius=n.get_node("Accretion").scale.x
			entry.wave=sorcery.Forms.plane(n,1.,preload("res://shaders/small_magic/shock.gdshader"),"Shock")
			entry.wave.position.y=6.3
			entry.wave.visible=false
		fading_fields.append(entry)
	else:
		n.queue_free()

func _fade_fields(dt:float) -> void:
	for i in range(fading_fields.size()-1,-1,-1):
		var event:=fading_fields[i]
		var old:float=event.age
		event.age+=dt
		var t:float=event.age
		if event.kind==5:
			var rig:=event.node.get_node("Accretion") as Node3D
			if t<.55:
				rig.scale=Vector3.ONE*event.radius*maxf(.03,(1.-t/.55)**2.2)
			else:
				rig.visible=false
				if old<.55: sorcery.particles.hole_burst(rig.global_position)
				var after:=t-.55
				event.wave.visible=true
				event.wave.scale=Vector3.ONE*(3.+62.*after)*sorcery.Emission.FIELD_SCALE
				event.wave.set_instance_shader_parameter("strength",maxf(0.,1.-after/1.1)**2)
		else:
			sorcery.Forms.dismiss_wind(event.node,event.held,t,event.heat)
		if t >= (1.65 if event.kind==5 else 1.5):
			event.node.queue_free()
			fading_fields.remove_at(i)

func step(dt: float) -> void:
	_fade_fields(dt)
	var age:=sorcery.particles.clock+dt
	flame_material.set_shader_parameter("simulation_time",age)
	if firelight.visible: firelight.light_energy=fire_energy*(.96+.13*sin(age*16.74)+.062*cos(age*26.43))
	var emit:=sorcery.particles
	var p:=emit.field_center
	flame_material.set_shader_parameter("vortex",Vector4(p.x,p.z,0,emit.field_power if emit.field_kind==6 else 0.))
	flame_material.set_shader_parameter("hole",Vector4(p.x,p.y,p.z,emit.field_power if emit.field_kind==5 else 0.))
	for k in range(ephemeral.size()-1,-1,-1):
		var e:=ephemeral[k]
		e.t+=dt
		if e.t>=e.max:
			e.node.queue_free()
			ephemeral.remove_at(k)
		else:
			e.node.position+=e.v*dt
			e.v.y-=5.*dt
			if e.has("spin"):
				e.node.rotation+=e.spin*dt
				e.node.scale=e.s*(1.-smoothstep(.66,.998,e.t/e.max))
				e.v.y-=5.2*dt
			else: e.node.scale=e.s*(1.-e.t/e.max)
	for k in range(motions.size()-1,-1,-1):
		var e:=motions[k]
		e.t+=dt
		var u:=clampf(e.t/e.max,0,1)
		e.node.position=e.from.lerp(e.to,u)
		if e.grow:
			e.node.scale=Vector3.ONE*(.18+.82*u)
			e.node.rotation.y+=dt*.9
		elif e.get("cut_post",false):
			e.node.material_override.set_shader_parameter("elapsed",e.t)
		elif e.get("slash",false):
			e.node.set_instance_shader_parameter("uT",e.t)
			e.node.set_instance_shader_parameter("uFade",1.-smoothstep(.62,1.,u))
			e.node.set_instance_shader_parameter("uSurge",minf(1.,e.t/.1))
			e.node.set_instance_shader_parameter("uFlare",minf(1.,e.t/.17))
		if u>=1:
			e.node.queue_free()
			motions.remove_at(k)

func clear_transients() -> void:
	for event in fading_fields: event.node.queue_free()
	fading_fields.clear()
	for e in ephemeral:
		e.node.queue_free()
	for e in motions:
		e.node.queue_free()
	ephemeral.clear()
	motions.clear()

var flame_batch:=MultiMesh.new()
var flame_material:=ShaderMaterial.new()
var fire_energy:=0.
var firelight:=OmniLight3D.new()

func _ready() -> void:
	add_child(sorcery)
	firelight.visible=false
	firelight.light_color=Color("#ff843e")
	firelight.omni_range=5.1
	add_child(firelight)
	var quad:=QuadMesh.new()
	quad.size=Vector2(1.26,1.85)
	quad.subdivide_depth=3
	quad.subdivide_width=1
	quad.center_offset=Vector3.UP*.925
	flame_material.shader=preload("res://shaders/flame.gdshader")
	flame_batch.transform_format=MultiMesh.TRANSFORM_3D
	flame_batch.use_custom_data=true
	flame_batch.mesh=quad
	var n:=MultiMeshInstance3D.new()
	n.multimesh=flame_batch
	n.material_override=flame_material
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(n)

func show_fire(land,viewer:Vector3) -> void:
	if land.has_method("update_embers"): land.update_embers()
	flame_batch.instance_count=land.fires.size()*2
	flame_material.set_shader_parameter("simulation_time",sorcery.particles.clock)
	var i:=0
	var nearest:=INF
	firelight.visible=not land.fires.is_empty()
	for c:Vector2i in land.fires:
		var p:=Vector3(c.x-63.5,0,c.y-63.5)
		p.y=land.floor_level(p) if land.has_method("floor_level") else land.height_at(p.x,p.z)
		var fuel:=smoothstep(.0,1.56,float(land.fires[c]))
		var crowd:=0.
		for d:Vector2i in [Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN]:
			if land.fires.has(c+d): crowd+=.25
		var damp:=clampf(float(land.moisture.get(c,0.))/7.,0.,1.)
		var heat:=fuel*(.72+.28*crowd)
		var distance:=viewer.distance_squared_to(p)
		if distance<nearest:
			nearest=distance
			firelight.position=p+Vector3.UP*.62
			fire_energy=heat*2.48
			firelight.light_energy=fire_energy
		for branch in 2:
			var seed_:=fposmod(sin(c.x*12.644+c.y*1.37+branch*3.91)*1309.231,1.)
			var q:=p+Vector3(.24 if branch else -.19,.006,.41*seed_-.21)
			var size:=Vector3(.78+.348*seed_,.77+.19*crowd+.29*seed_,1.)
			flame_batch.set_instance_transform(i,Transform3D(Basis.from_scale(size),q))
			flame_batch.set_instance_custom_data(i,Color(heat,damp,crowd,seed_))
			i+=1
