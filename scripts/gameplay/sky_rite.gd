extends Node3D
## 云海归一. Water gives the ink its first drop. Wind takes the body up
## in separate gusts. Only a final, deliberate stroke draws down the clouds.
## The input sequence is live. The downstream weather is world history.
const SkyStage=preload("res://scripts/world/cloud_stage.gd")
enum Step { IDLE, DEW, LIFT, CLOUD, ORBIT, STROKE }
const TITLES:=["","聚露","乘风","穿云","落笔"]
const ACTIONS:=["","引风离地","借第二阵风","冲出云顶","合上最后一笔"]
const HEIGHTS:=[0.,0.,9.,23.,72.]
const DURATIONS:=[0.,1.16,1.42,1.61,1.92]
const WINDOW:=3.2
const BUFFER:=.5
const RETRY:=1.28
const BREAK:=1.5072
const POWER_STEPS:=[30,65,100]
var projection:Dictionary
const FRONT_RANGE:=54.
# Strength is snapshotted at the last input, independent of water supply.
# It never reads the player's remaining magic points.
var magic_power:=100
var cast_power:=100
var fixed_view:=Transform3D.IDENTITY
var fixed:=false
var emission_axis:=Vector3.UP
var cached_fov:=72.
var stroke_actor:=Vector3.ZERO

func adjust(direction:int) -> void:
	if releasing(): return
	magic_power=POWER_STEPS[posmod(POWER_STEPS.find(magic_power)+direction,POWER_STEPS.size())]

func intensity() -> float: return clampf((cast_power-30.)/70.,0.,1.)

func crossing_time() -> float: return (projection.sweep_ms/1000.)*lerpf(3.,1.,intensity())

func hush() -> float: return (projection.hush_ms/1000.)*lerpf(.297,1.,intensity())

func radial_fraction() -> float:
	if not releasing(): return 0.
	var u:=maxf(.0,(age-BREAK)/crossing_time())
	# Resolve the first few metres instead of jumping directly to a screen
	# full of land. The rim then accelerates beyond the limb of the planet.
	return minf(2.3,u*(.48+.52*u))

func _compose(game) -> void:
	# Lock an oblique three-quarter view behind the occluding bank. A level
	# head-tracked view always takes precedence in XR.
	if game.xr_active():
		emission_axis=Vector3.UP
		return
	var cam:Camera3D=game.player.camera
	cached_fov=cam.fov
	var across:=takeoff_heading.cross(Vector3.UP)
	var away:Vector3=(takeoff_heading*.69+across*.724).normalized()
	var frame:=Basis.looking_at(-away,Vector3.UP)*Basis(Vector3.RIGHT,-1.117)*Basis(Vector3.BACK,deg_to_rad(projection.roll*.1))
	var size:=cam.get_viewport().get_visible_rect().size
	var spread:=tan(deg_to_rad(projection.fov)*.5)
	var ray:=frame*Vector3((float(projection.caster_x)*.002-1.)*spread*size.x/size.y,(1.-float(projection.caster_y)*.002)*spread,-1.)
	stroke_actor=anchor+Vector3.UP*(HEIGHTS[Step.ORBIT]+1.095)
	var origin:=stroke_actor-ray*9.83
	fixed_view=Transform3D(frame,origin)
	fixed=true
	cam.h_offset=0.
	cam.v_offset=0.
	# The nib's world-space projection on the spherical shell. All rays in
	# both captures use this one immutable centre, even as the pose changes.
	var c:=origin-stage_world.globe.global_position
	var d:=ray.normalized()
	var b:=-c.dot(d)
	var hit:=b-sqrt(maxf(0.,b*b-c.length_squared()+108.*108.))
	emission_axis=(c+d*hit).normalized()
	game.player.avatar.show()
	game.player.first_hand.hide()

func _unpin(game) -> void:
	if not fixed: return
	fixed=false
	game.player.avatar.end_wind()
	game.player.camera.fov=cached_fov
	game.player.avatar.visible=game.player.third_person
	game.player.first_hand.visible=not game.player.third_person and not game.xr_active()

const IMPACT:=8.48
const RETURN:=9.62
const REBUILD:=46.
const RAIN_TIME:=5.
const NEEDED:=.23
var stage:=Step.IDLE
var anchor:=Vector3.ZERO
var ground_target:=Vector3.ZERO
var old_pitch:=0.
var takeoff_heading:=Vector3.FORWARD
var age:=0.
var cue_opens:=0.
var buffered:=false
var attempts:=0
var confirmations:=0
var before_turn:=0.
var move_pitch:=false
var wind:=0.
var flow:=0.
var moisture:=0.
var sky_water:=1.
var rain:=0.
var rain_origin:=Vector3.ZERO
var stage_world:SkyStage
var _old_layer:=false
var _start_sky:=1.
var _check_clock:=0.
var _prompted:=false

