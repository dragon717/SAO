extends RefCounted
## Glazing and suspended particles share the cabin's coordinate frame.
## The fog pass uses the main view's depth and sun shadow atlas.
const LAYER:=32
const PANEL=preload("res://shaders/howl_glass.gdshader")
const FLECK=preload("res://shaders/howl_dust.gdshader")
var glass:=ShaderMaterial.new()
var motes:=ShaderMaterial.new()
var scattering:FogMaterial
var lens:MeshInstance3D
var gleam:=ShaderMaterial.new()
var windows:MeshInstance3D
var fleece:MultiMeshInstance3D
var zones:Array[FogVolume]=[]

func setup(deck:Node3D,upper:Transform3D,desktop:bool):
	glass.shader=PANEL
	motes.shader=FLECK
	# Centre, span, sill, height, yaw, arched top. The solid
	# frames and their muntins are the original editable Blender geometry.
	var mesh:=SurfaceTool.new()
	mesh.begin(Mesh.PRIMITIVE_TRIANGLES)
	var openings:=[
		[Vector3(-5.15,0,-3.0045),4.026,.836,2.027,PI/2.,false],
		[Vector3(-5.15,0,2.4465),2.626,.79,2.03,PI/2.,true],
		[Vector3(5.15,0,-4.481),2.412,.992,1.811,-PI/2.,true],
		[Vector3(-3.23,0,4.35),2.5,.89,1.99,PI,false],
		[Vector3(3.52,0,4.35),1.95,.99,1.59,PI,false]]
	for a in openings:
		if a[5]:_pane(mesh,Transform3D.IDENTITY,a)
	var attic:=[
		[Vector3(4.342,3.45,-4.65),.76,1.013,1.881,0.,true],
		[Vector3(5.15,3.45,-2.05),3.58,.70,2.24,-PI/2.,true],
		[Vector3(5.15,3.45,2.38),2.47,.86,2.01,-PI/2.,false],
		[Vector3(-5.15,3.45,-1.36),3.91,.94,1.97,PI/2.,false],
		[Vector3(-5.15,3.45,2.71),2.08,.92,1.88,PI/2.,false],
		[Vector3(2.51,3.45,4.35),2.32,.90,1.89,PI,false],
		[Vector3(-3.65,3.45,4.35),1.56,.97,1.76,PI,false]]
	for a in attic:
		if a[5]:_pane(mesh,upper,a)
	windows=MeshInstance3D.new()
	windows.name="OldGlass"
	windows.mesh=mesh.commit()
	windows.material_override=glass
	windows.layers=LAYER
	windows.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	deck.add_child(windows)
	_dust(deck,desktop)
	if desktop:
		lens=attach_optics(deck,gleam)
		scattering=FogMaterial.new()
		scattering.albedo=Color("#ffecd3")
		scattering.density=.023
		scattering.edge_fade=.091
		scattering.emission=Color.BLACK
		_zone(deck,Vector3(-.989,1.669,-.958),Vector3(8.179,3.17,10.443))
		_zone(deck,upper*Vector3(0.,5.065,-.15),Vector3(8.874,3.086,10.229))
		_zone(deck,Vector3(4.11,2.93,.117),Vector3(1.86,5.355,5.37))

func _pane(mesh:SurfaceTool,basis0:Transform3D,a:Array):
	var pivot:=basis0*Transform3D(Basis(Vector3.UP,a[4]),a[0])
	var r:=float(a[1])*.494
	var sill:=float(a[2])+.062
	var height:=float(a[3])-.091
	var steps:=24 if a[5] else 1
	for i in steps:
		for corner in [Vector2.ZERO,Vector2.UP,Vector2(1,-1),Vector2(1,-1),Vector2.RIGHT,Vector2.ZERO]:
			var u:float=(i+corner.x)/steps
			var x:float=2.*u-1.
			var h:=height
			if a[5]:h*=.77+.23*sqrt(maxf(0.,1.-x*x))
			mesh.set_uv(Vector2(u,-corner.y))
			mesh.set_normal(pivot.basis.z)
			mesh.add_vertex(pivot*Vector3(r*x,sill-h*corner.y,-.006))

func _zone(deck:Node3D,p:Vector3,size:Vector3):
	var box:=FogVolume.new()
	box.shape=RenderingServer.FOG_VOLUME_SHAPE_BOX
	box.material=scattering
	box.size=size
	box.position=p
	deck.add_child(box)
	zones.append(box)

