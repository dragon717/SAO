extends RefCounted
## The garden opens once, around a floor anchor. XR tracking can move
## freely after that first pose. No locomotion or synthetic camera turn.
const Art=preload("res://scripts/world/art.gd")
const RANGE:=5.15
const DURATION:=6.6
const FIRST:=1.77
const SECOND:=3.96
var age:=0.
var radius:=0.
var center:=Vector3.ZERO
var seed_origin:=Vector3.ZERO
var heading:=0.
var anchored:=false
var started:=false
var complete:=false
var spatial:=false
var field:Node3D
var ground:=ShaderMaterial.new()
var blades:ShaderMaterial
var flowers:ShaderMaterial
var shadows:=PackedVector4Array()
var hidden:Array[Node3D]=[]
var seeds:Array[Node3D]=[]

func setup(game) -> void:
	started=true
	seed_origin=game.land.seedlings.position
	seeds.assign(game.guests.sprites.slice(3))
	shadows.resize(seeds.size())
	field=Node3D.new()
	field.name="First clearing"
	game.land.add_child(field)
	var floor_patch:=MeshInstance3D.new()
	var mesh:=PlaneMesh.new()
	mesh.size=Vector2.ONE*(RANGE+.29)*2.
	floor_patch.mesh=mesh
	ground.shader=preload("res://shaders/arrival_ground.gdshader")
	floor_patch.material_override=ground
	floor_patch.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	floor_patch.position.y=.006
	field.add_child(floor_patch)
	var random:=RandomNumberGenerator.new()
	random.seed=7121
	var poses:=[]
	var colors:=[]
	blades=game.land.seedlings.material_override as ShaderMaterial
	for i in 1728:
		var dist:=sqrt(2.16+float(i)*.01365)
		var a:=i*2.39996+random.randf_range(-.021,.021)
		var p:=Vector3(sin(a),0.,cos(a))*dist
		var h:=random.randf_range(.115,.283)*(.78+.22*sin(a*6.+dist*3.))
		# Leave a low run through the blades for the two groups.
		h*=lerpf(.31,1.,smoothstep(.0,.48,absf(absf(p.x)-.43*dist)))
		var axes:=Basis(Vector3.UP,a*2.7)*Basis.from_scale(Vector3(.68,h,.68))
		poses.append(Transform3D(axes,p))
		colors.append(Color("#428a55").lerp(Color("#cada58"),random.randf()))
	var lawn:=Art.instances(field,game.land.seedlings.multimesh.mesh,poses,colors,blades)
	lawn.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	# Use the very same five-petalled flower as the meadow. Its delayed
	# germination leaves the warm moving rim visible ahead of the grass.
	for plant in game.land.get_node("WindwardScenery").find_children("*","MultiMeshInstance3D",true,false):
		var original:=plant.material_override as ShaderMaterial
		if original==null or original.shader!=preload("res://shaders/grass.gdshader"):continue
		if not original.get_shader_parameter("petals"):continue
		flowers=blades.duplicate() as ShaderMaterial
		flowers.set_shader_parameter("petals",true)
		var blooms:=[]
		var palette:=[]
		for i in range(5,poses.size(),6):
			var at:Transform3D=poses[i]
			if at.origin.z<0. and absf(at.origin.x)<.66*at.origin.length():continue
			var width:=random.randf_range(.029,.056)
			var scale_:=Vector3(width,.08+.74*at.basis.y.length(),width)
			blooms.append(Transform3D(at.basis.orthonormalized().scaled_local(scale_),at.origin))
			palette.append([Color("#fef5c5"),Color("#f2ab7c"),Color("#aca9ff")][i%5%3])
		var petals:=Art.instances(field,plant.multimesh.mesh,blooms,palette,flowers)
		petals.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		break
	field.hide()
	if game.xr_active():start_xr(game)

func start_xr(game) -> void:
	if complete or not started or spatial:return
	spatial=true
	age=0.
	anchored=false
	field.hide()
	game.land.seedlings.hide()
	for seed in seeds:seed.hide()
	# Opaque-only runtimes still see the clearing against a virtual sky.
	if not game.xr.arrival_room and game.xr.supports_mixed():game.xr.set_arrival_room(true)
	isolate(game,true)

