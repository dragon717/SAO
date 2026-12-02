extends Node3D

const Art = preload("res://scripts/world/art.gd")
var rng := RandomNumberGenerator.new()
var ephemeral: Array[Dictionary] = []
var motions: Array[Dictionary] = []
var sorcery:=preload("res://scripts/gameplay/sorcery_fx.gd").new()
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

func sigil(radius:float,c:Color,elaborate:=true) -> Node3D:
	const Arts=preload("res://scripts/gameplay/arts.gd")
	var tile:=0
	if c==Arts.tint(Arts.FROST) or c==Arts.tint(Arts.TIME): tile=1
	elif c==Arts.tint(Arts.WIND) or c==Arts.tint(Arts.TORNADO) or c==Arts.tint(Arts.GROWTH): tile=2
	elif c==Arts.tint(Arts.CLEAVE) or c==Arts.tint(Arts.SINGULARITY): tile=3
	var mark:=sorcery.seal(self,radius,tile)
	if not elaborate: mark.rotation.y=PI*.25
	return mark

func pulse(pos: Vector3, c: Color, radius: float, life := .63) -> void:
	var n:=sigil(radius,c)
	n.position=pos+Vector3.UP*.12
	motions.append({"node":n,"from":n.position,"to":n.position+Vector3.UP*.14,"t":0.,"max":life,"grow":true})

func bolt(start:Vector3,end:Vector3,c:Color,size:float,duration:float,art:=-1) -> void:
	var n:Node3D
	if art>=0:
		n=preload("res://scripts/gameplay/spell_form.gd").new()
		add_child(n)
		n.build(art,sorcery)
		n.position=start
		size*=2.3
	else:
		n=Art.model(self,gem_mesh,start,_mat(c))
	n.scale=Vector3(size,size,size*1.55)
	motions.append({"node":n,"from":start,"to":end,"t":0.,"max":duration,"grow":false,"c":c,"form":art>=0})

func slash_trace(center:Vector3,axis:Vector3,length_:float) -> void:
	var form:=preload("res://scripts/gameplay/spell_form.gd").new()
	add_child(form)
	form.build(8,sorcery)
	form.position=center
	form.quaternion=Quaternion(Vector3.UP.rotated(Vector3.BACK,-.64),axis.normalized())
	form.scale=Vector3.ONE*clampf(length_*.52,.35,5.)
	motions.append({"node":form,"from":center,"to":center+Vector3.UP*.12,"t":0.,"max":.27,"grow":false,"c":Color("#be95e9"),"form":true})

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
		var skin:=Art.spindle(n,Vector3.UP*3.85,3.12,.23,7.7,mist,40)
		skin.name="WindSkin"
		skin.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		sorcery.seal(n,2.8,2).position.y=.09
		sorcery.wind(n,0.,false)
	else:
		var rings:=Node3D.new()
		rings.name="Rings"
		n.add_child(rings)
		for i in 3:
			var ring:=sorcery.seal(rings,[3.4,1.75,2.7][i],0)
			ring.position.y=[.07,2.8,5.75][i]
			ring.rotation.x=.21 if i else 0.
		var omen:=sorcery.meteor(n)
		omen.name="Omen"
		omen.visible=false
	return n

func end_field(n: Node3D) -> void:
	if is_instance_valid(n):
		sorcery.finish_field()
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
		else:
			if e.get("form",false): e.node.animate(u*4.2 if e.node.kind==2 else e.t*3.)
			if rng.randf()<.6: spark(e.node.position,Vector3.UP*.2,e.c,.085,.28)
		if u>=1:
			e.node.queue_free()
			motions.remove_at(k)
	for n in active_fields:
		if not n.has_node("Rings"): n.rotate_y(dt*1.7)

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
var firelight:=OmniLight3D.new()

func _ready() -> void:
	add_child(sorcery)
	firelight.visible=false
	firelight.light_color=Color("#ff843e")
	firelight.omni_range=5.1
	add_child(firelight)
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

func show_fire(land,viewer:Vector3) -> void:
	flame_batch.instance_count=land.fires.size()
	var i:=0
	var nearest:=INF
	firelight.visible=not land.fires.is_empty()
	for c:Vector2i in land.fires:
		var p:=Vector3(c.x-63.5,0,c.y-63.5)
		p.y=land.height_at(p.x,p.z)
		var s:=minf(1.,float(land.fires[c])*.82)*(.60+.40*absf(sin(c.x*2.424+c.y*5.37)))
		var distance:=viewer.distance_squared_to(p)
		if distance<nearest:
			nearest=distance
			firelight.position=p+Vector3.UP*.62
			firelight.light_energy=2.2*s
		flame_batch.set_instance_transform(i,Transform3D(Basis.from_scale(Vector3(.95,maxf(.05,s),1.)),p))
		i+=1
