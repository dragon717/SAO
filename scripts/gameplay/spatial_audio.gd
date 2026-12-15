extends Node3D
## Room-scale sound follows emitters, never the system volume. The short
## suspension before cloudbreak applies only to this world's private mix.
const CLIPS:={
	&"wheels":preload("res://art/sound/wheels.wav"),
	&"joint":preload("res://art/sound/joint.wav"),
	&"surf":preload("res://art/sound/surf.wav"),
	&"glass":preload("res://art/sound/glass.wav"),
	&"undertow":preload("res://art/sound/undertow.wav"),
	&"hearth":preload("res://art/sound/hearth.wav"),
	&"upwind":preload("res://art/sound/upwind.wav"),
	&"rapids":preload("res://art/sound/rapids.wav"),
	&"rain":preload("res://art/sound/rain.wav"),
	&"ash":preload("res://art/sound/ash.wav"),
	&"plunge":preload("res://art/sound/plunge.wav"),
	&"collapse":preload("res://art/sound/collapse.wav"),
	&"fault":preload("res://art/sound/fault.wav"),
	&"rime":preload("res://art/sound/rime.wav"),
	&"sweep":preload("res://art/sound/sweep.wav"),
	&"edge":preload("res://art/sound/edge.wav"),
	&"cue":preload("res://art/sound/cue.wav"),
	&"lift":preload("res://art/sound/lift.wav"),
	&"ink":preload("res://art/sound/ink.wav"),
	&"cloudbreak":preload("res://art/sound/cloudbreak.wav"),
	&"pearls":preload("res://art/sound/pearls.wav"),
}
var bus:StringName
var bodies:Array[AudioStreamPlayer3D]=[]
var beds:Dictionary={}
var near:Array[AudioStreamPlayer]=[]
var cursor:=0
var line:=0
var muted:=false
var hold:=false
var quiet_db:=0.
var flame_scan:=0.
var flame_at:=Vector3.ZERO
var heat:=0.

func _ready() -> void:
	bus=StringName("Windward%d"%get_instance_id())
	AudioServer.add_bus()
	var index:=AudioServer.bus_count-1
	AudioServer.set_bus_name(index,bus)
	var limiter:=AudioEffectHardLimiter.new()
	limiter.ceiling_db=-1.75
	AudioServer.add_bus_effect(index,limiter)
	for i in 12:
		bodies.append(_source())
	for i in 4:
		var voice:=AudioStreamPlayer.new()
		voice.bus=bus
		add_child(voice)
		near.append(voice)
	for tag:StringName in [&"hearth",&"upwind",&"rapids",&"rain",&"surf",&"wheels",&"undertow"]:
		var source:=_source()
		var loop:AudioStreamWAV=CLIPS[tag]
		loop.loop_mode=AudioStreamWAV.LOOP_FORWARD
		loop.loop_end=roundi(loop.get_length()*loop.mix_rate)
		source.stream=loop
		source.volume_db=-66.
		beds[tag]=source

func _source() -> AudioStreamPlayer3D:
	var voice:=AudioStreamPlayer3D.new()
	voice.bus=bus
	voice.max_db=-2.
	voice.unit_size=2.8
	voice.max_distance=44.
	voice.attenuation_filter_cutoff_hz=7200
	add_child(voice)
	return voice

func _exit_tree() -> void:
	var index:=AudioServer.get_bus_index(bus)
	if index>0: AudioServer.remove_bus(index)

func quiet(db:float) -> void:
	if is_equal_approx(quiet_db,db): return
	quiet_db=db
	var index:=AudioServer.get_bus_index(bus)
	if index>0: AudioServer.set_bus_volume_db(index,db)

func reset() -> void:
	for voice in bodies: voice.stop()
	for voice in near: voice.stop()
	for voice in beds.values():
		voice.stop()
		voice.volume_db=-66.
	heat=0.
	flame_scan=0.
	quiet(0.)

func hit(key:StringName,p:Vector3,db:=-9.,pitch:=1.,reach:=3.1) -> void:
	if muted or bodies.is_empty(): return
	var voice:=bodies[cursor%bodies.size()]
	cursor+=1
	voice.stop()
	voice.global_position=p
	voice.stream=CLIPS[key]
	voice.pitch_scale=pitch
	voice.unit_size=reach
	voice.max_distance=maxf(31.,reach*6.)
	voice.volume_db=db
	voice.play()

func local(key:StringName,db:=-12.,pitch:=1.) -> void:
	if muted or near.is_empty(): return
	var voice:=near[line%near.size()]
	line+=1
	voice.stream=CLIPS[key]
	voice.pitch_scale=pitch
	voice.volume_db=db
	voice.play()

func _bed(key:StringName,p:Vector3,db:float,pitch:float,dt:float) -> void:
	var voice:AudioStreamPlayer3D=beds[key]
	var silent:=db<=-58.
	if not voice.playing:
		if silent: return
		voice.global_position=p
		voice.volume_db=-47.
		voice.play()
	voice.global_position=voice.global_position.lerp(p,1.-exp(-dt*16.))
	voice.pitch_scale=lerpf(voice.pitch_scale,pitch,1.-exp(-dt*6.))
	voice.volume_db=move_toward(voice.volume_db,db,dt*(117. if db>voice.volume_db else 55.))
	if silent and voice.volume_db<=-55.: voice.stop()

