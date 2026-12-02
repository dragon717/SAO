extends Node3D

const Art = preload("res://scripts/world/art.gd")
const SIZE := 128
const WATER_Y := -0.17
const ASH := Color(1, 0, 0)
const FROST := Color(0, 1, 0)
const BLOOM := Color(0, 0, 1)
var image := Image.create_empty(SIZE, SIZE, false, Image.FORMAT_RGBA8)
var texture: ImageTexture
var fires: Dictionary = {}
var ice_tiles: Dictionary = {}
var dirty := false
var rng := RandomNumberGenerator.new()

static func stream_x(z: float) -> float:
	return 13.0 + 2.8 * sin(z * 0.13)

static func height_at(x: float, z: float) -> float:
	var distance := absf(x - stream_x(z))
	var bank := smoothstep(1.65, 3.05, distance)
	var upland := smoothstep(17, 43, Vector2(x, z).length())
	var hills := 1.8 + 2.0 * sin(x * 0.13) * cos(z * 0.085) + 0.9 * cos(z * 0.22)
	return lerpf(-1.15, upland * hills, bank)

static func path_distance(x: float, z: float) -> float:
	return minf(absf(x - 1.8 * sin(z * 0.14)), absf(z + 4 + 1.35 * sin(x * 0.26)))

func generate() -> void:
	image.fill(Color.BLACK)
	texture=ImageTexture.create_from_image(image)
	var scenery:Node3D=load("res://art/world/windward-scenery.scn").instantiate()
	add_child(scenery)
	rng.state=scenery.get_meta("rng_state")
	for node in scenery.find_children("*","GeometryInstance3D",true,false):
		var mat:=node.material_override as ShaderMaterial
		if mat and mat.shader in [preload("res://shaders/meadow.gdshader"),preload("res://shaders/water.gdshader"),preload("res://shaders/grass.gdshader")]:
			mat.set_shader_parameter("field",texture)

func generate_source() -> void:
	rng.seed = 717013
	image.fill(Color.BLACK)
	texture = ImageTexture.create_from_image(image)
	_ground()
	_grass()
	_scenery()
	_floating_castle()

func _field_material(shader: Shader) -> ShaderMaterial:
	var m := ShaderMaterial.new()
	m.shader = shader
	m.set_shader_parameter("field", texture)
	return m

func _ground() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for z in range(-64, 65):
		for x in range(-64, 65):
			st.set_normal(Vector3(height_at(x-0.25,z)-height_at(x+0.25,z), 0.5, height_at(x,z-0.25)-height_at(x,z+0.25)).normalized())
			st.set_uv2(Vector2(x+64,z+64)/128.)
			st.add_vertex(Vector3(x, height_at(x,z), z))
	for z in SIZE:
		for x in SIZE:
			var i := z * (SIZE + 1) + x
			for j in [i, i+1, i+129, i+1, i+130, i+129]:
				st.add_index(j)
	var mesh := st.commit()
	var terrain := Art.model(self, mesh, Vector3.ZERO, _field_material(preload("res://shaders/meadow.gdshader")))
	terrain.create_trimesh_collision()
	st = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for z in range(-64,64):
		var x0 := stream_x(z)
		var x1 := stream_x(z+1)
		for v in [Vector3(x0-3,WATER_Y,z), Vector3(x0+3,WATER_Y,z), Vector3(x1-3,WATER_Y,z+1), Vector3(x0+3,WATER_Y,z), Vector3(x1+3,WATER_Y,z+1), Vector3(x1-3,WATER_Y,z+1)]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
	Art.model(self, st.commit(), Vector3.ZERO, _field_material(preload("res://shaders/water.gdshader")))

