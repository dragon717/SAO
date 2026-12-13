extends Node3D
## A curved world and moving cloud banks. The same objects are drawn for
## both eyes. The sky and river remain live when the meadow is occluded.
const Art=preload("res://scripts/world/art.gd")
const NOISE=preload("res://art/effects/jetstream.tres")
const OFF=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
var theatre:=Node3D.new()
var globe:MeshInstance3D
var mist:MeshInstance3D
var pen:MeshInstance3D
var foot:MeshInstance3D
var cloud:MeshInstance3D
var streamers:Array[MeshInstance3D]=[]
var jewels:MultiMeshInstance3D
var beads:MultiMeshInstance3D
var rain:MultiMeshInstance3D
var dragon:=preload("res://scripts/world/tide_dragon.gd").new()
var splash:MeshInstance3D
var draft:=OmniLight3D.new()
var local_time:=0.
var mantle:Array[MeshInstance3D]=[]
var rng:=RandomNumberGenerator.new()
var heading:=Vector3.FORWARD
var right:=Vector3.RIGHT
var anchor:=Vector3.ZERO

func _mat(shader:Shader,noise:=true) -> ShaderMaterial:
	var mat:=ShaderMaterial.new()
	mat.shader=shader
	if noise: mat.set_shader_parameter("field",NOISE)
	return mat

func _ball(radius:float,n:int) -> SphereMesh:
	var geometry:=SphereMesh.new()
	geometry.radius=radius
	geometry.height=2.*radius
	geometry.radial_segments=n
	geometry.rings=n/2
	return geometry

func _mesh(geometry:Mesh,mat:Material) -> MeshInstance3D:
	var part:=Art.model(theatre,geometry,Vector3.ZERO,mat)
	part.cast_shadow=OFF
	return part

func _spray(kind:int,count:int) -> MultiMeshInstance3D:
	var multi:=MultiMesh.new()
	multi.transform_format=MultiMesh.TRANSFORM_3D
	multi.use_custom_data=true
	multi.mesh=_ball(1.,10 if kind!=2 else 6)
	multi.instance_count=count
	for i in count:
		multi.set_instance_transform(i,Transform3D.IDENTITY)
		multi.set_instance_custom_data(i,Color(rng.randf(),rng.randf(),rng.randf(),rng.randf()))
	var node:=MultiMeshInstance3D.new()
	node.multimesh=multi
	node.custom_aabb=AABB(Vector3.ONE*-60.,Vector3.ONE*120.)
	var m:=_mat(preload("res://shaders/sky_rite/pearls.gdshader"),false)
	m.set_shader_parameter("size",1.)
	m.set_shader_parameter("kind",kind)
	node.material_override=m
	node.cast_shadow=OFF
	if kind==2: add_child(node)
	else: theatre.add_child(node)
	return node

static func strip_mesh(count:int) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in count+1:
		for side in 2:
			st.set_uv(Vector2(float(i)/count,side))
			st.add_vertex(Vector3(float(i)/count,side,0))
		if i:
			for idx:int in [0,1,2,2,1,3]: st.add_index((i-1)*2+idx)
	return st.commit()

func _cut_cloth(ribbon:bool) -> void:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var width:=4 if ribbon else 26
	var length:=39
	for i in length+1:
		for j in width+1:
			st.set_uv(Vector2(float(j)/width,float(i)/length))
			st.add_vertex(Vector3(j,i,0))
			if i and j:
				var k:=i*(width+1)+j
				for v:int in [k-width-2,k-width-1,k,k-width-2,k,k-1]: st.add_index(v)
	var m:=_mat(preload("res://shaders/sky_rite/mantle.gdshader"),false)
	m.set_shader_parameter("streamer",float(ribbon))
	var cloth:=_mesh(st.commit(),m)
	cloth.custom_aabb=AABB(Vector3(-4.,-3.,-4.),Vector3.ONE*8.)
	mantle.append(cloth)

