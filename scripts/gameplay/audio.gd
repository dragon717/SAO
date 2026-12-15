extends Node

# Small locally synthesized spell voices. Cached PCM clips work offline on a clean install.
var clips: Array[AudioStreamWAV]=[]
var voices: Array[AudioStreamPlayer]=[]
var field:=preload("res://scripts/gameplay/spatial_audio.gd").new()
var cursor:=0
var muted:=false:
	set(value):
		muted=value
		field.muted=value
		if value: field.reset()
		if not value: return
		for voice in voices: voice.stop()
		if score: score.stop()
		if bird: bird.stop()
		if water: water.stop()

func build() -> void:
	add_child(field)
	var tones: Array=[160,730,320,522,82,96,221,660,370,438]
	var rng:=RandomNumberGenerator.new()
	rng.seed=482
	for k in tones.size():
		var clip:=AudioStreamWAV.new()
		var rate:=22050
		var duration:=.65 if k in [4,5,8] else .37
		var buffer:=PackedByteArray()
		buffer.resize(roundi(rate*duration)*2)
		var phase:=0.
		var filtered:=0.
		for i in buffer.size()/2:
			var t:=float(i)/rate
			var u:=t/duration
			var f:float=tones[k]*lerpf(1.68,.6,u)
			phase+=TAU*f/rate
			filtered=lerpf(filtered,rng.randf_range(-1.,1.),.25)
			var note:=sin(phase)*.57+sin(phase*1.501)*.20+filtered*(.85 if k in [0,2,4,6,8] else .21)
			if k==9:
				var bubble:=fposmod(t,.089)
				note=sin(TAU*(414.+bubble*3400.)*t)*exp(-bubble*32.)*.57+filtered*.38
			buffer.encode_s16(i*2,roundi(note*minf(1.,t/.014)*pow(1.-u,2)*12300.))
		clip.format=AudioStreamWAV.FORMAT_16_BITS
		clip.mix_rate=rate
		clip.data=buffer
		clips.append(clip)
	for k in 6:
		var voice:=AudioStreamPlayer.new()
		add_child(voice)
		voice.bus=field.bus
		voice.volume_db=-14
		voices.append(voice)

func play(slot:int) -> void:
	if muted:
		return
	var voice:=voices[cursor%voices.size()]
	cursor+=1
	voice.pitch_scale=1.
	voice.volume_db=-16 if slot in [0,2,4,6,8,9] else -10
	voice.stream=clips[slot]
	voice.play()

func _exit_tree() -> void:
	for player in [score,bird,water]:
		if is_instance_valid(player):
			player.stop()
			player.stream=null
	for voice in voices:
		if is_instance_valid(voice):
			voice.stop()
			voice.stream=null

func menu_click() -> void:
	if muted or voices.is_empty(): return
	var voice:=voices[cursor%voices.size()]
	cursor+=1
	voice.stream=clips[3]
	voice.pitch_scale=2.1
	voice.volume_db=-18
	voice.play()

# Music stays listener-relative. The water and the bird have positions in metres.
const CALL=preload("res://art/music/call.wav")
const ANSWER=preload("res://art/music/answer.wav")
const SEED=preload("res://art/music/seed.wav")
var score:AudioStreamPlayer
var water:AudioStreamPlayer3D
var bird:AudioStreamPlayer3D

func build_soundscape() -> void:
	score=AudioStreamPlayer.new()
	add_child(score)
	score.stream=preload("res://art/music/ford.mp3")
	score.bus=field.bus
	score.volume_db=-55
	water=AudioStreamPlayer3D.new()
	bird=AudioStreamPlayer3D.new()
	for emitter in [water,bird]:
		add_child(emitter)
		emitter.bus=field.bus
		emitter.max_db=-6.
		emitter.panning_strength=1.15
		emitter.unit_size=1.7
	water.max_distance=17.
	water.volume_db=-20.
	water.stream=preload("res://art/music/brook.wav")
	bird.unit_size=.75
	bird.volume_db=-13.
	bird.max_distance=28.

var follow_companion:=false

func cue(clip:AudioStream,at:Vector3,follow:=false) -> void:
	if muted or not bird: return
	follow_companion=follow
	bird.global_position=at
	bird.stream=clip
	bird.play()

func mix_world(game,dt:float) -> void:
	if not score or muted: return
	var meadow:bool=game.place in ["meadow","coast"]
	var alive:bool=game.mode=="play" and not game.time_stopped and not game.cleave_mode
	if meadow and not score.playing and game.mode in ["title","play"]:
		score.play()
	field.pause_world(not alive and not (game.mode=="title" and not game.was_started))
	var target:=-11. if alive else -19.
	if game.rite.running(): target=-32. if game.rite.releasing() else -17.
	if game.held or game.trial.active(): target-=4.
	if not meadow: target=-60.
	score.volume_db=move_toward(score.volume_db,target,dt*(20. if target<score.volume_db else 12.))
	if not meadow and score.volume_db<=-59.: score.stop()
	if alive:
		var ear:Vector3=game.xr.head.global_position if game.xr_active() else get_viewport().get_camera_3d().global_position
		field.mix(game,ear,dt)
	if game.place!="meadow" or not alive:
		if water.playing: water.stop()
		if game.place!="meadow" or game.time_stopped: bird.stop()
		return
	var listener:Vector3=game.xr.head.global_position if game.xr_active() else game.player.camera.global_position
	var z:=listener.z
	var x:float=game.land.stream_x(z)
	# Approximate the closest point using the local tangent of the bend.
	var slope:float=(game.land.stream_x(z+.1)-game.land.stream_x(z-.1))*5.
	z+=clampf((listener.x-x)*slope/(1.+slope*slope),-3.,3.)
	water.global_position=Vector3(game.land.stream_x(z),game.land.WATER_Y,z)
	if not water.playing: water.play()
