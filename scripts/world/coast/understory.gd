extends Node3D
## A dive under the same sea. Local metres are relative to mean sea level.
const Art=preload("res://scripts/world/art.gd")
const Batch=preload("res://scripts/world/palette_batch.gd")
const Bed=preload("res://scripts/world/coast/ribbon_bed.gd")
const CENTRE:=Vector3(24.,-4.16,-26.)
const OFF=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
var kelp:=Bed.new()
var roof:=ShaderMaterial.new()
var floor_sand:=ShaderMaterial.new()
var shafts:=ShaderMaterial.new()
var schools:Array[ShaderMaterial]=[]
var far_water:MeshInstance3D
var clock:=0.
var swimming:=false
var entry:=Transform3D.IDENTITY
var view_mode:=false
var pitch:=0.
var velocity:=Vector3.ZERO
var depth:=0.
var rng:=RandomNumberGenerator.new()

func setup() -> void:
	rng.seed=2718
	position=CENTRE
	add_child(kelp)
	kelp.ocean()
	roof.shader=preload("res://shaders/coast/canopy_water.gdshader")
	floor_sand.shader=preload("res://shaders/coast/seafloor.gdshader")
	shafts.shader=preload("res://shaders/coast/shafts.gdshader")
	for m:ShaderMaterial in [roof,floor_sand,shafts]: m.set_shader_parameter("field",Bed.FIELD)
	var backdrop:=SphereMesh.new()
	backdrop.radius=31.
	backdrop.height=62.
	var wrap:=ShaderMaterial.new()
	wrap.shader=preload("res://shaders/coast/water_column.gdshader")
	far_water=Art.model(self,backdrop,Vector3.ZERO,wrap)
	far_water.cast_shadow=OFF
	var waves:=PlaneMesh.new()
	waves.size=Vector2(126.,126.)
	var surface:=Art.model(self,waves,Vector3.DOWN*.063,roof)
	surface.cast_shadow=OFF
	var floor_plane:=PlaneMesh.new()
	floor_plane.size=Vector2.ONE*78.
	Art.model(self,floor_plane,Vector3.DOWN*19.,floor_sand).cast_shadow=OFF
	var b:=Batch.new()
	for i in 418:
		var a:=2.399964*i
		var r:=rng.randf_range(1.,23.)
		var radius:=rng.randf_range(.11,2.9)
		b.oval(Vector3(r*cos(a),-19.12,r*sin(a)),Vector3(radius,radius*.63,radius*.77),
			["#335857","#54726a","#316050","#758366"][i%4],Basis(Vector3.UP,a))
	b.flush(self,false)
	var shafts_batch:=Batch.new(shafts)
	for i in 45:
		var t:=rng.randf()*TAU
		var pt:=Vector3(sin(t),0,cos(t))*rng.randf_range(1.,22.)
		shafts_batch.rod(pt+Vector3(5.89,-19.,8.17),pt,rng.randf_range(.36,2.13),"#ffffff")
	shafts_batch.flush(self,false)
	_school(false)
	_school(true)
	hide()

func _silverside() -> ArrayMesh:
	var builder:=SurfaceTool.new()
	builder.begin(Mesh.PRIMITIVE_TRIANGLES)
	var count:=0
	for ring in 10:
		var u:=ring/9.
		var w:=pow(maxf(0.,sin(u*PI)),.78)*(.82+.37*cos(PI*u))+.032
		for k in 10:
			var a:=TAU*k/10.
			var side:=Vector3(cos(a),sin(a),0.)
			var dye:=Color("#f2d291").lerp(Color("#266379"),.5+.5*sin(a)).srgb_to_linear()
			if k in [0,5]: dye=Color(1.,1.,.71)
			builder.set_color(dye)
			builder.set_normal(side)
			builder.add_vertex(side*Vector3(.054,.092,0.)*w+Vector3.BACK*(-.207+u*.342))
			if ring:
				var i:=count+k
				var j:=count+(k+1)%10
				for idx:int in [i-10,j-10,j,i-10,j,i]: builder.add_index(idx)
		count+=10
	for sign_:float in [-1.,1.]:
		for pt:Vector3 in [Vector3(0.,.013,.077),Vector3(.0,.069*sign_,.238),Vector3(.0,.0,.178),Vector3(.021*sign_,.0,-.055),Vector3(.091*sign_,-.046,.038),Vector3(.019*sign_,.0,.05)]:
			builder.set_color(Color(.91,.46,.014))
			builder.set_normal(Vector3.UP)
			builder.add_vertex(pt)
		for idx:int in [0,1,2,3,4,5]: builder.add_index(count+idx)
		count+=6
		var eye:=Vector3(.041*sign_,.021,-.126)
		for k in 7:
			for a:float in [TAU*k/7.,TAU*(k+1)/7.,-1.]:
				builder.set_color(Color(.01,.02,.01))
				builder.set_normal(Vector3.RIGHT*sign_)
				builder.add_vertex(eye+(Vector3(0.,cos(a),sin(a))*.014 if a>=0. else Vector3.ZERO))
				builder.add_index(count)
				count+=1
	return builder.commit()

