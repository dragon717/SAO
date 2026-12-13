extends "res://scripts/world/excursion.gd"
## The tide line is its own playable region. A change of seat never
## advances the clock or repositions the train. The route is saved by time.
const Haven=preload("res://scripts/world/coast/haven.gd")
const Track=preload("res://scripts/world/coast/route.gd")
const Local=preload("res://scripts/world/coast/local_train.gd")
const SEA:=Track.WATER
var haven:=Haven.new()
var track:=Track.new()
var train:=Local.new()
var sea:=ShaderMaterial.new()
var evening:=.0
var dusk:=false
var ripple:=Vector4.ZERO
var bearing:=0.
var last_board:=-9.
var ride_yaw:=0.
var water_clock:=0.
var next_whistle:=0.
var sea_mesh:MeshInstance3D
const Dive=preload("res://scripts/world/coast/understory.gd")
var reef:Dive
var initial_reef:Dictionary={}

func generate() -> void:
	rng.seed=2049
	image.fill(Color.BLACK)
	texture=ImageTexture.create_from_image(image)
	track.build(self)
	haven.make(self,texture)
	add_child(train)
	train.build(track)
	var plane:=PlaneMesh.new()
	plane.size=Vector2(895.,810.)
	plane.subdivide_width=249
	plane.subdivide_depth=225
	sea.shader=preload("res://shaders/coast/sea.gdshader")
	sea.set_shader_parameter("sky_map",preload("res://art/world/updraft.png"))
	sea.set_shader_parameter("foam",Haven.FIELD)
	sea.set_shader_parameter("bathymetry",haven.bathymetry)
	sea.set_shader_parameter("spans",track.texture)
	sea.set_shader_parameter("chart_start",Track.ORIGIN)
	sea.set_shader_parameter("chart_size",Track.BOUNDS)
	sea.set_shader_parameter("extent",track.length)
	sea_mesh=Art.model(self,plane,Vector3(84.,SEA,-34.),sea)
	sea_mesh.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	sea_mesh.extra_cull_margin=1.
	_update_sea()

func _update_sea() -> void:
	haven.pose(train,evening)
	sea.set_shader_parameter("train_at",train.station)
	sea.set_shader_parameter("sunset",evening)
	sea.set_shader_parameter("clock",water_clock)
	sea.set_shader_parameter("impact",ripple)

func player_start() -> Vector3:
	return Vector3(-3.91,1.137,4.59)

func _light(game) -> void:
	game.sky_material.set_shader_parameter("evening",evening)
	game.environment.fog_density=lerpf(.0026,.0041,evening)
	game.environment.fog_sky_affect=.036
	game.environment.fog_light_color=Color("#afdaef").lerp(Color("#ffbb81"),evening)
	game.environment.ambient_light_color=Color("#d0e6ff").lerp(Color("#ceaff5"),evening)
	game.environment.ambient_light_energy=.584
	game.sun.light_color=Color("#fff4ce").lerp(Color("#ff9959"),evening)
	game.sun.rotation_degrees=Vector3(lerpf(-44.,-15.,evening),41.,0.)
	game.sun.light_energy=lerpf(1.15,.92,evening)*(1.-.5*game.spell_shadow)

func embark(game) -> void:
	game.player.max_extent=300.
	game.player.camera.far=435.
	game.sky_material.set_shader_parameter("maritime",1.)
	_light(game)

func depart(game) -> void:
	if diving(): surface(game)
	if train.riding: alight(game)
	game.player.max_extent=52.
	game.player.camera.far=245.
	game.sky_material.set_shader_parameter("maritime",0.)
	game.environment.fog_sky_affect=.12
	game.sun.rotation_degrees=Vector3(-49,-37,0)

func floor_level(p:Vector3) -> float:
	if diving(): return SEA-19.
	if absf(p.x+4.43)<2.81 and absf(p.z)<16.: return 1.08
	if absf(p.x)<3. and absf(p.z)<29.: return .15
	return maxf(SEA,Haven.elevation(Vector2(p.x,p.z)))

