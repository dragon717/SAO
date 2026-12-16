extends Node3D
## The playable town and the northern field share a World3D. The city has no separate UI or clock.
const LOOK=preload("res://art/world/aincrad/film_look.tres")
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const Art=preload("res://scripts/world/art.gd")
const Lookout=preload("res://scripts/world/aincrad/lookout.gd")
const Lake=preload("res://scripts/world/aincrad/lake.gd")
const Face=preload("res://art/fonts/NotoSansCJKsc-Regular.otf")
const ROOT:="res://art/world/aincrad/"
const SURFACE=preload("res://shaders/aincrad_surface.gdshader")
const MASONRY=preload("res://shaders/aincrad_masonry.gdshader")
const WOVEN=preload("res://shaders/aincrad_woven.gdshader")
const PLAZA:=Vector3(.2,.09,348.16)
const FIELD:=Vector3(.2,.09,11.4)
const HOST:=Vector3(0.,.019,336.76)
const PORTAL_RADIUS:=3.65
const PERCH:=Vector3(2.28,.031,344.56)
var town:Node3D
# On the ground the walls hide the upper wards. Above the eaves keep the whole
# city silhouette together and restore the original mesh ranges on descent.
var rooflines:Array[GeometryInstance3D]=[]
var street_ranges:=PackedFloat32Array()
var over_town:=false
var disc:Node3D
var country:Node3D
var pasture:=preload("res://scripts/world/aincrad/pasture.gd").new()
var woodland:=preload("res://scripts/world/aincrad/woodland.gd").new()
var observation:=Lookout.new()
var outside:=false
var shallows:Lake
var reflection:=preload("res://scripts/world/aincrad/lake_reflection.gd").new()
var crystal:MeshInstance3D
var beryl:ShaderMaterial
var prism_light:=OmniLight3D.new()
var motes:=MultiMeshInstance3D.new()
var environment_parts:Array[ShaderMaterial]=[]
var stall_surfaces:Array[ShaderMaterial]=[]
var last_fill:=Vector3.INF
var posts:Array[Dictionary]=[]
var last_time:=-1.
var cooldown:=.0
var mobile:=false
var saved_lod:=1.
var valley_visible:=true
var field_visible:=true
var scenery:Node3D
var saved_occlusion:=false
var saved_ssr:=false
var saved_steps:=64
var saved_tolerance:=.5
var saved_agx:=Vector2(16.29,1.25)
var saved_shadows:=76.
var saved_orientation:=Vector3.ZERO

func populate(game) -> void:
	name="Floor01"
	mobile=game.xr_active() or RenderingServer.get_current_rendering_method()=="mobile"
	disc=(load(ROOT+"disc.scn") as PackedScene).instantiate()
	add_child(disc)
	town=(load(ROOT+"forum.scn") as PackedScene).instantiate()
	add_child(town)
	country=(load(ROOT+"prairie.scn") as PackedScene).instantiate()
	add_child(country)
	add_child(pasture)
	pasture.create(mobile)
	add_child(woodland)
	if country.has_meta("wood_0_0"):woodland.create(country,mobile)
	add_child(observation)
	observation.setup()
	shallows=Lake.new(disc.get_node("Lake").material_override)
	game.land.river.lake=shallows
	scenery=game.land.get_node("WindwardScenery")
	for mat in pasture.grass:LOOK.apply_material(mat)
	_track(disc)
	for mat in environment_parts:
		if mat.shader==preload("res://shaders/aincrad_floor.gdshader"):LOOK.north_gate(game,mat)
	_track(country)
	_track(town)
	_light_crystal()
	LOOK.stall(town,mobile)
	_register("北门原野",Geo.START,FIELD)
	_register("转移门广场",Vector3(4.22,0.,11.39),PLAZA,true)
	_routes()
	_swift(game)
	game.guests.position=HOST
	# Initial VR-only grass tracks the user's first real head pose; the garden is hidden on entry.
	game.land.seedlings.position=HOST
	game.player.max_extent=9800.
	saved_occlusion=game.get_viewport().use_occlusion_culling
	saved_ssr=game.environment.ssr_enabled
	saved_steps=game.environment.ssr_max_steps
	saved_tolerance=game.environment.ssr_depth_tolerance
	saved_lod=game.get_viewport().mesh_lod_threshold
	saved_agx=Vector2(game.environment.tonemap_agx_white,game.environment.tonemap_agx_contrast)
	saved_shadows=game.sun.directional_shadow_max_distance
	saved_orientation=game.sun.rotation
	LOOK.install(game,mobile)
	apply_picture(game)
	game.vista.position=Vector3(-6.5,3.01,351.1)
	game.vista.look_at(Vector3(-1.39,3.81,332.1))
	game.keep.lens.far=1450.
	game.player.pitch=.071
	game.player.update_camera(0.)
	game.flight.bird.global_position=game.flight.view(game)*Vector3(.14,-.135,-.62)
	game.sky_material.set_shader_parameter("floor_one",true)
	visible_sets(game)

