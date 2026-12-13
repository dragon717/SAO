extends RefCounted
## Small Magic v2.2.1 shader geometry in the local scene's metre scale.
const Arts = preload("res://scripts/gameplay/arts.gd")
const Emission = preload("res://scripts/gameplay/spell_emission.gd")
const RUNES = preload("res://art/effects/small_magic/runes.png")
const SIDES := [3,6,4,5,8,7,9,12,2,10]
const HUES := [Vector3(2.4,.57,.07),Vector3(.83,1.89,2.4),Vector3(1.76,2.4,2.07),Vector3(.85,1.35,.4),Vector3(2.8,.6,.1),Vector3(1.5,.8,3.),Vector3(.6,1.5,1.7),Vector3(1.25,.94,.43),Vector3(2.7,2.4,1.6),Vector3(.21,1.42,2.38)]
static var shared := {}

static func material(shader: Shader, unique := false) -> ShaderMaterial:
	if not unique and shared.has(shader): return shared[shader]
	var m := ShaderMaterial.new()
	m.shader = shader
	m.set_shader_parameter("tRunes", RUNES)
	if not unique: shared[shader] = m
	return m

static func piece(parent: Node3D, mesh: Mesh, mat: Material, label: String) -> MeshInstance3D:
	var n := MeshInstance3D.new()
	n.name = label
	n.mesh = mesh
	n.material_override = mat
	n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(n)
	return n

static func plane(parent: Node3D, radius: float, shader: Shader, label: String, unique := false) -> MeshInstance3D:
	var surface := PlaneMesh.new()
	surface.size = Vector2.ONE*radius*2.
	return piece(parent,surface,material(shader,unique),label)

static func seal(parent: Node3D, radius: float, slot: int) -> MeshInstance3D:
	var mark := plane(parent,radius,preload("res://shaders/small_magic/seal.gdshader"),"Seal")
	mark.set_instance_shader_parameter("sides",float(SIDES[slot]))
	mark.set_instance_shader_parameter("hue",HUES[slot])
	return mark

static func clock_face(parent: Node3D, radius: float) -> MeshInstance3D:
	return plane(parent,radius,preload("res://shaders/small_magic/clock.gdshader"),"Clock")

static func clock_step(face: MeshInstance3D, t: float, backwards: bool) -> void:
	var sign_ := -1. if backwards else 1.
	face.set_instance_shader_parameter("uHands",.9+sign_*t*(4.8 if backwards else .18))
	face.set_instance_shader_parameter("uSpin",sign_*t*(.4 if backwards else .07))
	face.set_instance_shader_parameter("uGold",float(backwards))
	face.set_instance_shader_parameter("uRipple",t*1.6)
	face.set_instance_shader_parameter("uWritten",minf(1.,t*1.8))
	face.set_instance_shader_parameter("uReal",t)

static func beam(parent: Node3D) -> MeshInstance3D:
	var strip := PlaneMesh.new()
	strip.size=Vector2.ONE
	strip.subdivide_width=31
	var n:=piece(parent,strip,material(preload("res://shaders/small_magic/beam.gdshader"),true),"Beam")
	n.custom_aabb=AABB(Vector3(-150,-40,-150),Vector3(300,160,300))
	n.visible=false
	return n