func setup() -> void:
	rng.seed=605
	add_child(theatre)
	_cut_cloth(false)
	_cut_cloth(true)
	var terrain:=_mat(preload("res://shaders/sky_rite/globe.gdshader"))
	terrain.set_shader_parameter("sea",preload("res://art/world/archipelago.png"))
	globe=_mesh(_ball(108.,160),terrain)
	# Curved orbital set at 1:many scale, colocated with the top stop to
	# preserve depth precision and the local scale of the avatar and hand.
	globe.position.y=-58.
	var veil:=_mat(preload("res://shaders/sky_rite/mist.gdshader"))
	veil.render_priority=91
	mist=_mesh(_ball(3.8,20),veil)
	var vapour:=_mat(preload("res://shaders/sky_rite/cloud.gdshader"))
	vapour.render_priority=-86
	cloud=_mesh(_ball(7.,20),vapour)
	var strip:=strip_mesh(96)
	for i in 5:
		var wisps:=_mat(preload("res://shaders/sky_rite/streams.gdshader"))
		wisps.set_shader_parameter("phase",i*TAU/5.)
		var mesh:=_mesh(strip,wisps)
		mesh.custom_aabb=AABB(Vector3.ONE*-30.,Vector3.ONE*60.)
		streamers.append(mesh)
	var plane:=QuadMesh.new()
	plane.size=Vector2.ONE*2.
	pen=_mesh(plane,_mat(preload("res://shaders/sky_rite/stroke.gdshader"),false))
	foot=_mesh(plane,_mat(preload("res://shaders/sky_rite/stroke.gdshader"),false))
	foot.rotation.x=-PI*.5
	jewels=_spray(0,1235)
	beads=_spray(1,102)
	rain=_spray(2,1050)
	rain.hide()
	theatre.add_child(dragon)
	var fan:=SurfaceTool.new()
	fan.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 161:
		for j in 8:
			fan.set_uv(Vector2(i/160.,j/7.))
			fan.add_vertex(Vector3(i/160.,j/7.,0.))
			if i>0 and j>0:
				var q:=i*8+j
				for idx:int in [q-9,q-8,q,q-9,q,q-1]: fan.add_index(idx)
	splash=_mesh(fan.commit(),_mat(preload("res://shaders/sky_rite/crown.gdshader")))
	splash.custom_aabb=AABB(Vector3.ONE*-18.,Vector3.ONE*36.)
	theatre.add_child(draft)
	draft.omni_range=4.3
	draft.light_color=Color("#72efff")
	finish()

func place_at(p:Vector3,forward:Vector3) -> void:
	anchor=p
	aim(forward)
	theatre.position=p
	local_time=0.
	theatre.show()

func aim(forward:Vector3) -> void:
	heading=forward
	right=heading.cross(Vector3.UP).normalized()
	dragon.basis=Basis.looking_at(heading,Vector3.UP)

func finish() -> void:
	theatre.hide()

func precipitation(p:Vector3,amount:float) -> void:
	rain.visible=amount>.001
	if not rain.visible: return
	rain.global_position=p
	rain.material_override.set_shader_parameter("amount",smoothstep(.0,.21,amount))
	rain.material_override.set_shader_parameter("age",(1.-amount)*5.)
	rain.material_override.set_shader_parameter("gild",smoothstep(.51,.97,amount))

func _set_ring(node:MeshInstance3D,scale_:float,fill:float,power:float,halo:float,gold:float) -> void:
	node.visible=power>.001
	if not node.visible: return
	node.scale=Vector3.ONE*maxf(.001,scale_)
	var m:ShaderMaterial=node.material_override
	m.set_shader_parameter("age",local_time)
	m.set_shader_parameter("power",power)
	m.set_shader_parameter("halo",halo)
	m.set_shader_parameter("fill",fill)
	m.set_shader_parameter("gild",gold)