func _light_crystal() -> void:
	# The socket light and airborne salt from plaza.py share the crystal's motion and clock.
	crystal.add_child(prism_light)
	prism_light.position=Vector3(0,-1.87,.13)
	prism_light.light_color=Color("#64eaff")
	prism_light.light_energy=6.
	prism_light.omni_range=4.7
	prism_light.light_specular=.56
	prism_light.distance_fade_enabled=true
	prism_light.distance_fade_begin=24.
	prism_light.distance_fade_length=9.
	var stream:=MultiMesh.new()
	stream.transform_format=MultiMesh.TRANSFORM_3D
	stream.mesh=QuadMesh.new()
	stream.instance_count=109
	for i in stream.instance_count:stream.set_instance_transform(i,Transform3D.IDENTITY)
	stream.custom_aabb=AABB(Vector3(-2.5,-3.,-2.5),Vector3(5.,5.7,5.))
	motes.multimesh=stream
	motes.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var salt:=ShaderMaterial.new()
	salt.shader=preload("res://shaders/aincrad_salt.gdshader")
	motes.material_override=salt
	motes.visibility_range_end=43.
	crystal.add_child(motes)
	environment_parts.append(salt)

func apply_picture(game) -> void:
	var picture=game.picture
	game.sky_material.set_shader_parameter("morning_light",picture.on("sun") and game.paint_style==2)
	if beryl:beryl.set_shader_parameter("luminous",picture.on("crystal"))
	prism_light.visible=picture.on("crystal")
	motes.visible=picture.on("crystal")
	for mat in environment_parts:
		if mat.shader==preload("res://shaders/aincrad_floor.gdshader"):
			mat.set_shader_parameter("wet_roughness",.345 if picture.on("sun") else LOOK.wet_roughness)
	if observation.air:observation.air.set_shader_parameter("fine_clouds",picture.on("cloud"))
	for mat in stall_surfaces:
		mat.set_shader_parameter("fine_produce",picture.on("surface"))
		mat.set_shader_parameter("sky_occlusion",picture.on("sky"))
	for light in town.get_children():
		if light is SpotLight3D:light.visible=picture.on("lamps")
	last_fill=Vector3.INF

func update_fill(game) -> void:
	# The cabin owns the environment while aboard. Pick up the current grade on return.
	var contrast:float=LOOK.mobile_contrast if mobile else LOOK.print_contrast
	if game.picture.on("grade") and game.paint_style==2:contrast+=.17
	if not is_equal_approx(game.environment.tonemap_agx_contrast,contrast):
		game.environment.tonemap_agx_contrast=contrast
	var illumination:=Vector3.ZERO if game.picture.on("sky") else -Vector3.ONE
	if game.picture.on("bounce"):
		var sky:Color=game.environment.ambient_light_color.srgb_to_linear()
		illumination=Vector3(sky.r,sky.g,sky.b)*game.environment.ambient_light_energy
	if illumination==last_fill:return
	last_fill=illumination
	for mat in stall_surfaces:mat.set_shader_parameter("stall_fill",illumination)

func _exit_tree() -> void:
	reflection.stop()

