extends RefCounted
## A presentation-only adapter. Sampling uses mesh-local positions, never
## camera pixels. GPU cost is bounded by proximity and the number of coatings.
const MODES:=["mesh","neural","splats","hybrid","surfels"]
const POINTS:=[256,128,144,140]
var mode:=0
var painting:=0
var parts:Array=[]
var layers:Dictionary={}
var applied:Array[Vector4]=[]
var cores:Array[MeshInstance3D]=[]
var source_meshes:Array=[]
var options:Array[ShaderMaterial]=[]
var points:=0
var fur:={}
var fur_materials:={}


func setup(game,life,choice:String) -> void:
	options.append_array(game.player.avatar.rig.look_materials)
	if game.place=="meadow":
		options.append(game.flight.flame)
		options.append(game.flight.motes)
		options.append(game.flight.swift.plumage)
		options.append(game.land.shoal.material_override)
	if game.place=="arena": options.append_array(game.land.keeper.look_materials)
	for mat in game.ruins.stone+[game.ruins.wood,game.ruins.trim,game.ruins.plaster,game.ruins.tile]:
		mat.set_shader_parameter("surface_map",game.land.texture)
		options.append(mat)
	var core:=preload("res://scripts/world/art.gd").gem_mesh(6)
	var gold:=preload("res://scripts/world/art.gd").material(Color("#7ad2ed"),.38,.44)
	for i in life.actors.size():
		var actor:Node3D=life.actors[i]
		var meshes:=actor.find_children("*","MeshInstance3D",true,false)
		parts.append(meshes)
		var attached:MeshInstance3D
		if game.place=="meadow" and i<4:
			attached=actor.find_child(["Breath","Cloak","Jacket","Dress"][i],true,false)
		if i==life.hostile:
			attached=actor.get_child(0)
			# Keep the authored per-part pigment, including the trial marker.
			var colors:={}
			for mesh:MeshInstance3D in meshes:
				var stock:=mesh.material_override as StandardMaterial3D
				if not stock or stock.emission_enabled: continue
				if not colors.has(stock):
					var mat:=ShaderMaterial.new()
					mat.shader=preload("res://shaders/guests.gdshader")
					mat.set_shader_parameter("base_color",stock.albedo_color)
					colors[stock]=mat
				mesh.material_override=colors[stock]
		for mesh:MeshInstance3D in meshes:
			var mat:=mesh.material_override as ShaderMaterial
			if not mat or mat.shader!=preload("res://shaders/guests.gdshader"): continue
			if mat not in options: options.append(mat)
			if i==life.hostile:
				mesh.set_instance_shader_parameter("coat_kind",2)
			elif mesh.name in ["Breath","Fuzz","Hair","Jacket"]:
				mesh.set_instance_shader_parameter("coat_kind",1)
			elif mesh.name=="Face":
				mesh.set_instance_shader_parameter("coat_kind",3)
		if life.coats.has(i):
			_grow_coat(i,attached,life.coats[i])
		source_meshes.append(attached)
		var spark:=MeshInstance3D.new()
		spark.mesh=core
		spark.material_override=gold
		spark.scale=Vector3(.073,.123,.073)
		spark.visible=false
		spark.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		game.scene_root.add_child(spark)
		cores.append(spark)
		applied.append(Vector4(-1,-1,-1,-1))
	select(choice,life)

func _grow_coat(i:int,mesh:MeshInstance3D,field) -> void:
	var asset:=preload("res://art/characters/boar-coat.scn") if field.boar else preload("res://art/characters/forest-coat.scn")
	var coat:Node3D=asset.instantiate()
	mesh.add_child(coat)
	var surface:=mesh.material_override.duplicate() as ShaderMaterial
	surface.set_shader_parameter("has_pelage",true)
	surface.set_shader_parameter("boar",field.boar)
	surface.set_shader_parameter("climate",field.texture)
	mesh.material_override=surface
	options.append(surface)
	fur[i]=coat
	fur_materials[i]=[]
	for part:MultiMeshInstance3D in coat.get_children():
		var mat:=ShaderMaterial.new()
		if part.get_index()==3:
			mat.shader=preload("res://shaders/fur_fire.gdshader")
		else:
			mat.shader=preload("res://shaders/pelage.gdshader")
			mat.set_shader_parameter("layer",part.get_index())
		mat.set_shader_parameter("climate",field.texture)
		part.material_override=mat
		if part.get_index()!=3: options.append(mat)
		fur_materials[i].append(mat)