func splash(p:Vector3,strength:float) -> void:
	if diving(): reef.kelp.disturb(p,4.7,.4+strength)
	ripple=Vector4(p.x,p.z,0.,minf(.51,strength*.45))

func _at_platform(p:Vector3) -> bool:
	return absf(p.x+4.22)<3.72 and absf(p.z)<16.15 and p.y>.5

func prompt(game) -> String:
	if diving(): return ""
	if train.riding: return "下车回站"
	if _at_platform(game.player.position):
		if train.stopped>1.: return "上车 · 澜屿环线"
		return "候车至下一班"
	return "返回海岸小站" if game.player.position.y<SEA+.19 else ""

func _seat(game) -> void:
	var tr:Transform3D=train.cars[0].global_transform
	var yaw:=atan2(tr.basis.z.x,tr.basis.z.z)
	var step_yaw:=wrapf(yaw-bearing,-PI,PI)
	# The passenger chooses where to look. Follow the coach's slow yaw
	# only. Never inject wheel vibration, roll, or pitch into a headset.
	var point:Vector3=tr*train.seats[train.seat]
	if game.xr_active():
		var eye:Vector3=game.xr.head.global_position-game.player.global_position
		point-=Vector3(eye.x,0,eye.z)
		var carriage_floor:float=track.point(train.station+Local.SEPARATION).y
		point.y=carriage_floor+1.065+clampf(1.43-eye.y,-.18,.31)
	game.player.global_position=point
	game.player.rotation.y+=step_yaw
	bearing=yaw
	game.player.velocity=Vector3.ZERO
	game.player.update_camera(.0)
	game.player.first_hand.visible=game.held and not game.xr_active()

func board(game) -> void:
	game.cancel_cast()
	last_board=train.clock
	train.riding=true
	for interior in train.cabins: interior.show()
	train.seat=0
	train.old_yaw=game.player.rotation.y
	ride_yaw=game.player.pitch
	train.view_restore=game.player.third_person
	game.player.set_view(false)
	game.player.rotation.y=train.angles[0] if not game.xr_active() else train.old_yaw
	game.player.pitch=-.18
	bearing=0.
	game.player.jump_requested=false
	game.player.dash=0.
	train.stopped=minf(train.stopped,1.75)
	train.present()
	_seat(game)
	game.sound.field.hit(&"glass",train.chime.global_position,-21.,1.08)
	game.note("已入座 · 望向窗外" if game.xr_active() else "已入座 · V 换座    T 夕照    E 回站")

func alight(game) -> void:
	if not train.riding: return
	train.riding=false
	game.player.position=player_start()
	game.player.rotation.y=train.old_yaw
	game.player.pitch=ride_yaw
	game.player.set_view(train.view_restore if not game.xr_active() else false)
	if game.xr_active(): game.player.first_hand.hide()
	game.player.velocity=Vector3.ZERO
	train.present()

func diving() -> bool: return reef!=null and reef.swimming

func toggle_dive(game) -> void:
	if game.time_stopped or game.cleave_mode: return
	game.cancel_cast()
	if diving():
		surface(game)
		return
	if train.riding: alight(game)
	if not reef:
		reef=Dive.new()
		add_child(reef)
		reef.setup()
		for material in reef.schools:game.appearance.register_body(material)
		initial_reef=reef.state()
	for part in get_children():
		if part is Node3D and part!=reef: part.hide()
	game.ruins.hide()
	reef.enter(game)

func surface(game) -> void:
	if not diving(): return
	reef.leave(game)
	for part in get_children():
		if part is Node3D and part!=reef: part.show()
	game.ruins.show()
	_light(game)

func return_station(game) -> void:
	surface(game)
	alight(game)
	game.player.position=player_start()
	game.player.velocity=Vector3.ZERO