func _track(set_piece:Node) -> void:
	# The lake mirror clips the country and disc. Only the town and exterior
	# can omit that test. Keep the source materials shared by the packed scene intact.
	var solids:Dictionary={}
	for part:GeometryInstance3D in set_piece.find_children("*","GeometryInstance3D",true,false):
		if part.get_meta("role","")=="crystal":
			crystal=part as MeshInstance3D
			beryl=ShaderMaterial.new()
			beryl.shader=preload("res://shaders/aincrad_prism.gdshader")
			beryl.set_shader_parameter("court",preload("res://art/world/aincrad/court_probe.res"))
			crystal.material_override=beryl
		var surface:=part.material_override as ShaderMaterial
		if surface and surface.shader==SURFACE and (set_piece==town or set_piece==observation.castle):
			var variant:=_solid_shader(part.get_meta("role",""),surface.get_shader_parameter("kind"))
			if variant:
				if not solids.has(surface):
					var solid:=surface.duplicate() as ShaderMaterial
					solid.shader=variant
					solids[surface]=solid
				surface=solids[surface]
				part.material_override=surface
		if surface and not environment_parts.has(surface):
			environment_parts.append(surface)
			LOOK.apply_material(surface)
			surface.set_shader_parameter("mobile",mobile)
			if surface.shader in [SURFACE,MASONRY,WOVEN]:
				LOOK.map_weather(surface,town.get_meta("layers"))
				if set_piece==town and surface.get_shader_parameter("kind") in [0,8]:
					surface.set_shader_parameter("stall_transport",preload("res://art/world/aincrad/stall_transport.res"))
					stall_surfaces.append(surface)
		if mobile:
			var tag:String=part.get_meta("role","")
			if tag=="produce":part.visibility_range_end=20.4
			if tag in ["trees","outskirts","market","district","highstreet","abbey","plaza"]:part.lod_bias*=.596
			if tag in ["market","garden","traveller","trees","district","highstreet","outskirts"]:
				part.visibility_range_end*=.674
			if tag in ["canopy","undergrowth","tolbana"]:part.visibility_range_end*=.739
			if tag in ["garden","traveller","outskirts","market"]:
				part.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF

		if set_piece==town and part.get_meta("role","") in ["plaza","perimeter","abbey","district","outskirts","highstreet","crystal","trees"]:
			rooflines.append(part)
			street_ranges.append(part.visibility_range_end)

static func _solid_shader(role:String,kind:int) -> Shader:
	# The market and garden also contain alpha-cut flowers using kind 0.
	# Unknown roles and materials keep the general two-sided cutout shader.
	if kind==0 and role in ["plaza","abbey","highstreet","district","outskirts","perimeter",
			"floorband","outerwall","keel","buttress","sky_pier","crown"]:return MASONRY
	if kind==8 and role=="produce":return MASONRY
	if kind==2 and role=="traveller":return WOVEN
	if kind in [3,4] and role in ["plaza","market","highstreet"]:return WOVEN
	return null

func roof_view(game,eye:Vector3) -> void:
	var above:bool=not outside and eye.y>(11.2 if over_town else 15.4) and Vector2(eye.x,eye.z-323.).length_squared()<(820.*820. if over_town else 760.*760.)
	if above!=over_town:
		over_town=above
		for index in rooflines.size():
			var node:=rooflines[index]
			var normal:float=street_ranges[index]
			var horizon:float=LOOK.aerial_range_mobile if mobile else LOOK.aerial_range
			if node.get_meta("role")=="trees":horizon*=.61
			node.visibility_range_end=maxf(horizon,normal) if above else normal
	# Returning from a side trip reinstalls the base shadow settings. Reapply
	# when the observer is aloft even if the previous camera was there too.
	var extent:float=LOOK.shadows_mobile if mobile else LOOK.shadows_pc
	if above:extent=LOOK.aerial_shadow_mobile if mobile else LOOK.aerial_shadow
	if not is_equal_approx(game.sun.directional_shadow_max_distance,extent):
		game.sun.directional_shadow_max_distance=extent