func select(choice:String,life) -> void:
	mode=maxi(0,MODES.find(choice))
	for mat in options: mat.set_shader_parameter("use_thaw_network",mode in [1,3,4])
	for i in source_meshes.size():
		var part:MeshInstance3D=source_meshes[i]
		if mode>=2 and part and not layers.has(i):
			var count:int=POINTS[i] if i<4 and i!=life.hostile else 96
			var coating:=_sample(part,count,17391+i*71)
			if life.coats.has(i):
				coating.material_override.set_shader_parameter("climate",life.coats[i].texture)
				coating.material_override.set_shader_parameter("coated",true)
			points+=count
			layers[i]=coating
		if layers.has(i):
			layers[i].material_override.set_shader_parameter("surface_disk",mode==4)
			layers[i].material_override.set_shader_parameter("use_thaw_network",mode in [1,3,4])
		applied[i]=Vector4(-1,-1,-1,-1)
	sync(life)

func register_body(mat:ShaderMaterial) -> void:
	if mat in options:return
	options.append(mat)
	mat.set_shader_parameter("use_thaw_network",mode in [1,3,4])
	mat.set_shader_parameter("paint_style",painting)

func style(index:int) -> void:
	painting=index
	for mat in options: mat.set_shader_parameter("paint_style",index)

func sync(life) -> void:
	for i:int in fur:
		var field=life.coats[i]
		var coat:Node3D=fur[i]
		coat.get_child(2).visible=field.ice>.02
		coat.get_child(3).visible=field.heat>.10
		if not coat.is_visible_in_tree(): continue
		var lifts:PackedFloat32Array=field.lift_profile()
		for mat:ShaderMaterial in fur_materials[i]:
			mat.set_shader_parameter("clock",field.clock)
			mat.set_shader_parameter("phase",life.land.weather_time)
			mat.set_shader_parameter("lift",lifts)
			mat.set_shader_parameter("touch_uv",field.touch_uv)
	for i in applied.size():
		var state:Vector4=life.state[i]
		if applied[i]==state: continue
		applied[i]=state
		var key:=cores[i]
		key.visible=state.w<=0. and i!=life.hostile
		if key.visible: key.position=life.position_of(i)
		for part:MeshInstance3D in parts[i]:
			if i==0 and life.coats.has(0) and part!=source_meshes[0]: continue
			if part.material_override is ShaderMaterial and part.material_override.shader==preload("res://shaders/guests.gdshader"):
				part.set_instance_shader_parameter("element",state)
		if layers.has(i):
			var layer:MultiMeshInstance3D=layers[i]
			layer.visible=mode>=2 and state.w>0. and maxf(state.x,maxf(state.y,state.z))>.02
			layer.material_override.set_shader_parameter("element",state)

func _sample(part:MeshInstance3D,count:int,seed_:int) -> MultiMeshInstance3D:
	# Area-weighted sampling avoids adding more points on highly tessellated
	# details just because a triangle is smaller. Use actual face normals.
	var rng:=RandomNumberGenerator.new()
	rng.seed=seed_
	var faces:=part.mesh.get_faces()
	var cdf:=PackedFloat32Array()
	var total:=0.
	for k in range(0,faces.size(),3):
		total+=(faces[k+2]-faces[k]).cross(faces[k+1]-faces[k]).length()*.5
		cdf.append(total)
	var multi:=MultiMesh.new()
	var quad:=QuadMesh.new()
	quad.size=Vector2(2.,2.)
	multi.mesh=quad
	multi.transform_format=MultiMesh.TRANSFORM_3D
	multi.use_custom_data=true
	multi.instance_count=count
	var mean:=clampf(.24*sqrt(total/count),.009,.042)
	for i in count:
		var k:=3*mini(cdf.size()-1,cdf.bsearch(rng.randf()*total))
		var a:=faces[k]
		var b:=faces[k+1]-a
		var c:=faces[k+2]-a
		var u:=sqrt(rng.randf())
		var at:=a+u*b.lerp(c,rng.randf())
		var n:=c.cross(b).normalized()
		if n.is_zero_approx(): n=Vector3.UP
		var tangent:=n.cross(Vector3.UP if absf(n.y)<.95 else Vector3.RIGHT).normalized()
		tangent=tangent.rotated(n,rng.randf_range(-.37,.37))
		var width:=mean*rng.randf_range(.62,1.31)
		var axes:=Basis(tangent*width,n.cross(tangent)*width*.48,n*width*.23)
		multi.set_instance_transform(i,Transform3D(axes,at+n*(.0017+width*.18)))
		var uv:=preload("res://scripts/world/fur_geometry.gd").chart(at,part.name=="Pelt")
		multi.set_instance_custom_data(i,Color(rng.randf_range(.26,.77),uv.x,uv.y,1))
	var overlay:=MultiMeshInstance3D.new()
	overlay.name="LocalLight"
	overlay.multimesh=multi
	overlay.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	overlay.gi_mode=GeometryInstance3D.GI_MODE_DISABLED
	overlay.visibility_range_end=10.
	overlay.extra_cull_margin=.24
	var mat:=ShaderMaterial.new()
	mat.shader=preload("res://shaders/element_splats.gdshader")
	overlay.material_override=mat
	part.add_child(overlay)
	return overlay