func running() -> bool: return stage!=Step.IDLE
func releasing() -> bool: return stage==Step.STROKE
func can_press() -> bool: return running() and not releasing() and age>=cue_opens and age<=cue_opens+WINDOW
func fraction() -> float: return clampf((age-cue_opens)/WINDOW,0.,1.)
func timing() -> float: return clampf(age/DURATIONS[stage],0.,1.) if running() and not releasing() else 0.
func can_start() -> bool: return moisture>=NEEDED and sky_water>=.58
func hint() -> String:
	if sky_water<.58: return "晴空 · 等云层重新积水"
	if moisture<NEEDED: return "到河畔或浸湿脚下，再聚露"
	return "水汽充沛 · 云海归一"

func sample(game,feet:Vector3) -> float:
	if game.place!="meadow": return 0.
	# Dimensionless local supply, not a meteorological measurement. Ice
	# seals a cell. Heated dry grass contributes no free liquid.
	var amount:=0.
	var weights:=0.
	var cell:Vector2i=game.land.cell_at(feet)
	for z in range(-4,5):
		for x in range(-4,5):
			var q:=cell+Vector2i(x,z)
			var p:=Vector2(q.x-63.5,q.y-63.5)
			var distance:=p.distance_to(Vector2(feet.x,feet.z))
			if distance>4.6: continue
			var w:=1.-smoothstep(.8,4.6,distance)
			weights+=w
			if not Rect2i(0,0,game.land.SIZE,game.land.SIZE).has_point(q):
				if game.land.FirstFloor.in_lake(p.x,p.y):amount+=w
				continue
			if game.land.image.get_pixelv(q).g>.5: continue
			if game.land.shore(p.x,p.y)<0.:
				amount+=w
			else:
				amount+=w*.78*sqrt(clampf(float(game.land.moisture.get(q,0.))/7.,0.,1.))
	return clampf(amount/maxf(.01,weights),0.,1.)

func _open_sky(game,p:Vector3) -> bool:
	var base:float=game.land.height_at(p.x,p.z)
	if p.y>base+1.6: return false
	for off:Vector3 in [Vector3.ZERO,Vector3.RIGHT*.31,Vector3.LEFT*.31,Vector3.FORWARD*.31,Vector3.BACK*.31]:
		var a:=p+off+Vector3.UP*1.63
		if not game.player.trace(a,a+Vector3.UP*75.,3).is_empty(): return false
	return true

func _ensure_stage() -> void:
	if stage_world: return
	stage_world=SkyStage.new()
	add_child(stage_world)
	stage_world.setup()

func prepare(game) -> bool:
	if game.place!="meadow" or game.mode!="play" or game.slot!=game.Arts.WATER or game.single_sword or running(): return false
	if game.time_stopped or game.cleave_mode or game.held or not game.gear.carried("staff"): return false
	moisture=sample(game,game.player.position)
	if not can_start():
		game.note(hint())
		return false
	if not _open_sky(game,game.player.position):
		game.note("到露天的岸边再引风")
		return false
	anchor=game.player.position
	takeoff_heading=game.player.facing()
	if takeoff_heading.length_squared()<.5: takeoff_heading=Vector3.FORWARD
	old_pitch=game.player.pitch
	before_turn=old_pitch
	move_pitch=not game.xr_active()
	_start_sky=sky_water
	cast_power=magic_power
	game.flight.let_go()
	game.player.velocity=Vector3.ZERO
	game.player.jump_requested=false
	game.player.dash=0.
	game.status_time=0.
	if game.xr_active(): game.xr.travel=false
	_ensure_stage()
	game.appearance.register_body(stage_world.dragon.surface)
	game.appearance.register_body(stage_world.dragon.head_ink)
	stage_world.place_at(anchor,takeoff_heading)
	confirmations=0
	attempts=0
	_enter(game,Step.DEW)
	return true