func _swift(game) -> void:
	# The single existing swift roosts beside the crystal when the fire is in the palm.
	# Calling it and the companion toggle both move exactly the same articulated bird.
	var post:=StaticBody3D.new()
	post.name="LanternRoost"
	post.position=PERCH
	post.collision_mask=0
	add_child(post)
	var wood:=Art.material(Color("#694734"),.11)
	var iron:=Art.material(Color("#4d5152"),.69)
	var brass:=Art.material(Color("#b78951"),.72)
	Art.spindle(post,Vector3.UP*.093,.157,.229,.186,iron,9)
	Art.spindle(post,Vector3.UP*.708,.067,.103,1.146,wood,9)
	Art.spindle(post,Vector3.UP*1.174,.087,.103,.135,brass,9)
	Art.rod(post,Vector3(-.266,1.291,.0),Vector3(.269,1.291,.0),.039,.039,wood,10)
	Art.rod(post,Vector3(.0,.96,.0),Vector3(-.211,1.28,.0),.021,.02,iron,6)
	for side in [-1.,1.]:
		Art.rod(post,Vector3(.0,.141,.0),Vector3(.149*side,.053,.0),.03,.07,brass)
		Art.gem(post,Vector3(.262*side,1.291,.0),Vector3(.036,.054,.053),brass)
	var block:=CollisionShape3D.new()
	var spindle:=CylinderShape3D.new()
	spindle.height=1.31
	spindle.radius=.137
	block.shape=spindle
	block.position.y=.653
	post.add_child(block)
	var branch:=Node3D.new()
	branch.name="LanternSwift"
	post.add_child(branch)
	branch.position=Vector3(-.146,1.398,.0)
	branch.rotation.y=-.561
	game.flight.day_roost=branch
	game.flight.arrival_roost=Vector3(-1.82,1.239,342.81)
	game.flight.companion(game.flight.fire_first)

func near_swift(game) -> bool:
	return game.place=="meadow" and game.mode=="play" and game.flight.fire_first and game.flight.phase!=game.flight.Phase.FLIGHT and game.flight.free_hand(game,true) and not game.keep.engaged() and game.player.position.distance_to(PERCH)<1.969

func _routes() -> void:
	# The central crystal keeps its own action. The smaller stones along the west
	# arc can be selected by approaching, using the same input as the way home.
	var stops:=[
		["浅草坡",Vector2(-73.18,-197.62),Vector2(-45.,-239.),.029],
		["林间遗迹",Vector2(-741.23,-1042.),Vector2(-736.,-1057.),.107],
		["东北湖畔",Vector2(854.,-1430.),Vector2(904.,-1489.),-.046],
		["托尔巴纳",Vector2(-186.,-8972.),Vector2(-123.,-9109.),.107],
		["迷宫入口",Vector2(0.,-9120.),Vector2(.0,-9153.),.426]]
	for i in stops.size():
		var row:Array=stops[i]
		var arch:=Vector3(-12.8+.244*pow(i-2.,2.),0.,346.-4.19*i)
		var focus:Vector2=row[2]-row[1]
		_register(row[0],arch,Geo.ground(row[1],.117),true,atan2(-focus.x,-focus.y),row[3])
		_register("转移门广场",Geo.ground(row[1]+Vector2(-2.84,1.21)),PLAZA,true)
	_register("东街市集",Vector3(12.,0.,330.91),Vector3(61.,.094,334.),true,-PI*.5,.031)
	_register("转移门广场",Vector3(59.,0.,332.03),PLAZA,true)
	_register("云海仰望",Vector3(-8.69,0.,325.1),Geo.BELOW+Vector3.UP*.1,true,_bearing(Geo.BELOW),.314)
	_register("百层俯瞰",Vector3(-4.36,0.,322.46),Geo.ABOVE+Vector3.UP*.1,true,_bearing(Geo.ABOVE),-.585)
	for base in [Geo.BELOW,Geo.ABOVE]:
		var toward:Vector3=Geo.OUTSIDE-base
		toward.y=0.
		toward=toward.normalized()
		var side:Vector3=toward.cross(Vector3.UP)
		var other:Vector3=Geo.BELOW if base==Geo.ABOVE else Geo.ABOVE
		_register("转移门广场",base-side*3.23-toward*1.1,PLAZA,true)
		_register("百层俯瞰" if base==Geo.BELOW else "云海仰望",base+side*3.23-toward*1.1,
			other+Vector3.UP*.1,true,_bearing(other),-.585 if base==Geo.BELOW else .314)