func present(game,rite,high:bool,cover:float) -> void:
	local_time=game.land.weather_time
	var release:bool=rite.releasing()
	var t:float=rite.age if release else -2.
	var drained:float=rite.radial_fraction()
	var gold:=smoothstep(3.69,4.04,t)
	var feet:Vector3=game.player.global_position
	var eye:Vector3=game.xr.head.global_position if game.xr_active() else game.player.camera.global_position
	var camera:Camera3D=game.xr.head if game.xr_active() else game.player.camera
	var wind:float=rite.wind
	for coat in mantle:
		coat.visible=rite.fixed
		if not rite.fixed: continue
		var attachment:Vector3=game.player.avatar.rig.global_transform*Vector3(.0,1.433,.126)
		coat.global_transform=Transform3D(camera.global_basis,attachment)
		var cloth:ShaderMaterial=coat.material_override
		cloth.set_shader_parameter("time_flow",local_time)
		cloth.set_shader_parameter("canopy",smoothstep(.42,1.34,t))
		cloth.set_shader_parameter("recoil",smoothstep(1.39,1.845,t)*(1.-smoothstep(2.11,3.4,t))*(.51+.49*rite.intensity())*rite.projection.cloth*.01)
		cloth.set_shader_parameter("float_up",smoothstep(1.46,2.64,t))
	mist.visible=cover>.001
	if mist.visible:
		mist.global_position=eye
		mist.material_override.set_shader_parameter("age",local_time)
		mist.material_override.set_shader_parameter("thickness",cover)
	globe.visible=high
	if high:
		var skin:ShaderMaterial=globe.material_override
		skin.set_shader_parameter("age",local_time)
		skin.set_shader_parameter("pulse",smoothstep(.31,1.39,t)*71.)
		skin.set_shader_parameter("source",rite.emission_axis)
		skin.set_shader_parameter("force",rite.intensity())
		skin.set_shader_parameter("downbeat",maxf(0.,t-rite.BREAK))
		skin.set_shader_parameter("evaporate",drained*rite.FRONT_RANGE)
		skin.set_shader_parameter("reserve",rite._start_sky)
		skin.set_shader_parameter("gild",gold)
	cloud.visible=not high and not release
	if cloud.visible:
		cloud.material_override.set_shader_parameter("age",local_time)
		cloud.material_override.set_shader_parameter("fade",smoothstep(.1,6.,feet.y-anchor.y)+.19)
		cloud.global_position=eye
		cloud.material_override.set_shader_parameter("centre",anchor)
	var collecting:=smoothstep(2.89,4.51,t)*(1.-smoothstep(4.55,5.41,t))
	var push:=smoothstep(8.25,8.6,t)*(1.-smoothstep(8.66,9.11,t))*.42
	splash.visible=t>=rite.IMPACT and t<rite.IMPACT+1.12
	if splash.visible:
		splash.global_position=rite.ground_target
		splash.material_override.set_shader_parameter("age",t-rite.IMPACT)
		splash.material_override.set_shader_parameter("size",9.)
		splash.material_override.set_shader_parameter("gold",1.-smoothstep(8.55,9.18,t))
	if high and t>=4.14:
		dragon.global_position=anchor+Vector3.UP*72.
		if rite.fixed:
			dragon.global_transform=Transform3D(camera.global_basis.scaled_local(Vector3.ONE*.77),rite.stroke_actor+camera.global_basis*Vector3(1.35,-.2,2.22))
		dragon.show_path(dragon.orbit,smoothstep(4.11,6.81,t),22.,.89*smoothstep(4.14,4.77,t),t,1.)
	elif not high and t>=6.90 and t<8.92:
		dragon.global_transform=Transform3D(Basis.looking_at(heading,Vector3.UP),rite.ground_target)
		dragon.show_path(dragon.fall,clampf(.03+(t-6.90)*.517,0.,1.),29.,1.22*(1.-smoothstep(8.42,8.89,t)),t,1.)
	else:
		dragon.hide()
	var close:=1.-smoothstep(.018,.83,t) if release else 1.
	var charge:float=smoothstep(.12,.98,rite.timing())
	var energy:=maxf(.55*wind+.27,0.)*close
	if rite.stage==rite.Step.DEW: energy*=.39*charge
	if high: energy=0.
	var volume:=maxf(energy,maxf(collecting,push))
	for i in streamers.size():
		var strip:=streamers[i]
		strip.visible=volume>.01
		if not strip.visible: continue
		strip.global_position=feet
		if push>0.: strip.global_position=rite.ground_target
		var m:ShaderMaterial=strip.material_override
		m.set_shader_parameter("age",local_time*.72)
		m.set_shader_parameter("amount",volume)
		m.set_shader_parameter("size",1.42+.35*i+4.65*collecting+5.7*push)
		m.set_shader_parameter("twist",5.13+.32*i+wind*3.)
		m.set_shader_parameter("gold",gold)
		m.set_shader_parameter("level",2.9+wind*2.1+4.*collecting-2.7*push)
		m.set_shader_parameter("tight",.02+.98*collecting)
	jewels.visible=high and t>rite.BREAK
	if jewels.visible:
		jewels.global_position=feet
		var m:ShaderMaterial=jewels.material_override
		m.set_shader_parameter("age",local_time)
		m.set_shader_parameter("rise",smoothstep(rite.BREAK,3.58,t))
		m.set_shader_parameter("amount",1.-smoothstep(4.33,5.33,t))
		m.set_shader_parameter("gild",gold)
	beads.visible=close>.01 and not high
	if beads.visible:
		beads.global_position=feet
		beads.material_override.set_shader_parameter("age",local_time*2.5)
		beads.material_override.set_shader_parameter("amount",close)
	var ink:float=sin(smoothstep(.0,.73,t)*PI)
	var pen_tip:Vector3=game.player.avatar.crystals[0].global_position if rite.fixed else game.player.cast_origin()
	pen.global_position=pen_tip
	if eye.distance_to(pen_tip)>.05: pen.look_at(eye,camera.global_basis.y)
	var radius:=.176+.048*charge+.24*ink
	if not game.xr_active() and game.player.third_person: radius*=3.07
	if rite.fixed: radius=.108+.19*ink
	var ink_fill:=smoothstep(.01,.46,t) if release else .34+.52*charge
	_set_ring(pen,radius,ink_fill,close*(.56+.31*float(rite.can_press()))+ink,.08+ink,0.)
	foot.global_position=feet+Vector3.UP*.09
	var pulse:float=smoothstep(.22,.86,t)
	_set_ring(foot,1.67+.37*wind+19.*pulse,1.,.0 if high else close*.64+ink*.84,.0,0.)
	draft.global_position=pen_tip
	draft.light_energy=(.025*close+.16*ink if rite.fixed else .44*close+3.86*ink)+.87*collecting
	draft.light_color=Color("#5bedff").lerp(Color("#ffbb3c"),gold)