func _enter(game,s:int) -> void:
	stage=s as Step
	age=0.
	cue_opens=DURATIONS[s] if not releasing() else 0.
	buffered=false
	_prompted=false
	var audio=game.sound.field
	match stage:
		Step.DEW:
			audio.hit(&"pearls",anchor+Vector3.UP*1.2,-14.,.83)
		Step.LIFT,Step.CLOUD,Step.ORBIT:
			audio.local(&"lift",-12.,[0.,0.,1.07,.94,.79][s])
			if s==Step.LIFT:
				# The lift pushes the adjacent river away from the bank.
				for k in range(-3,4):
					var z:=anchor.z+k*.46
					var center:float=game.land.stream_x(z)
					var p:=Vector3(lerpf(center,anchor.x,.4),game.land.WATER_Y,z)
					if p.distance_to(anchor)<5.: game.land.river.disturb(game.land,p,-1.25,.6)
			if game.xr_active() and game.xr.platform.controller_aim():
				game.xr.action_hand.trigger_haptic_pulse(&"haptic",0.,.22,.094,0.)
		Step.STROKE:
			cast_power=magic_power
			game.player.avatar.strike=1.
			audio.local(&"ink",-7.)
			var heading:Vector3=game.player.facing()
			if heading.length_squared()<.5: heading=takeoff_heading
			ground_target=anchor+heading*9.
			ground_target.x=clampf(ground_target.x,-55.,55.)
			ground_target.z=clampf(ground_target.z,-55.,55.)
			ground_target.y=maxf(game.land.WATER_Y,game.land.height_at(ground_target.x,ground_target.z))
			stage_world.aim(heading)

func press(game) -> bool:
	if not running(): return prepare(game)
	if game.mode!="play" or releasing() or buffered: return false
	if can_press(): return _advance(game)
	if cue_opens-age>0. and cue_opens-age<=BUFFER:
		buffered=true
		return true
	return false

func _advance(game) -> bool:
	if stage==Step.DEW:
		moisture=sample(game,anchor)
		if not can_start() or not _open_sky(game,anchor):
			cancel(game)
			game.note("水汽散了，先到露天水边聚露")
			return false
	confirmations+=1
	_enter(game,stage+1)
	return true

func _altitude(xr:bool) -> float:
	if releasing():
		if xr: return HEIGHTS[Step.ORBIT] if age<6.93 else 0.
		return 72.*(1.-smoothstep(6.20,7.91,age))
	var u:=timing()
	# In a headset the horizon never tilts and a dense fog bank covers each
	# single height change. Room tracking remains live inside each stop.
	return lerpf(HEIGHTS[stage-1],HEIGHTS[stage],float(u>=.54) if xr else smoothstep(.08,.96,u))

func _occlusion(xr:bool) -> float:
	if stage==Step.DEW: return 0.
	if releasing(): return smoothstep(6.35,6.84,age)*(1.-smoothstep(7.07,7.78,age))
	var u:=timing()
	if stage==Step.ORBIT or xr:
		return smoothstep(.19,.49,u)*(1.-smoothstep(.61,.89,u))
	return .45*smoothstep(.24,.65,u)*(1.-smoothstep(.71,1.,u)) if stage==Step.CLOUD else 0.

func _display(game,high:bool) -> void:
	if _old_layer==high: return
	if high: _compose(game)
	else: _unpin(game)
	_old_layer=high
	game.scene_root.visible=not high
	game.fx.visible=not high
	game.aqua.visible=not high
	game.sky_material.set_shader_parameter("stratosphere",float(high))
	game.environment.fog_enabled=not high
	game.sun.shadow_enabled=not high

func _rainfall(game) -> void:
	rain=1.
	rain_origin=ground_target
	var radius:=9.+moisture*3.
	game.land.soak(rain_origin,radius)
	game.elements.hit(game,game.Arts.WATER,rain_origin,radius,1.2)
	game.fx.sorcery.melt(rain_origin,radius)
	game.ruins.blast(rain_origin,radius*.62,5.1,Vector3.UP)
	game.trial.strike(rain_origin,radius,36.)
	for k in range(22):
		var z:=rain_origin.z+float(k-11)*.66
		var p:=Vector3(game.land.stream_x(z),game.land.WATER_Y,z)
		if p.distance_to(rain_origin)<radius:
			game.land.river.disturb(game.land,p,2.65 if k%2 else -2.2,1.06)
	var audio=game.sound.field
	audio.hit(&"plunge",rain_origin,-4.,.79,11.)
	audio.hit(&"collapse",rain_origin,-12.,.84,10.)
	game.fx.pulse(rain_origin+Vector3.UP*.17,Color("#ffe6a1"),radius,1.04)

