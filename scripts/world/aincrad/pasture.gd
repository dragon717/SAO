extends Node3D
## Clumps are real meshes. A persistent integer cell, the baked height texture and
## the player's feet drive their placement and response in the vertex shader.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
var grass:Array[ShaderMaterial]=[]
var soil:ImageTexture
var low:=false
var weather:ShaderMaterial
var rng:=RandomNumberGenerator.new()

func create(mobile:bool) -> void:
	name="LivingPasture"
	visible=false
	low=mobile
	rng.seed=231
	soil=ImageTexture.create_from_image(Geo.RASTER)
	add_layer(68 if low else 110,.251 if low else .217,.0,6 if low else 10,false)
	add_layer(76 if low else 121,.857 if low else .727,7.36 if low else 10.6,4 if low else 6,true)
	add_layer(71 if low else 121,1.93 if low else 1.763,30.4 if low else 41.7,4 if low else 6,true)

func add_layer(count:int,step:float,begin:float,density:int,simple:bool) -> void:
	var surface:=ShaderMaterial.new()
	surface.shader=preload("res://shaders/aincrad_grass.gdshader")
	surface.set_shader_parameter("contours",soil)
	surface.set_shader_parameter("spacing",step)
	surface.set_shader_parameter("start_range",begin)
	surface.set_shader_parameter("end_range",count*.5*step)
	grass.append(surface)
	var mesh:=MultiMesh.new()
	mesh.transform_format=MultiMesh.TRANSFORM_3D
	mesh.mesh=_clump(density,simple,step)
	mesh.instance_count=count*count
	for i in mesh.instance_count:
		var u:=i%count-count*.5
		var v:=floori(float(i)/count)-count*.5
		mesh.set_instance_transform(i,Transform3D(Basis.IDENTITY,Vector3(u,0.,v)))
	mesh.custom_aabb=AABB(Vector3(-5200.,-8.,-9670.),Vector3(10400.,104.,10300.))
	var panel:=MultiMeshInstance3D.new()
	panel.multimesh=mesh
	panel.material_override=surface
	panel.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	panel.ignore_occlusion_culling=true
	add_child(panel)

func _clump(total:int,simple:bool,step:float) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in total:
		var t:=TAU*.618034*i+rng.randf_range(-.07,.07)
		var across:=Vector3(cos(t),0.,sin(t))
		var forward:=Vector3(-sin(t),0.,cos(t))
		var height:=rng.randf_range(.217,.422)*(1.91 if step>1.2 else 1.)
		var base:=forward*rng.randf_range(.0,.719 if step>1.2 else .256 if simple else .104)
		var edge:=across*(.134 if step>1.2 else .064 if simple else rng.randf_range(.007,.015))
		var top:=base+Vector3.UP*height+forward*height*rng.randf_range(.17,.6)
		var mid:=base.lerp(top,.54)+Vector3.UP*.046
		var points:=[base-edge,base+edge,mid-edge*.77,mid+edge*.77,top]
		var indices:=[0,1,4] if simple else [0,1,3,0,3,2,2,3,4]
		for j in indices:
			st.set_normal(Vector3.UP)
			st.set_uv(Vector2(.5,[.0,.0,.55,.55,1.][j]))
			st.add_vertex(points[j])
	st.index()
	return st.commit()

func update(game) -> void:
	var p:Vector3=game.player.position
	visible=not Geo.on_deck(p) and Vector2(p.x,p.z-534.).length()>449. and not game.keep.cabin.aboard()
	if not visible:return
	var gust:=Vector4.ZERO
	if not weather:
		for mat in game.land.animated:
			if mat.shader==preload("res://shaders/grass.gdshader"):
				weather=mat
				break
	if weather:
		var wind:Variant=weather.get_shader_parameter("gust")
		if wind is Vector4:gust=wind
	for mat in grass:
		mat.set_shader_parameter("world_time",game.land.weather_time)
		mat.set_shader_parameter("player",p)
		mat.set_shader_parameter("gust",gust)