func action(game) -> bool:
	if game.time_stopped or game.held or game.cleave_mode: return false
	if train.riding:
		alight(game)
		game.note("回到风见海岸")
	elif _at_platform(game.player.position):
		if train.stopped<=1.:
			train.station=0.
			train.speed=0.
			train.stopped=Local.BOARDING
			train.present()
			game.note("电车已到站")
			game.sound.field.hit(&"glass",game.player.position,-14.,.91)
		else: board(game)
	elif game.player.position.y<SEA+.19:
		game.player.position=player_start()
		game.player.velocity=Vector3.ZERO
	else: return false
	return true

func controls_motion() -> bool: return train.riding or diving()
func auxiliary(_game) -> void:
	dusk=not dusk

func handle_key(key:int,game) -> bool:
	if key==KEY_K:
		toggle_dive(game)
		return true
	if diving() and key in [KEY_SPACE,KEY_SHIFT,KEY_V,KEY_C]: return true
	if key==KEY_T:
		auxiliary(game)
		return true
	if not train.riding: return false
	if key==KEY_V:
		train.seat=(train.seat+1)%train.seats.size()
		if not game.xr_active():
			game.player.rotation.y=bearing+train.angles[train.seat]
			game.player.pitch=-.18 if train.seat!=1 else -.049
		_seat(game)
	return key in [KEY_V,KEY_SPACE,KEY_SHIFT]

func step(game,dt:float) -> void:
	var last:float=train.station
	var before:=train.stopped
	var chime:float=sin(train.clock*3.336)+sin(train.clock*1.08)
	train.advance(dt)
	water_clock+=dt
	ripple.z+=dt
	ripple.w=move_toward(ripple.w,0.,dt*.28)
	evening=move_toward(evening,float(dusk),dt*.28)
	if before>0. and train.stopped<=0.: game.sound.field.hit(&"glass",train.cars[0].position,-15.,.75,7.)
	if int(last/7.8)!=int(train.station/7.8) and train.speed>1.:
		game.sound.field.hit(&"joint",train.cars[0].global_position,-9.,.84+.24*train.speed/Local.SPEED,6.1)
	if diving():
		reef.advance(game,dt)
	elif train.riding:
		_seat(game)
		if chime>1.38 and train.clock>next_whistle:
			game.sound.field.hit(&"glass",train.chime.global_position,-24.,.92+.12*cos(train.clock*4.))
			next_whistle=train.clock+2.8
		if train.stopped==Local.BOARDING and before==0.:
			alight(game)
			game.note("绕海一周 · 风见海岸到了")
	else:
		var p:Vector3=game.player.position
		for car in train.cars:
			var local:=car.to_local(p)
			if absf(local.x)<1.754 and absf(local.z)<7.06 and local.y>-.25 and local.y<3.74:
				local.x=1.779 if local.x>0. else -1.779
				game.player.position=car.to_global(local)
			cabins_visible(car,p)
		if p.y<SEA-1.:
			game.player.position=player_start()
			game.player.velocity=Vector3.ZERO
			game.note("潮水把你送回站台")
	if not diving(): _light(game)
	_update_sea()

func cabins_visible(car:Node3D,point:Vector3) -> void:
	var i:=train.cars.find(car)
	train.cabins[i].visible=point.distance_squared_to(car.position)<1250.

func capture_region() -> Dictionary:
	return {"dive":reef.state() if diving() else {},"train":train.snapshot(),"clock":water_clock,"dusk":dusk,"evening":evening,"ripple":ripple}

func restore_region(data:Dictionary) -> void:
	train.restore(data.train)
	if reef: reef.rewind(initial_reef if data.dive.is_empty() else data.dive)
	water_clock=data.clock
	dusk=data.dusk
	evening=data.evening
	ripple=data.ripple
	next_whistle=train.clock+2.81
	_update_sea()