func _bearing(at:Vector3) -> float:
	var v:=Geo.OUTSIDE-at
	return atan2(-v.x,-v.z)

func _register(label:String,base:Vector3,destination:Vector3,small:=false,yaw:=.0,pitch:=.071) -> void:
	var marker:=Node3D.new()
	add_child(marker)
	marker.position=base
	marker.name="Station%02d"%posts.size()
	if small:
		var slate:=Art.material(Color("#495350"),.48)
		var brass:=Art.material(Color("#c39a5c"),.66)
		var light:=Art.material(Color("#58d3df"),.32,.82)
		Art.spindle(marker,Vector3.UP*.119,.48,.561,.24,slate,12)
		Art.spindle(marker,Vector3.UP*.261,.392,.48,.054,brass,12)
		Art.spindle(marker,Vector3.UP*.685,.14,.236,.815,slate,8)
		Art.spindle(marker,Vector3.UP*1.076,.23,.194,.091,brass,8)
		Art.gem(marker,Vector3.UP*1.523,Vector3(.249,.34,.249),light,8)
		var body:=StaticBody3D.new()
		var col:=CollisionShape3D.new()
		var shape:=CylinderShape3D.new()
		shape.height=1.82
		shape.radius=.389
		col.shape=shape
		col.position.y=.91
		body.add_child(col)
		marker.add_child(body)
		var sign:=MeshInstance3D.new()
		var type:=TextMesh.new()
		type.text=label
		type.font=Face
		type.font_size=64
		type.pixel_size=.0021
		type.depth=.031
		type.curve_step=3.
		sign.mesh=type
		sign.position.y=2.12
		sign.material_override=Art.material(Color("#fff3cb"),0.,.29)
		sign.visibility_range_end=20.
		sign.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		marker.add_child(sign)
	posts.append({"label":label,"base":base,"target":destination,"marker":marker,"yaw":yaw,"pitch":pitch})

func near_station(game) -> int:
	if cooldown>0. or game.place!="meadow" or game.mode!="play" or game.held or game.time_stopped or game.cleave_mode or game.rite.running() or game.keep.engaged() or game.keep.cabin.aboard() or game.trial.active() or game.dance.playing():return -1
	var best:=-1
	var shortest:=INF
	for i in posts.size():
		var d:float=game.player.position.distance_to(posts[i].base)
		if d<shortest and d<(PORTAL_RADIUS if i==0 else 2.28):
			best=i
			shortest=d
	return best

func transit(game,index:int) -> bool:
	if index<0 or index!=near_station(game):return false
	var post:Dictionary=posts[index]
	cooldown=.61
	game.cancel_cast()
	game.guests.touching.clear()
	game.flight.let_go()
	game.link.stop()
	game.player.position=post.target
	if not game.xr_active():
		game.player.rotation.y=post.yaw
		game.player.pitch=post.pitch
	set_region(game)
	game.player.velocity=Vector3.ZERO
	game.player.shake=0.
	game.player.dash=0.
	game.player.jump_requested=false
	game.player.avatar.rig.reset_fabric()
	game.player.update_camera(0.)
	var eye:Transform3D=game.flight.view(game)
	if not game.flight.in_hearth:
		game.flight.phase=game.flight.Phase.HOVER
		game.flight.bird.global_position=eye*Vector3(-.23,-.13,-.59)
	game.sound.cue(game.sound.SEED,game.player.position,true)
	game.link.words.say(post.label,eye,2.1)
	game.note("已到达"+str(post.label))
	return true

