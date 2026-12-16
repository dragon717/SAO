extends "res://scripts/world/landscape.gd"

const RADIUS := 12.5
var island: Node3D
var keeper: Node3D

func generate() -> void:
	rng.seed=41721
	image.fill(Color.BLACK)
	texture=ImageTexture.create_from_image(image)
	island=Node3D.new()
	add_child(island)
	var floor_mesh := CylinderMesh.new()
	floor_mesh.height=.55
	floor_mesh.top_radius=RADIUS
	floor_mesh.bottom_radius=RADIUS-.2
	floor_mesh.radial_segments=96
	floor_mesh.rings=0
	floor_mesh.add_uv2=true
	var floor_material:=_field_material(preload("res://shaders/arena_stone.gdshader"))
	floor_material.set_shader_parameter("strata",preload("res://art/world/meadow-surfaces.png"))
	var floor_node:=Art.model(island,floor_mesh,Vector3.DOWN*.275,floor_material)
	floor_node.create_trimesh_collision()
	var rock:=Art.material(Color("#647287"))
	var gold:=Art.material(Color("#b7a16a"),.69)
	var stone:=Art.material(Color("#dae0d7"))
	Art.spindle(island,Vector3.DOWN*2.4,12.25,9.2,4.25,rock,48)
	for i in 24:
		var angle:=TAU*i/24.
		var edge:=Vector3(cos(angle),0,sin(angle))
		var foot:=edge*12.
		var shard:=Art.gem(island,foot*.94+Vector3.DOWN*2.8,Vector3(1.75,2.3+rng.randf()*2.9,1.8),rock,6)
		shard.rotation.y=angle
		if i%2==0:
			Art.spindle(island,foot+Vector3.UP*.14,.36,.46,.28,stone)
			Art.spindle(island,foot+Vector3.UP*.31,.30,.34,.07,gold)
	var probe:=ReflectionProbe.new()
	probe.size=Vector3(25,11,25)
	probe.position.y=3.
	probe.update_mode=ReflectionProbe.UPDATE_ONCE
	if RenderingServer.get_current_rendering_method()!="gl_compatibility": island.add_child(probe)
	else: probe.free()
	var banner:=Art.material(Color("#305776"),.22)
	for side in [-1,1]:
		var p:=Vector3(side*3.15,0,-9.85)
		Art.rod(island,p,p+Vector3.UP*5.1,.073,.054,gold)
		Art.rod(island,p+Vector3(-.62,4.65,0),p+Vector3(.62,4.65,0),.044,.044,gold)
		Art.box(island,p+Vector3(0,3.58,0),Vector3(1.08,2.09,.04),banner)
		var emblem:=Art.gem(island,p+Vector3(0,3.76,.04),Vector3(.23,.65,.028),gold,4)
		emblem.rotation.y=.15
	keeper=preload("res://scripts/gameplay/humanoid.gd").new()
	add_child(keeper)
	keeper.position=Vector3(-3.7,0,-3.2)
	keeper.rotation.y=PI-.4
	keeper.build(true)
	# A distant underside, clouds and stepped islands establish the arena's elevation.
	for i in 10:
		var angle:=TAU*i/10.+.17
		var p:=Vector3(cos(angle)*53.,-13.+rng.randf()*8.,sin(angle)*53.)
		var scale_:=rng.randf_range(3.,7.)
		Art.spindle(island,p,scale_,scale_*.55,2.1,rock,14)
		Art.spindle(island,p+Vector3.UP*1.2,scale_*.95,scale_,.38,stone,14)
	var cloud:=ShaderMaterial.new()
	cloud.shader=preload("res://shaders/cloud_sea.gdshader")
	var sea:=PlaneMesh.new()
	sea.size=Vector2(330,330)
	Art.model(island,sea,Vector3.DOWN*17.5,cloud).cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	preload("res://scripts/world/aincrad/lookout.gd").structure(island,Vector3(52.,-3.21,-118.),.542)
	_upper_island(rock,stone,gold)

func _upper_island(rock:Material,stone:Material,gold:Material) -> void:
	var upper:=Node3D.new()
	island.add_child(upper)
	upper.position=Vector3(-42,36,-78)
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var tiers:Array[Vector2]=[Vector2(48,2),Vector2(49,.3),Vector2(45,-2),Vector2(39,-4),Vector2(32,-5.6),Vector2(21,-7.2),Vector2(1,-8.6)]
	var ring_size:=72
	var vertices:=PackedVector3Array()
	for tier in tiers.size():
		for i in ring_size:
			var a:=TAU*i/ring_size
			var rough:=.065*sin(a*5.+.4)+.043*sin(a*11.)+.037*cos(a*3.)
			var radius:=tiers[tier].x*(1.+rough)
			var relief:=sin(a*13.+tier*.36)*minf(2.,tier*.45)
			vertices.append(Vector3(cos(a)*radius,tiers[tier].y+relief,sin(a)*radius*.68))
	for tier in tiers.size()-1:
		for i in ring_size:
			var j:=(i+1)%ring_size
			var a:=tier*ring_size+i
			var b:=tier*ring_size+j
			for idx in [a,b+ring_size,b,a,a+ring_size,b+ring_size]:
				st.add_vertex(vertices[idx])
	st.generate_normals()
	var cliff:=Art.model(upper,st.commit(),Vector3.ZERO,rock)
	cliff.material_override=rock.duplicate()
	cliff.material_override.cull_mode=BaseMaterial3D.CULL_DISABLED
	for i in 21:
		var edge:=vertices[(i*3+2)%ring_size]
		var bastion:=Art.spindle(upper,edge+Vector3.UP*1.45,1.05,1.34,3.2,stone,8)
		Art.spindle(bastion,Vector3.UP*1.84,1.32,1.12,.5,stone,8)
		if i%3==0:
			Art.spindle(bastion,Vector3.UP*3.64,.04,1.06,3.25,gold,8)

func set_cell(cell: Vector2i, value: Color) -> void:
	# Dry stone accepts spell marks. The meadow's river and ice colliders belong to its own scene.
	fires.erase(cell)
	if not image.get_pixelv(cell).is_equal_approx(value):
		image.set_pixelv(cell,value)
		dirty=true

func restore_snapshot(pixels: PackedByteArray, state: Dictionary) -> void:
	image=Image.create_from_data(SIZE,SIZE,false,Image.FORMAT_RGBA8,pixels)
	fires=state.duplicate()
	dirty=true
	refresh_texture()