func _dust(deck:Node3D,desktop:bool):
	var grains:=MultiMesh.new()
	grains.mesh=QuadMesh.new()
	grains.transform_format=MultiMesh.TRANSFORM_3D
	grains.use_custom_data=true
	grains.instance_count=1424 if desktop else 304
	var rng:=RandomNumberGenerator.new()
	rng.seed=531407
	for i in grains.instance_count:
		var p:=Vector3(rng.randf_range(-4.845,2.977),rng.randf_range(.35,3.102),rng.randf_range(-5.976,4.031))
		if i%3==0:p+=Vector3(-.768,3.45,.448)
		grains.set_instance_transform(i,Transform3D(Basis.IDENTITY,p))
		grains.set_instance_custom_data(i,Color(rng.randf(),rng.randf(),rng.randf(),rng.randf()))
	fleece=MultiMeshInstance3D.new()
	fleece.name="Sundust"
	fleece.multimesh=grains
	fleece.layers=LAYER
	fleece.extra_cull_margin=.71
	fleece.material_override=motes
	fleece.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	deck.add_child(fleece)

func update(light,clock:float):
	glass.set_shader_parameter("sun_vector",light.last_light)
	glass.set_shader_parameter("sun_energy",light.strength)
	glass.set_shader_parameter("dusk",light.dusk)
	motes.set_shader_parameter("clock",clock)
	if scattering:
		scattering.density=lerpf(.015,.011,light.dusk)
		gleam.set_shader_parameter("sun_ray",light.last_light)
		gleam.set_shader_parameter("day",light.strength)
		gleam.set_shader_parameter("dusk",light.dusk)

# Keep close focus on an actual near object, never on the window glass or
# the centre of the screen. Restore the camera on a return trip / reset.
var eyes:Camera3D
var previous:CameraAttributes
var assist:CameraAttributesPractical
var fire_lens:CameraAttributesPractical
var sharp:=2.
var defocus:=0.

func enter(game,fire_camera:Camera3D):
	if not lens or game.xr_active() or eyes:return
	eyes=game.player.camera
	previous=eyes.attributes
	assist=CameraAttributesPractical.new()
	assist.dof_blur_far_transition=4.36
	assist.dof_blur_amount=0.
	eyes.attributes=assist
	fire_lens=CameraAttributesPractical.new()
	fire_lens.dof_blur_far_transition=2.96
	fire_lens.dof_blur_amount=0.
	fire_camera.attributes=fire_lens
	sharp=2.
	defocus=0.

func settle(room,foot:Vector3,dt:float):
	if not eyes:return
	var pins:Dictionary=room.pins
	var focus:float=0.
	var distance0:=3.
	var object_dir:=Vector3.ZERO
	if foot.y<1.:
		var target:Vector3=Vector3(-1.889,.979,-2.496)
		var delta:Vector3=target-foot-Vector3.UP*1.64
		if delta.length()<2.3:
			distance0=delta.length()
			object_dir=delta.normalized()
			focus=.062
	else:
		for tag in ["ribbon","balcony"]:
			var delta:Vector3=pins[tag]-foot-Vector3.UP*1.64
			if delta.length()<1.788:
				distance0=delta.length()
				object_dir=delta.normalized()
				focus=.069
	# A deliberate look down at a nearby place setting works with the
	# normal 72-degree lens too. Looking past it returns to deep focus.
	var forward:Vector3=room.deck.global_basis.inverse()*(-eyes.global_basis.z)
	var interest:=smoothstep(.94,.994,forward.dot(object_dir))*.53
	focus*=maxf(interest,1.-smoothstep(48.,65.,eyes.fov))
	sharp=lerpf(sharp,distance0,1.-exp(-6.*dt))
	defocus=move_toward(defocus,focus,.184*dt)
	assist.dof_blur_far_distance=sharp+.369
	assist.dof_blur_far_enabled=defocus>.001
	assist.dof_blur_amount=defocus
	if room.watching>=0.:
		var stove_distance:float=room.focus.global_position.distance_to(room.hearth.global_position)
		fire_lens.dof_blur_far_enabled=true
		fire_lens.dof_blur_far_distance=stove_distance+.324
		fire_lens.dof_blur_amount=.084*smoothstep(.012,1.1,room.watching)*(1.-smoothstep(5.49,6.34,room.watching))

func leave():
	if not eyes:return
	if is_instance_valid(eyes) and eyes.attributes==assist:eyes.attributes=previous
	eyes=null
	assist=null
	fire_lens=null
	previous=null

static func attach_optics(parent:Node3D,gleam:ShaderMaterial) -> MeshInstance3D:
	gleam.shader=preload("res://shaders/howl_sundog.gdshader")
	gleam.render_priority=124
	var plane:=QuadMesh.new()
	plane.size=Vector2(2.,2.)
	var lens=MeshInstance3D.new()
	lens.name="SunIris"
	lens.mesh=plane
	lens.material_override=gleam
	lens.layers=LAYER
	lens.extra_cull_margin=120.
	lens.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	lens.ignore_occlusion_culling=true
	parent.add_child(lens)
	return lens