func isolate(game,limited:bool) -> void:
	if limited and hidden.is_empty():
		# Keep the real hand, menu, flame and the six running guests.
		var objects:Array=game.land.get_children()
		objects.append_array([game.ruins,game.trial])
		objects.append_array(game.guests.actors)
		objects.append_array(game.guests.sprites.slice(0,3))
		for obj in objects:
			if obj in [field,game.land.seedlings,game.guests,game.flight]:continue
			if obj is Node3D and obj.visible:
				hidden.append(obj)
				obj.hide()
	elif not limited:
		for obj in hidden:obj.show()
		hidden.clear()
	ground.set_shader_parameter("rim_only",not limited)

func _anchor(game) -> bool:
	var origin:Vector3=game.spawn_point()
	if spatial:
		var tracker:=XRServer.get_tracker(&"head") as XRPositionalTracker
		var pose:=tracker.get_pose(&"default") if tracker else null
		if not pose or not pose.has_tracking_data:return false
		origin=game.xr.head.global_position
		heading=game.xr.head.global_rotation.y
	center=Vector3(origin.x,game.land.height_at(origin.x,origin.z),origin.z)
	field.position=center
	field.rotation.y=heading
	game.land.seedlings.position=seed_origin+center-game.spawn_point()
	var offset:Vector3=seed_origin+center-game.spawn_point()
	blades.set_shader_parameter("foot_offset",Vector2(offset.x,offset.z))
	if flowers:flowers.set_shader_parameter("foot_offset",Vector2(offset.x,offset.z))
	ground.set_shader_parameter("rim_only",hidden.is_empty())
	ground.set_shader_parameter("anchor",Vector2(center.x,center.z))
	field.show()
	game.land.seedlings.show()
	anchored=true
	return true

static func edge_at(seconds:float) -> float:
	var t:=clampf(seconds/DURATION,0.,1.)
	return .16+(RANGE-.16)*t*(1.33-.33*t)

func step(game,dt:float) -> void:
	if not started or complete:return
	if not anchored and not _anchor(game):return
	var previous:=age
	age+=dt
	radius=edge_at(age)
	ground.set_shader_parameter("radius",radius)
	ground.set_shader_parameter("age",age)
	blades.set_shader_parameter("arrival_radius",radius)
	if flowers:
		flowers.set_shader_parameter("arrival_radius",maxf(0.,radius-.32))
		flowers.set_shader_parameter("world_time",age)
	for i in seeds.size():
		var seed:=seeds[i]
		var group:=i/3
		var member:=i%3
		var launch:=(FIRST if group==0 else SECOND)+member*.145
		var t:=age-launch
		seed.visible=t>=0.
		if t<0.:continue
		var travel:=smoothstep(.0,1.55+.11*member,t)
		var target:float=[1.21,1.44,1.1,1.73,1.95,1.56][i]
		var r:=lerpf(edge_at(launch)-.074,target,travel)
		var a:=(-.094 if group==0 else .55)+.185*(member-1)+.069*sin(t*4.6+i)*(1.-.7*travel)
		var radial:=Vector3(sin(a),0.,-cos(a)).rotated(Vector3.UP,heading)
		var stride:=absf(sin(t*(7.9+.48*member)))
		var hop:=.012+stride*(.27-.224*travel)
		var size:float=smoothstep(.0,.18,t)*[1.72,1.31,1.53][member]
		var point:=center+radial*r+Vector3.UP*(hop+.077*size)
		var eye:Vector3=game.xr.head.global_position if spatial else game.vista.global_position
		var look:=eye-point
		seed.rotation=Vector3(-atan2(look.y,Vector2(look.x,look.z).length()),atan2(look.x,look.z),sin(t*8.+i)*.24)
		seed.scale=Vector3.ONE*maxf(.001,size)
		seed.global_position=point-seed.global_basis.y*.041
		shadows[i]=Vector4(point.x,point.z,hop,size)
		if previous<launch and member==0:
			game.sound.field.hit(&"glass",seed.global_position,-17.,1.26+.28*group,5.)
	ground.set_shader_parameter("contacts",shadows)

func finish(game) -> void:
	if complete or not started:return
	complete=true
	isolate(game,false)
	game.guests.release_flock(seeds,anchored and age>FIRST)
	game.land.seedlings.show()
	blades.set_shader_parameter("arrival_radius",-1.)
	if spatial:game.flight.opening=1.
	field.hide()
	field.queue_free()
	seeds.clear()
