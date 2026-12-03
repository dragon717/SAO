extends Node3D
## Particle shapes, forces and blend order from Small Magic v2.2.1 src/fx.js (Patch, MIT).
const Arts = preload("res://scripts/gameplay/arts.gd")
const RUNES = preload("res://art/effects/small_magic/runes.png")
const SHADER = preload("res://shaders/small_magic/particles.gdshader")
const LIMIT := 4096
enum { FLAME, SPARK, MIST, STAR, LEAF, STREAK, GLOW, RUNE }
const WIND := Vector3(.86, 0, .5) * (.55 * 6.)

class Grain:
	var kind: int
	var life: float
	var born: float
	var size: Vector2
	var color: Color
	var seed: float
	var spin: float
	var rotation: float
	var drag: float
	var gravity: float
	var wind: float

var grains: Array[Grain] = []
var positions := PackedVector3Array()
var velocities := PackedVector3Array()
var batches: Array[MultiMesh] = []
var clock := 0.0
var field_kind := -1
var field_center := Vector3.ZERO
var field_power := 0.0
var field_scale := 1.0

func _ready() -> void:
	var quad := QuadMesh.new()
	quad.size = Vector2(2, 2)
	for layer in 2:
		var mesh := MultiMesh.new()
		mesh.transform_format = MultiMesh.TRANSFORM_3D
		mesh.use_custom_data = true
		mesh.use_colors = true
		mesh.mesh = quad
		mesh.instance_count = LIMIT
		mesh.visible_instance_count = 0
		var material := ShaderMaterial.new()
		material.shader = SHADER
		material.set_shader_parameter("tRunes", RUNES)
		material.render_priority = 7 + layer
		var display := MultiMeshInstance3D.new()
		display.multimesh = mesh
		display.material_override = material
		display.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		display.custom_aabb = AABB(Vector3(-150,-50,-150), Vector3(300,200,300))
		add_child(display)
		batches.append(mesh)

func grain(kind: int, point: Vector3, velocity: Vector3, life: float, size: Vector2, color: Color,
		drag := 0.0, gravity := 0.0, wind := 0.0, rotation := INF, spin := 0.0) -> void:
	if grains.size() >= LIMIT or life <= 0.: return
	var g := Grain.new()
	g.kind = kind
	g.born = clock
	g.life = life
	g.size = size
	g.color = color
	g.seed = randf()
	g.rotation = randf_range(-.3,.3) if is_inf(rotation) else rotation
	g.spin = spin
	g.drag = drag
	g.gravity = gravity
	g.wind = wind
	grains.append(g)
	positions.append(point)
	velocities.append(velocity)

func _pull(p: Vector3, v: Vector3, dt: float) -> Vector3:
	var d := (field_center - p) / field_scale
	if field_kind == Arts.SINGULARITY:
		var r := d.length()
		if r > .001 and r < 36.:
			v = v * exp(-.9*dt) + Vector3(d.x+.8*d.z,d.y,d.z-.8*d.x) * (70.*field_power*dt*field_scale/((1.+r*.12)*r))
	else:
		var h := -d.y/34.
		var r := Vector2(d.x,d.z).length()
		if h > -.05 and h < 1. and r < 16. and r > .001:
			var near := 1.-r/16.
			var radius := 2.1+10.9*pow(maxf(h,0),1.8)
			var out := clampf((radius*1.05-r)*1.6,-8.,8.)
			var spin := 15.*(.45+.55*near)
			var goal := Vector3((d.z*spin-d.x*out)/r,7.*(.35+near),(-d.x*spin-d.z*out)/r)
			v = v.lerp(goal*field_scale, minf(1.,5.*dt*(.25+near)*field_power))
	return v

func step(dt: float) -> void:
	clock += dt
	var counts := Vector2i.ZERO
	var live := 0
	for index in grains.size():
		var g := grains[index]
		var age := clock - g.born
		if age >= g.life: continue
		var p := positions[index]
		var v := velocities[index]
		if dt > 0.:
			if field_kind >= 0:
				if field_kind == Arts.SINGULARITY and p.distance_squared_to(field_center) < pow(maxf(.25,1.5*field_power*field_scale),2): continue
				v = _pull(p,v,dt)
			v = v*exp(-g.drag*dt) + (WIND*g.wind+Vector3.UP*g.gravity)*dt
			p += v*dt
		grains[live] = g
		positions[live] = p
		velocities[live] = v
		live += 1
		var t := age/g.life
		var layer := 0 if g.kind in [MIST, LEAF] else 1
		var batch := batches[layer]
		var id := counts[layer]
		var radius := lerpf(g.size.x,g.size.y,t)
		# The vertex shader reads velocity and radius from the otherwise unused basis.
		batch.set_instance_transform(id,Transform3D(Basis(v,Vector3.UP*radius,Vector3.BACK),p))
		batch.set_instance_custom_data(id,Color(t,g.seed,g.kind,g.rotation+g.spin*age))
		batch.set_instance_color(id,g.color)
		counts[layer] += 1
	grains.resize(live)
	positions.resize(live)
	velocities.resize(live)
	for i in 2: batches[i].visible_instance_count = counts[i]

func capture() -> Dictionary:
	# Grain descriptions are immutable. Snapshot the two mutable pose arrays separately.
	return {"clock":clock, "grains":grains.duplicate(), "positions":positions.duplicate(), "velocities":velocities.duplicate()}

func restore(state: Dictionary) -> void:
	clock = state.get("clock",0.)
	grains.assign(state.get("grains",[]))
	positions = state.get("positions",PackedVector3Array()).duplicate()
	velocities = state.get("velocities",PackedVector3Array()).duplicate()
	step(0.)
