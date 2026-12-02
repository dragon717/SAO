extends RefCounted

static func material(color: Color, metal := 0.0, glow := 0.0) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = 0.81 - metal * 0.55
	m.metallic = metal
	if glow > 0.0:
		m.emission_enabled = true
		m.emission = color
		m.emission_energy_multiplier = glow
	return m

static func model(parent: Node3D, mesh: Mesh, pos: Vector3, mat: Material) -> MeshInstance3D:
	var n := MeshInstance3D.new()
	n.mesh = mesh
	n.material_override = mat
	parent.add_child(n)
	n.position = pos
	return n

static func box(parent: Node3D, pos: Vector3, size: Vector3, mat: Material) -> MeshInstance3D:
	var m := BoxMesh.new()
	m.size = size
	return model(parent, m, pos, mat)

static func spindle(parent: Node3D, pos: Vector3, top: float, bottom: float, height: float, mat: Material, sides := 8) -> MeshInstance3D:
	var m := CylinderMesh.new()
	m.top_radius = top
	m.bottom_radius = bottom
	m.height = height
	m.radial_segments = sides
	m.rings = 0
	return model(parent, m, pos, mat)

static func rod(parent: Node3D, start: Vector3, end: Vector3, a: float, b: float, mat: Material, sides := 7) -> MeshInstance3D:
	var axis := end - start
	var n := spindle(parent, (start + end) / 2.0, b, a, axis.length(), mat, sides)
	n.quaternion = Quaternion(Vector3.UP, axis.normalized())
	return n

static func gem(parent: Node3D, pos: Vector3, size: Vector3, mat: Material, sides := 5) -> MeshInstance3D:
	var n := model(parent, gem_mesh(sides), pos, mat)
	n.scale = size
	return n

static func gem_mesh(sides := 6) -> ArrayMesh:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in sides:
		var a := TAU * i / sides
		var b := TAU * (i + 1) / sides
		var p := Vector3(cos(a), 0, sin(a))
		var q := Vector3(cos(b), 0, sin(b))
		for v in [Vector3.UP, p, q, Vector3.DOWN, q, p]:
			st.set_smooth_group(-1)
			st.add_vertex(v)
	st.generate_normals()
	return st.commit()

static func instances(parent: Node3D, mesh: Mesh, transforms: Array, colors: Array, mat: Material) -> MultiMeshInstance3D:
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.use_colors = true
	multi.mesh = mesh
	multi.instance_count = transforms.size()
	for i in transforms.size():
		multi.set_instance_transform(i, transforms[i])
		multi.set_instance_color(i, colors[i])
	var node := MultiMeshInstance3D.new()
	node.multimesh = multi
	node.material_override = mat
	parent.add_child(node)
	return node