func _release(game,old:float) -> void:
	var audio=game.sound.field
	# A deliberate near-silence separates the blue wavefront from the
	# exposure of the ground. Tick crossings keep it aligned at variable FPS.
	var silence:=BREAK-hush()
	audio.quiet(-79.*smoothstep(silence-.04,silence,age) if age<BREAK else 0.)
	# The visual duration slider cannot change the water available to the
	# next cast or change any impact on the terrain.
	var elapsed:=maxf(.0,age-BREAK)/lerpf(2.28,.76,intensity())
	var r:=minf(1.,elapsed*(.48+.52*elapsed))
	sky_water=_start_sky*(1.-r*r)
	if old<BREAK and age>=BREAK:
		audio.local(&"cloudbreak",lerpf(-11.4,-2.6,intensity()))
		audio.local(&"collapse",lerpf(-27.,-9.5,intensity()),lerpf(1.54,.74,intensity()))
		if game.xr_active() and game.xr.platform.controller_aim():
			game.xr.action_hand.trigger_haptic_pulse(&"haptic",0.,.18+.31*intensity(),.14,0.)
	var chimes:=BREAK+.39+crossing_time()*.47
	if old<chimes and age>=chimes: audio.local(&"pearls",-15.)
	if old<4.38 and age>=4.38: audio.local(&"lift",-10.,.88)
	if old<7.36 and age>=7.36: audio.local(&"sweep",-8.,.68)
	if old<IMPACT and age>=IMPACT: _rainfall(game)
	wind=.18+.62*smoothstep(5.16,6.15,age)*(1.-smoothstep(7.52,8.33,age))
	flow=smoothstep(BREAK+1.3,5.6,age)*(1.-smoothstep(8.62,9.58,age))

func step(game,dt:float) -> void:
	if game.place!="meadow": return
	if not running():
		_check_clock-=dt
		if game.slot==game.Arts.WATER and _check_clock<=0.:
			moisture=sample(game,game.player.position)
			_check_clock=.11
		if sky_water<1.:
			sky_water=minf(1.,sky_water+dt/REBUILD)
			_update_sky(game)
	if rain>0.:
		rain=maxf(0.,rain-dt/RAIN_TIME)
		stage_world.precipitation(rain_origin,rain)
	if not running(): return
	var old:=age
	age+=dt
	if releasing():
		_release(game,old)
		if age>=RETURN:
			cancel(game)
			game.note("云海归一 · 雨落原野")
			return
	else:
		if age>=cue_opens+WINDOW:
			cue_opens+=WINDOW+RETRY
			attempts+=1
			_prompted=false
		if can_press() and not _prompted:
			_prompted=true
			game.sound.field.local(&"cue",-18.,.74+.12*stage)
			if buffered and not _advance(game): return
		wind=(.08 if stage==Step.DEW else .27)+sin(timing()*PI)*(.16 if stage==Step.DEW else .73)
		flow=.39 if stage==Step.DEW else .12
	var xr:bool=game.xr_active()
	var altitude:=_altitude(xr)
	var high:bool=(stage==Step.ORBIT and timing()>=.54) or (releasing() and age<6.93)
	_display(game,high)
	game.player.position.y=anchor.y+altitude
	game.player.velocity=Vector3.ZERO
	game.player.avatar.animate(dt,0.,.7 if not releasing() else .93)
	if move_pitch:
		if absf(before_turn-game.player.pitch)>.002: move_pitch=false
		else:
			var pitch:=lerpf(old_pitch,-.34,smoothstep(0.,18.,altitude))
			pitch=lerpf(pitch,-.89,smoothstep(23.,72.,altitude))
			game.player.pitch=pitch
			before_turn=pitch
	game.player.update_camera(dt)
	var amp:=smoothstep(.0,7.,altitude)
	var gesture:=smoothstep(.0,.38,age) if releasing() else 0.
	game.player.avatar.ride_wind(amp,wind,gesture,age)
	if fixed:
		game.player.camera.global_transform=fixed_view
		game.player.camera.fov=projection.fov
	elif not xr and game.player.third_person:
		var distance:=smoothstep(27.,70.,altitude)
		game.player.camera.position+=Vector3(-.19,.11,2.44)*distance
		game.player.camera.rotation.x+=distance*.043
	if fixed: game.player.avatar.draw_sky(game.player.camera,stroke_actor,age if releasing() else -1.,intensity())
	stage_world.present(game,self,high,_occlusion(xr))
	_update_sky(game)

func _update_sky(game) -> void:
	game.sky_material.set_shader_parameter("clearing",1.-smoothstep(.08,1.,sky_water) if game.place=="meadow" else 0.)

func cancel(game) -> void:
	if not running(): return
	_display(game,false)
	game.sound.field.quiet(0.)
	stage_world.finish()
	game.player.avatar.end_wind()
	game.player.position.y=anchor.y
	game.player.velocity=Vector3.ZERO
	if move_pitch: game.player.pitch=old_pitch
	game.player.update_camera(0.)
	stage=Step.IDLE
	buffered=false
	age=0.
	wind=0.
	flow=0.
	_check_clock=0.
	_update_sky(game)

func capture() -> Dictionary:
	return {"sky":sky_water,"rain":rain,"fall":rain_origin}

func restore(game,data:Dictionary) -> void:
	sky_water=data.get("sky",1.)
	rain=data.get("rain",0.)
	rain_origin=data.get("fall",Vector3.ZERO)
	if rain>0.: _ensure_stage()
	if stage_world: stage_world.precipitation(rain_origin,rain)
	_update_sky(game)