static func pour_beam(n: MeshInstance3D, slot: int, tip: Vector3, end: Vector3, age: float) -> void:
	var span := tip.distance_to(end)
	n.visible=span>.025
	if not n.visible: return
	var mat:=n.material_override as ShaderMaterial
	var colors := [Vector3(.16,.5,1),Vector3(.75,.95,1)]
	var width:=Vector2(.02,.5)
	var lift:=0.
	var power:=1.3
	match slot:
		Arts.GROWTH:
			colors=[Vector3(.25,.85,.15),Vector3(1,.9,.4)]
			lift=7.*pow(span/15.,2)/8.
			width.y=.36
			power=1.1
		Arts.SINGULARITY:
			colors=[Vector3(.3,.12,1),Vector3(1,.8,1)]
			width=Vector2(.012,.28)
			power=1.1
		Arts.TORNADO:
			colors=[Vector3(.25,.7,.75),Vector3(.9,1,1)]
			width=Vector2(.012,.35)
			power=.4
		Arts.EXPLOSION:
			colors=[Vector3(1,.3,.05),Vector3(1,.8,.5)]
			width=Vector2(.05,.1)
			power=.6
	mat.set_shader_parameter("uA",tip)
	mat.set_shader_parameter("uB",end)
	mat.set_shader_parameter("uLift",lift)
	mat.set_shader_parameter("uWide",width)
	mat.set_shader_parameter("uLen",span)
	mat.set_shader_parameter("uNow",age)
	mat.set_shader_parameter("uCol",colors[0])
	mat.set_shader_parameter("uCol2",colors[1])
	mat.set_shader_parameter("uPower",power*minf(1.,age*10.))

static func volume(parent: Node3D, bounds: Vector3, bottom: float, shader: Shader, label: String) -> MeshInstance3D:
	var box:=BoxMesh.new()
	box.size=bounds
	# The shader marches in original local coordinates, with the origin at ground level.
	var surface:=ArrayMesh.new()
	var arrays:=box.get_mesh_arrays()
	var vertices:PackedVector3Array=arrays[Mesh.ARRAY_VERTEX]
	for i in vertices.size(): vertices[i].y+=bounds.y*.5+bottom
	arrays[Mesh.ARRAY_VERTEX]=vertices
	surface.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arrays)
	return piece(parent,surface,material(shader,true),label)

static func tornado(parent: Node3D) -> void:
	var s:=Emission.FIELD_SCALE
	var funnel:=volume(parent,Vector3(64,43,64),-5.,preload("res://shaders/small_magic/funnel.gdshader"),"WindSkin")
	funnel.scale=Vector3.ONE*s
	var cloud:=plane(parent,95.*s,preload("res://shaders/small_magic/cloud.gdshader"),"Cloud",true)
	cloud.position.y=34.5*s
	var stroke:=QuadMesh.new()
	stroke.size=Vector2(18,34)*s
	var lightning:=piece(parent,stroke,material(preload("res://shaders/small_magic/lightning.gdshader")),"Lightning")
	lightning.position.y=17.*s
	lightning.visible=false
	for i in 3:
		var h:float=[.2,.45,.72][i]
		var ring:=seal(parent,((2.1+10.9*pow(h,1.8))*1.5+2.5)*s,Arts.TORNADO)
		ring.name="Circle%d"%i
		ring.position.y=h*34.*s

static func tornado_step(parent: Node3D, t: float, heat: float) -> void:
	var down:=smoothstep(1.15,1.45,t)
	var funnel:=parent.get_node("WindSkin") as MeshInstance3D
	funnel.visible=down>.001
	var lean:=Vector2(sin(t*.73)*2.,cos(t*.55)*1.4)*down
	var mat:=funnel.material_override as ShaderMaterial
	mat.set_shader_parameter("uNow",t)
	mat.set_shader_parameter("uShape",Vector4(34.,2.1,13.,down))
	mat.set_shader_parameter("uLean",Vector4(lean.x,lean.y,heat,0))
	var cloud:=parent.get_node("Cloud") as MeshInstance3D
	cloud.position=Vector3(lean.x,34.5,lean.y)*Emission.FIELD_SCALE
	mat=cloud.material_override
	mat.set_shader_parameter("uNow",t)
	mat.set_shader_parameter("uGrown",minf(t/1.15,1.))
	mat.set_shader_parameter("uOn",smoothstep(0.,.8,t)*.85)
	mat.set_shader_parameter("uFire",heat*down)
	mat.set_shader_parameter("uFlash",maxf(0.,1.-absf(t-1.45)*7.))
	var flash_age:=t-1.45
	var flash:=1. if flash_age<.07 else (.2 if flash_age<.1 else (.9 if flash_age<.17 else maxf(0.,(.27-flash_age)*9.)))
	var bolt:=parent.get_node("Lightning") as MeshInstance3D
	bolt.visible=flash_age>=0. and flash>0.
	bolt.set_instance_shader_parameter("uSeed",3.4 if flash_age<.1 else 17.1)
	bolt.set_instance_shader_parameter("uOn",flash)
	var passed:=clampf(flash_age/.8,0,1)
	for i in 3:
		var ring:=parent.get_node("Circle%d"%i) as MeshInstance3D
		var w:=clampf(t/1.15*1.5-i*.22,0,1)
		ring.visible=passed<1. and w>0.
		ring.scale=Vector3.ONE*(1.+.7*passed)
		ring.set_instance_shader_parameter("written",w)
		ring.set_instance_shader_parameter("strength",minf(1.,w*4.)*(1.-passed)**2)
		ring.set_instance_shader_parameter("white",float(t>=1.45))
		ring.set_instance_shader_parameter("turn",t*(.9+i*.3)*(-1. if i%2 else 1.))