func _grass() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 7:
		var a := i*2.399
		var side := Vector3(cos(a),0,sin(a))
		var root := side * (0.18 + 0.06 * (i % 3))
		for v in [root-side*.041,root+side*.041,root+Vector3.UP*(.61+.09*(i%4))+side*.22]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
	var blades := st.commit()
	var poses: Array = []
	var colors: Array = []
	var flower_poses: Array = []
	var flower_colors: Array = []
	var bloom_poses: Array = []
	var bloom_colors: Array = []
	var flower_palette := [Color("#6a80e8"),Color("#fff2c3"),Color("#ef6955"),Color("#c4a8ff")]
	for i in 57000:
		var x := rng.randf_range(-43,43)
		var z := rng.randf_range(-42,40)
		if absf(x-stream_x(z)) < 2.65 or path_distance(x,z) < rng.randf_range(.86,1.53):
			continue
		var y := height_at(x,z)
		var scale_y := rng.randf_range(.20,.47)
		var basis := Basis(Vector3.UP,rng.randf()*TAU).scaled(Vector3(1.0,scale_y,1.0))
		poses.append(Transform3D(basis,Vector3(x,y-.035,z)))
		colors.append(Color("#547d40").lerp(Color("#a7bf55"),rng.randf()*.87))
		if i % 4 == 0 and sin(x*.51)+cos(z*.46)>-.2:
			var flower_size := rng.randf_range(.075,.13)
			# The stem and petals share a root so the state texture also burns and freezes flowers.
			flower_poses.append(Transform3D(Basis(Vector3.UP,rng.randf()*TAU).scaled(Vector3(flower_size,.31+rng.randf()*.27,flower_size)),Vector3(x,y,z)))
			flower_colors.append(flower_palette[absi(floori(x*.14+sin(z*.22)))%4])
		if i%6==0:
			bloom_poses.append(Transform3D(Basis(Vector3.UP,rng.randf()*TAU).scaled(Vector3(.19,.58,.19)),Vector3(x,y,z)))
			bloom_colors.append(flower_palette[i%4])
	var m := _field_material(preload("res://shaders/grass.gdshader"))
	Art.instances(self,blades,poses,colors,m).cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	st = SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 5:
		var a := Vector3(cos(i*TAU/5),0,sin(i*TAU/5))
		var b := Vector3(cos((i+.5)*TAU/5),0,sin((i+.5)*TAU/5))
		var c := Vector3(cos((i+1.)*TAU/5),0,sin((i+1.)*TAU/5))
		for v in [Vector3(0,.77,0),a*.55+Vector3.UP*.80,b+Vector3.UP,Vector3(0,.77,0),b+Vector3.UP,c*.55+Vector3.UP*.80,Vector3.ZERO,Vector3(.11,.78,.11),Vector3(-.11,.78,-.11)]:
			st.set_normal(Vector3.UP)
			st.add_vertex(v)
	var flowers:=st.commit()
	var flower_mat:=_field_material(preload("res://shaders/grass.gdshader"))
	flower_mat.set_shader_parameter("petals",true)
	Art.instances(self,flowers,flower_poses,flower_colors,flower_mat).cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var grown:=flower_mat.duplicate() as ShaderMaterial
	grown.set_shader_parameter("bloom_only",true)
	Art.instances(self,flowers,bloom_poses,bloom_colors,grown).cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