func weather(game) -> void:
	var t:float=game.land.weather_time
	if t==last_time:return
	last_time=t
	observation.clock(t)
	if crystal:
		crystal.rotation.y=.1032*t
		crystal.position.y=3.37+.087*sin(1.032*t)
	for mat in environment_parts:mat.set_shader_parameter("world_time",t)

func set_region(game) -> void:
	var requested:=Geo.on_deck(game.player.position)
	if requested:
		var loaded:=observation.castle!=null
		observation.open(mobile)
		if not loaded:
			_track(observation.castle)
			LOOK.apply_material(observation.air)
			observation.air.set_shader_parameter("fine_clouds",game.picture.on("cloud"))
		observation.get_node("Upper").visible=Geo.deck(game.player.position)==Geo.ABOVE
		observation.get_node("Lower").visible=Geo.deck(game.player.position)==Geo.BELOW
		observation.clock(game.land.weather_time)
	else:observation.visible=false
	outside=requested
	disc.visible=not outside
	country.visible=not outside
	town.visible=not outside
	pasture.update(game)
	game.sky_material.set_shader_parameter("floor_one",not outside)
	game.sky_material.set_shader_parameter("outer_shell",outside)
	game._meadow_light()
	visible_sets(game)

func visible_sets(game) -> void:
	# Only draw the independent moving machinery and trial construction on
	# the north side of the wall. Keep their physics and histories live.
	var camera:=game.get_viewport().get_camera_3d() as Camera3D
	var eye:Vector3=camera.global_position if camera else game.player.position
	roof_view(game,eye)
	var xz:=Vector2(eye.x,eye.z)
	var in_air:bool=game.keep.engaged() or game.keep.cabin.aboard() or eye.y>15.4
	var north:bool=not outside and (in_air or xz.length()<(302. if valley_visible else 279.))
	if north!=valley_visible:
		game.keep.visible=north
		game.ruins.visible=north
		scenery.visible=north
		valley_visible=north
	# The long field starts on the far side of an opaque curtain wall. This
	# low-level test leaves every airborne view and all field cameras intact.
	var through_gate:bool=not outside and (in_air or xz.distance_to(Vector2(0.,534.))>(236. if field_visible else 256.))
	if country.visible!=through_gate:country.visible=through_gate
	field_visible=through_gate
	woodland.refresh(eye,through_gate and not game.keep.cabin.aboard())

func step(game,dt:float) -> void:
	if game.place!="meadow" or game.mode!="play":return
	visible_sets(game)
	if not game.time_stopped:cooldown=maxf(.0,cooldown-dt)
	pasture.update(game)
	var eye:Vector3=game.xr.head.global_position if game.xr_active() else game.player.camera.global_position
	for p in posts:
		var offset:Vector3=eye-p.base
		if offset.length_squared()>280. or offset.x*offset.x+offset.z*offset.z<.006:continue
		p.marker.rotation.y=atan2(offset.x,offset.z)
	var pos:Vector3=game.player.position
	if Geo.on_deck(pos)!=outside:set_region(game)
	if outside:
		var anchor:=Geo.deck_center(Geo.deck(pos))
		var off:=Vector2(pos.x-anchor.x,pos.z-anchor.z)
		if off.length()>Geo.DECK_RADIUS-.54:
			off=off.limit_length(Geo.DECK_RADIUS-.54)
			game.player.position.x=anchor.x+off.x
			game.player.position.z=anchor.z+off.y
		if pos.y<anchor.y-1.11:
			game.player.position=anchor+Vector3.UP*.09
			game.player.velocity=Vector3.ZERO
		return
	if pos.y< -8.:
		game.player.position=PLAZA
		game.player.velocity=Vector3.ZERO
		return
	var flat:=Vector2(pos.x,pos.z)
	if pos.z>453. and absf(pos.x)<507.:
		game.player.position.z=minf(pos.z,532.63)
	elif flat.distance_to(Geo.CENTRE)>Geo.RADIUS-Geo.CLEAR_RIM:
		var rim:=Geo.CENTRE+(flat-Geo.CENTRE).normalized()*(Geo.RADIUS-Geo.CLEAR_RIM)
		game.player.position.x=rim.x
		game.player.position.z=rim.y