static func black_hole(parent: Node3D, height: float) -> Node3D:
	var rig:=Node3D.new()
	rig.name="Accretion"
	parent.add_child(rig)
	rig.position.y=height
	var quad:=QuadMesh.new()
	quad.size=Vector2.ONE*17.
	var lens:=piece(rig,quad,material(preload("res://shaders/small_magic/horizon.gdshader")),"Lensing")
	lens.material_override.render_priority=-3
	plane(rig,4.4,preload("res://shaders/small_magic/accretion.gdshader"),"Disc",true)
	var rim:=seal(rig,4.4/.69,Arts.SINGULARITY)
	rim.name="Band"
	rim.set_instance_shader_parameter("inner_cut",.69)
	return rig

static func hole_step(rig: Node3D, age: float, scale_factor: float) -> void:
	var opened:=1.-(1.-minf(1.,age/.6))**3
	var radius:=2.7*(.3+.7*(1.-exp(-age*.5)))*opened
	rig.scale=Vector3.ONE*maxf(.001,radius*scale_factor)
	var disc:=rig.get_node("Disc") as MeshInstance3D
	disc.material_override.set_shader_parameter("uAge",age)
	var rim:=rig.get_node("Band") as MeshInstance3D
	rim.set_instance_shader_parameter("written",minf(1.,age/1.3))
	rim.set_instance_shader_parameter("turn",age*.22)

static func blast_cloud(parent: Node3D, seed_value: int) -> MeshInstance3D:
	var cloud:=volume(parent,Vector3(90,120,90),-2.,preload("res://shaders/small_magic/blast.gdshader"),"BlastCloud")
	billows(cloud,seed_value)
	return cloud

static func blast_step(body: MeshInstance3D, age: float, scale_factor: float) -> void:
	var r:=2.+12.*(1.-exp(-age*3.5))+.9*age
	var h:=r*.45+3.6*maxf(age-.35,0.)**1.15
	body.scale=Vector3.ONE*scale_factor
	var shape:=Vector4(r,h,age,clampf((10.-age)/4.,0,1))
	body.material_override.set_shader_parameter("uBall",shape)
	body.get_node("Billows").material_override.set_shader_parameter("uBall",shape)

static func blade(parent: Node3D) -> MeshInstance3D:
	var quad:=QuadMesh.new()
	quad.size=Vector2.ONE
	return piece(parent,quad,material(preload("res://shaders/small_magic/cleave.gdshader")),"Cleave")