func _scenery() -> void:
	var bark := Art.material(Color("#70543e"))
	var leaves: Array = []
	var leaf_colors: Array = []
	var trunks: Array = []
	var trunk_colors: Array = []
	var landmark := Vector2(-16,-8)
	var tree_positions := [Vector2(-16,-8),Vector2(14,-16),Vector2(-14,5),Vector2(18,1),Vector2(-4,-22)]
	for i in 148:
		var p := Vector2(rng.randf_range(-59,59),rng.randf_range(-56,56))
		if p.length()>25 and absf(p.x-stream_x(p.y))>3.2 and path_distance(p.x,p.y)>1.6:
			tree_positions.append(p)
	for p: Vector2 in tree_positions:
		var root := Vector3(p.x,height_at(p.x,p.y),p.y)
		var ancient := p==landmark
		var near_water := absf(p.x-stream_x(p.y))<8.
		var h := 9.2 if ancient else rng.randf_range(3.8,6.8)
		var spread := .52 if ancient else (.28 if near_water else .39)
		var bark_radius := h*(.11 if ancient else .059)
		trunks.append(Transform3D(Basis.from_scale(Vector3(bark_radius,h,bark_radius)),root+Vector3.UP*h*.5))
		trunk_colors.append(Color.WHITE)
		# Nearby trunks stop the player and the camera.
		if p.length() < 42:
			var body := StaticBody3D.new()
			body.position = root+Vector3.UP*h*.5
			var shape := CylinderShape3D.new()
			shape.height = h
			shape.radius = bark_radius*.85
			var collision := CollisionShape3D.new()
			collision.shape = shape
			body.add_child(collision)
			add_child(body)
		var limbs := 12 if ancient else 7
		var rotation_offset := rng.randf()*TAU
		for k in limbs:
			var angle := rotation_offset+k*2.399+rng.randf_range(-.21,.21)
			var tier := float(k)/(limbs-1)
			var outward := Vector3(cos(angle),0,sin(angle))
			var base := root+Vector3.UP*h*lerpf(.36,.85,tier)
			var crown := base+outward*h*spread*(1.-tier*.65)+Vector3.UP*h*(.26+.16*tier)
			var elbow := base.lerp(crown,.53)+outward*h*.06
			for segment in [[base,elbow,.39],[elbow,crown,.23]]:
				var axis: Vector3 = segment[1]-segment[0]
				var radius: float = bark_radius*segment[2]
				var basis := Basis(Quaternion(Vector3.UP,axis.normalized()))*Basis.from_scale(Vector3(radius,axis.length(),radius))
				trunks.append(Transform3D(basis,(segment[0]+segment[1])*.5))
				trunk_colors.append(Color.WHITE)
			var r := h*rng.randf_range(.20,.28)
			var scale_leaf := Vector3(r*1.35,r*(1.20 if near_water else .83),r*1.14)
			leaves.append(Transform3D(Basis(Vector3.UP,angle)*Basis.from_scale(scale_leaf),crown))
			var shade := Color("#426d52") if near_water else Color("#547847")
			var light := Color("#d7bc64") if ancient else Color("#afc979")
			leaf_colors.append(shade.lerp(light,.18+.58*tier+rng.randf()*.16))
	var trunk := CylinderMesh.new()
	trunk.top_radius = .56
	trunk.bottom_radius = 1.0
	trunk.height = 1
	trunk.radial_segments = 7
	trunk.rings = 0
	Art.instances(self,trunk,trunks,trunk_colors,bark)
	var crown := SphereMesh.new()
	crown.radial_segments = 12
	crown.rings = 5
	crown.radius = 1
	crown.height = 2
	var canopy_mat := ShaderMaterial.new()
	canopy_mat.shader=preload("res://shaders/canopy.gdshader")
	Art.instances(self,crown,leaves,leaf_colors,canopy_mat)
	for layer in 2:
		var st := SurfaceTool.new()
		st.begin(Mesh.PRIMITIVE_TRIANGLES)
		for i in 128:
			var a := TAU*i/128
			var b := TAU*(i+1)/128
			var r := 83.+layer*34.
			var va := Vector3(cos(a)*r,_ridge(a,layer),sin(a)*r)
			var vb := Vector3(cos(b)*r,_ridge(b,layer),sin(b)*r)
			var ba := Vector3(va.x,-5,va.z)
			var bb := Vector3(vb.x,-5,vb.z)
			for v in [va,bb,ba,va,vb,bb]:
				st.set_normal(Vector3.UP)
				st.add_vertex(v)
		var mat := Art.material(Color("#88aaa0") if layer==0 else Color("#8eacc3"))
		mat.cull_mode = BaseMaterial3D.CULL_DISABLED
		mat.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
		Art.model(self,st.commit(),Vector3.ZERO,mat)

func _ridge(a: float, layer: int) -> float:
	return 6.+layer*4.+absf(sin(a*6.+layer)*cos(a*3.-layer))*9.+absf(sin(a*17.+layer))*3.

func _floating_castle() -> void:
	var castle := Node3D.new()
	add_child(castle)
	castle.position = Vector3(27,27,-103)
	castle.rotation.y = .26
	var lower := Art.material(Color("#4d6267"))
	var stone := Art.material(Color("#bdc9be"))
	var lawn := Art.material(Color("#81a68a"))
	var roof := Art.material(Color("#6e99a5"),.2)
	Art.spindle(castle,Vector3(0,-2.8,0),14.8,3.2,5.8,lower,24)
	for k in 22:
		var a:=TAU*k/22
		var radial:=rng.randf_range(7.,12.)
		var rock:=Art.gem(castle,Vector3(cos(a)*radial,-2.2-rng.randf(),sin(a)*radial),Vector3(2.7,rng.randf_range(2.6,4.5),2.5),lower)
		rock.rotation.z=sin(a)*.22
	for i in 6:
		var r := 15.2-i*2.05
		var y := i*1.7
		Art.spindle(castle,Vector3(0,y,0),r-.8,r,1.25,stone,32)
		Art.spindle(castle,Vector3(0,y+.72,0),r-.85,r-.42,.24,lawn,32)
		for k in 8:
			var a := TAU*k/8+i*.4
			var p := Vector3(cos(a)*(r-1.1),y+.98,sin(a)*(r-1.1))
			Art.spindle(castle,p,.27,.4,1.45,stone)
			Art.spindle(castle,p+Vector3.UP*1.25,0,.49,1.5,roof)
	Art.spindle(castle,Vector3(0,11,0),.85,1.6,5.4,stone)
	Art.spindle(castle,Vector3(0,15,0),0,1.1,4.9,roof)