func pause_world(paused:bool) -> void:
	if hold==paused: return
	hold=paused
	for voice in bodies: voice.stream_paused=paused
	for voice in near: voice.stream_paused=paused
	for voice in beds.values(): voice.stream_paused=paused

func _locate_fire(game,ear:Vector3) -> void:
	# The loudest patch leads. Others add energy without pulling the source
	# to an empty spot halfway between two banks.
	var best:=INF
	var strength:=0.
	for cell:Vector2i in game.land.fires:
		var at:=Vector3(cell.x-63.5,.5,cell.y-63.5)
		if game.place=="meadow": at.y+=game.land.height_at(at.x,at.z)
		var d:=ear.distance_squared_to(at)
		if d<best:
			best=d
			flame_at=at
		strength+=1./(1.+.025*d)
	for i in game.elements.actors.size():
		var burning:float=game.elements.state[i].x
		if burning<.1 or not game.elements.interactable(i): continue
		var at:Vector3=game.elements.position_of(i)
		var d:=ear.distance_squared_to(at)
		if d<best:
			best=d
			flame_at=at
		strength+=burning*1.8/(1.+.025*d)
	heat=clampf(log(1.+strength)*.31,0.,1.) if best<784. else 0.

func mix(game,ear:Vector3,dt:float) -> void:
	flame_scan-=dt
	if flame_scan<=0.:
		_locate_fire(game,ear)
		flame_scan=.16
	if game.place=="meadow" and game.keep.cabin.inside():
		var room=game.keep.cabin.space
		_bed(&"hearth",room.hearth.global_position,-14.+clampf((room.hearth.weight-.85)*3.,-.6,2.83),1.01,dt)
	else:_bed(&"hearth",flame_at,-22.+heat*13. if heat>.003 else -62.,1.17-.31*heat,dt)
	var rite=game.rite
	var draft:float=rite.wind
	if game.place=="coast":
		if game.land.diving():
			var water=game.land.reef
			_bed(&"surf",ear+Vector3.UP*1.31,-27.-water.depth*28.,.63,dt)
			_bed(&"wheels",ear,-62.,1.,dt)
			_bed(&"upwind",ear,-62.,1.,dt)
			_bed(&"rain",ear,-62.,1.,dt)
			_bed(&"hearth",ear,-62.,1.,dt)
			_bed(&"undertow",ear+Vector3.FORWARD*2.,-20.+water.depth*7.,.83+.071*water.velocity.length(),dt)
			var surge:float=water.velocity.length()*.22+water.kelp.contact*.46+water.kelp.kick*.61
			_bed(&"rapids",ear+Vector3(.3,.21,-.96),-46.+minf(1.,surge)*22.,.68,dt)
			return
		var car=game.land.train
		var speed:float=car.speed/car.SPEED
		var source:Vector3=car.cars[0].global_position
		if car.cars[1].global_position.distance_squared_to(ear)<source.distance_squared_to(ear): source=car.cars[1].global_position
		_bed(&"surf",ear+Vector3(.72,-2.72,-.5),-23. if car.riding else -17.,.924,dt)
		_bed(&"wheels",source,-32.+speed*13. if speed>.03 else -62.,.57+.57*speed,dt)
		draft=.12+.28*speed if car.riding else .24
	if game.place=="meadow":
		var keep=game.keep
		var f=keep.flight
		var gust:float=f.spread*(.13+.021*absf(f.velocity)+.48*f.power*pow(maxf(0.,sin(f.beat)),2.))
		draft=maxf(draft,gust+clampf(keep.grasp.pressure.length()*.084-.06,0.,.72))
		if keep.cabin.inside():
			draft*=lerpf(.42,1.23,smoothstep(3.72,4.943,keep.cabin.attic_player(game).z))
		_bed(&"wheels",keep.hull.position,-22.+5.*absf(keep.speed),.52+.17*absf(keep.speed),dt)
	var eye:Vector3=ear+game.player.facing()*1.8
	if game.held and game.slot==game.Arts.TORNADO and is_instance_valid(game.field):
		eye=game.field.position+Vector3.UP*1.4
		draft=minf(1.,game.charge*1.34)
	elif game.held and game.slot==game.Arts.WIND:
		draft=.65*minf(1.,game.charge)
	_bed(&"upwind",eye,-26.+draft*16. if draft>.01 else -62.,.69+draft*.53,dt)
	var rush:=0.
	var at:=eye
	if game.place=="meadow":
		var river=game.land.river
		rush=river.noise_strength
		at=river.noise_at
	if rite.running() and rite.flow>rush:
		rush=rite.flow
		at=eye
	if game.held and game.slot==game.Arts.WATER:
		rush=maxf(rush,.42*smoothstep(0.,1.,game.charge))
		at=game.aqua.held_orb.position
	_bed(&"rapids",at,-29.+rush*19. if rush>.02 else -62.,.81+.39*rush,dt)
	var rain:float=rite.rain if game.place=="meadow" else 0.
	_bed(&"rain",ear+Vector3.UP*2.,-20.+9.*rain if rain>.02 else -62.,.97,dt)