static func billows(parent: Node3D, seed_value: int) -> MultiMeshInstance3D:
	var rng:=RandomNumberGenerator.new()
	rng.seed=seed_value
	var sphere:=SphereMesh.new()
	sphere.radial_segments=14
	sphere.rings=8
	var mesh:=MultiMesh.new()
	mesh.transform_format=MultiMesh.TRANSFORM_3D
	mesh.use_colors=true
	mesh.use_custom_data=true
	mesh.mesh=sphere
	mesh.instance_count=84
	for i in 84:
		var kind:=0 if i<46 else (1 if i<60 else 2)
		var a:=rng.randf()*TAU
		var d:=Vector3(cos(a),0,sin(a))
		var b:Color
		match kind:
			0:
				var y:=rng.randf_range(-.3,1.)
				d*=sqrt(1.-y*y)
				d.y=y
				b=Color(rng.randf_range(.26,.43),.34*rng.randf(),rng.randf(),rng.randf())
			1:
				d=Vector3(rng.randf_range(-1,1),0,rng.randf_range(-1,1))
				b=Color(rng.randf_range(.15,.24),rng.randf_range(.05,.3),rng.randf(),.06+.78*(i-46)/14.)
			2:
				b=Color(rng.randf_range(.11,.21),.24*rng.randf(),rng.randf(),rng.randf())
		mesh.set_instance_transform(i,Transform3D.IDENTITY)
		mesh.set_instance_color(i,Color(d.x*.5+.5,d.y*.5+.5,d.z*.5+.5,kind*.5))
		mesh.set_instance_custom_data(i,b)
	var node:=MultiMeshInstance3D.new()
	node.name="Billows"
	node.multimesh=mesh
	node.material_override=material(preload("res://shaders/small_magic/billows.gdshader"),true)
	node.custom_aabb=AABB(Vector3(-60,-4,-60),Vector3(120,130,120))
	node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(node)
	return node

static func rune_wall(parent: Node3D) -> MeshInstance3D:
	var cylinder:=CylinderMesh.new()
	cylinder.top_radius=1.
	cylinder.bottom_radius=1.
	cylinder.height=1.
	cylinder.radial_segments=96
	cylinder.cap_top=false
	cylinder.cap_bottom=false
	return piece(parent,cylinder,material(preload("res://shaders/small_magic/wall.gdshader")),"RuneWall")

static func time_motes(parent: Node3D, feet: Vector3, ground: Callable) -> MultiMeshInstance3D:
	var mesh:=MultiMesh.new()
	mesh.transform_format=MultiMesh.TRANSFORM_3D
	mesh.use_custom_data=true
	mesh.mesh=QuadMesh.new()
	mesh.instance_count=900
	for i in 900:
		var a:=randf()*TAU
		var r:=1.2+22.*randf()**.7
		var p:=feet+Vector3(cos(a)*r,0,sin(a)*r)
		var floor_:Vector3=ground.call(p)
		p.y=floor_.y+.2+5.5*randf()**1.6
		mesh.set_instance_transform(i,Transform3D(Basis.IDENTITY,p))
		mesh.set_instance_custom_data(i,Color(randf(),0,0))
	var node:=MultiMeshInstance3D.new()
	node.top_level=true
	parent.add_child(node)
	node.global_transform=Transform3D.IDENTITY
	node.multimesh=mesh
	node.material_override=material(preload("res://shaders/small_magic/time_motes.gdshader"),true)
	node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	node.custom_aabb=AABB(feet-Vector3(25,10,25),Vector3(50,45,50))
	return node

static func dismiss_wind(parent: Node3D, age: float, t: float, heat: float) -> void:
	tornado_step(parent,age+t,heat)
	var fade:=clampf(1.-t/1.5,0,1)
	var mesh:=parent.get_node("WindSkin") as MeshInstance3D
	mesh.material_override.set_shader_parameter("uShape",Vector4(34.,2.1,13.,fade))
	mesh.material_override.set_shader_parameter("uOn",fade)
	parent.get_node("Cloud").material_override.set_shader_parameter("uOn",fade*.85)
	for i in 3: parent.get_node("Circle%d"%i).visible=false
	parent.get_node("Lightning").visible=false

static func cut_instant(parent: Node3D, a: Vector3, b: Vector3) -> MeshInstance3D:
	var overlay:=piece(parent,QuadMesh.new(),material(preload("res://shaders/small_magic/cut_instant.gdshader"),true),"CutInstant")
	overlay.position=(a+b)*.5
	overlay.custom_aabb=AABB(Vector3.ONE*-150.,Vector3.ONE*300.)
	overlay.material_override.render_priority=100
	overlay.material_override.set_shader_parameter("first",a)
	overlay.material_override.set_shader_parameter("last",b)
	return overlay