func _school(snow:bool) -> void:
	var mesh:=MultiMesh.new()
	mesh.transform_format=MultiMesh.TRANSFORM_3D
	mesh.use_custom_data=true
	if snow:
		var grain:=SphereMesh.new()
		grain.radius=.011
		grain.height=.021
		grain.radial_segments=5
		grain.rings=3
		mesh.mesh=grain
	else:
		mesh.mesh=_silverside()
	mesh.instance_count=1485 if snow else 62
	for i in mesh.instance_count:
		var p:=Vector3.ZERO
		if snow: p=Vector3(rng.randf_range(-15.,15.),rng.randf_range(-18.9,-.19),rng.randf_range(-16.,16.))
		mesh.set_instance_transform(i,Transform3D(Basis.IDENTITY,p))
		var y:=.225+float(i%3)*.258+rng.randf_range(.0,.182)
		var angle:=float(i%3)*.33+rng.randf_range(.0,.247)
		mesh.set_instance_custom_data(i,Color(angle,y,rng.randf(),rng.randf()))
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/coast/swarm.gdshader")
	mat.set_shader_parameter("snow",snow)
	schools.append(mat)
	var batch:=MultiMeshInstance3D.new()
	add_child(batch)
	batch.multimesh=mesh
	batch.material_override=mat
	batch.custom_aabb=AABB(Vector3(-23.,-21.,-23.),Vector3(46.,24.,46.))
	batch.cast_shadow=OFF

func enter(game) -> void:
	entry=game.player.transform
	pitch=game.player.pitch
	view_mode=game.player.third_person
	swimming=true
	velocity=Vector3.ZERO
	game.player.position=CENTRE+Vector3(0,-10.32,1.4)
	game.player.velocity=Vector3.ZERO
	game.player.rotation.y=0.
	game.player.pitch=.49
	game.player.set_view(false)
	game.player.first_hand.hide()
	game.player.jump_requested=false
	game.player.dash=0.
	show()
	pose(game)
	game.sound.field.local(&"plunge",-18.,.66)
	game.note("身边的海草会让路" if game.xr_active() else "空格上浮    C 下潜    K 回岸")

func leave(game) -> void:
	if not swimming: return
	swimming=false
	hide()
	game.player.transform=entry
	game.player.pitch=pitch
	game.player.velocity=Vector3.ZERO
	game.player.jump_requested=false
	game.player.set_view(view_mode and not game.xr_active())
	if game.xr_active(): game.player.first_hand.hide()
	game.sound.field.reset()

func pose(game) -> void:
	var at:Vector3=game.xr.head.global_position if game.xr_active() else game.player.eye.global_position
	var night:float=game.land.evening
	far_water.global_position=at
	depth=clampf((CENTRE.y-at.y)/19.,0.,1.)
	game.environment.fog_density=.089+depth*.089
	game.environment.fog_light_color=Color("#13777e").lerp(Color("#033646"),depth)
	game.environment.ambient_light_color=Color("#8dd4d7")
	game.environment.ambient_light_energy=.44-.21*depth
	game.sun.light_color=Color("#ffffd1").lerp(Color("#ffc684"),night)
	game.sun.light_energy=1.12-.78*depth
	roof.set_shader_parameter("dusk",night)
	for m in [roof,shafts,floor_sand]: m.set_shader_parameter("clock",clock)
	for material in schools:
		material.set_shader_parameter("observer",at-CENTRE)
		material.set_shader_parameter("clock",clock)

func stroke(game,movement:Vector3,dt:float) -> void:
	velocity=velocity.lerp(movement.limit_length(1.)*3.15,1.-exp(-dt*(2.34 if movement.length()>.01 else 3.74)))
	var p:Vector3=game.player.global_position+velocity*dt-CENTRE
	var horizontal:=Vector2(p.x,p.z).limit_length(13.2)
	game.player.global_position=CENTRE+Vector3(horizontal.x,clampf(p.y,-17.8,-2.97),horizontal.y)

func advance(game,dt:float) -> void:
	clock+=dt
	var hand_points:=[]
	var input:=Vector2(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_W))-float(Input.is_physical_key_pressed(KEY_S)))
	var bob:=float(Input.is_physical_key_pressed(KEY_SPACE))-float(Input.is_physical_key_pressed(KEY_C))
	var axis:Vector3=-game.player.eye.global_basis.z
	if game.xr_active():
		if game.xr.platform.controller_aim(): input=game.xr.support_hand.get_vector2(&"primary")
		if input.length()<.17: input=Vector2.ZERO
		axis=-game.xr.head.global_basis.z
		for hand:XRController3D in [game.xr.support_hand,game.xr.action_hand]: hand_points.append(game.xr.hands.hand_point(hand))
	stroke(game,axis*input.y+game.player.facing().cross(Vector3.UP)*input.x+Vector3.UP*bob,dt)
	game.player.update_camera(dt)
	game.player.first_hand.visible=game.held and not game.xr_active()
	var viewer:Vector3=game.xr.head.global_position if game.xr_active() else game.player.eye.global_position
	kelp.step(dt,viewer,hand_points)
	pose(game)

func state() -> Dictionary:
	return {"clock":clock,"field":kelp.capture()}

func rewind(data:Dictionary) -> void:
	clock=data.get("clock",0.)
	if data.has("field"): kelp.restore(data.field)