func cell_at(pos: Vector3) -> Vector2i:
	return Vector2i(floori(pos.x)+64,floori(pos.z)+64)

func paint(pos: Vector3, radius: float, state: Color, ignite := false) -> void:
	var center := cell_at(pos)
	var reach := ceili(radius)
	for dy in range(-reach,reach+1):
		for dx in range(-reach,reach+1):
			var cell := center+Vector2i(dx,dy)
			if Vector2(dx,dy).length() > radius or not Rect2i(0,0,SIZE,SIZE).has_point(cell):
				continue
			var in_river := absf(cell.x-63.5-stream_x(cell.y-63.5)) < 2.7
			if ignite and in_river:
				set_cell(cell,Color.BLACK)
				continue
			set_cell(cell,state)
			if ignite:
				fires[cell] = 2.4+rng.randf()*2.1

func set_cell(cell: Vector2i, value: Color) -> void:
	fires.erase(cell)
	if image.get_pixelv(cell).is_equal_approx(value):
		return
	image.set_pixelv(cell,value)
	dirty = true
	var p := Vector3(cell.x-63.5,WATER_Y-.08,cell.y-63.5)
	if value.g>.5 and height_at(p.x,p.z)<WATER_Y and not ice_tiles.has(cell):
		var body := StaticBody3D.new()
		body.position = p
		var s := BoxShape3D.new()
		s.size = Vector3(1,.17,1)
		var c := CollisionShape3D.new()
		c.shape = s
		body.add_child(c)
		add_child(body)
		ice_tiles[cell] = body
	elif value.g<.5 and ice_tiles.has(cell):
		ice_tiles[cell].queue_free()
		ice_tiles.erase(cell)

func tick_fire(dt: float) -> Array:
	var embers: Array = []
	var spread: Array = []
	for cell: Vector2i in fires.keys():
		fires[cell] -= dt
		if fires[cell] <= 0:
			fires.erase(cell)
		else:
			var pos := Vector3(cell.x-63.5,0,cell.y-63.5)
			pos.y = height_at(pos.x,pos.z)
			if rng.randf()<.22 and embers.size()<36:
				embers.append(pos)
			if rng.randf()<.075 and fires.size()<110:
				var next := cell+Vector2i([Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN][rng.randi_range(0,3)])
				if Rect2i(0,0,SIZE,SIZE).has_point(next) and image.get_pixelv(next).r<.5 and absf(next.x-63.5-stream_x(next.y-63.5))>2.7 and image.get_pixelv(next).g<.5:
					spread.append(next)
	for c: Vector2i in spread:
		set_cell(c,ASH)
		fires[c]=2.7
	return embers

func refresh_texture() -> void:
	if dirty:
		texture.update(image)
		dirty = false

func restore_snapshot(pixels: PackedByteArray, fire_state: Dictionary) -> void:
	var restored:=Image.create_from_data(SIZE,SIZE,false,Image.FORMAT_RGBA8,pixels)
	for c: Vector2i in ice_tiles.keys():
		if restored.get_pixelv(c).g<.5:
			set_cell(c,Color.BLACK)
	for z in SIZE:
		var x_center:=floori(stream_x(z-63.5))+64
		for x in range(x_center-3,x_center+4):
			var c:=Vector2i(x,z)
			if restored.get_pixelv(c).g>.5 and not ice_tiles.has(c):
				set_cell(c,FROST)
	image=restored
	fires=fire_state.duplicate()
	dirty=true
	refresh_texture()
