extends RefCounted
## One clock for the three stems. Region changes move bus gains, never the playhead.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const STEMS:=[
	preload("res://art/music/aincrad/hymn.res"),
	preload("res://art/music/aincrad/stride.res"),
	preload("res://art/music/aincrad/summit.res")]
# At unity the three stems measure -18.42 LUFS, the shore cue -15.39.
# Both still pass through the existing music player's -11 dB game trim.
const HOME_TRIM_DB:=3.03
const TOWN:=Vector3(.0,-2.9,-3.5)
const GRASS:=Vector3(-.6,-6.5,-9.8)
const GATE:=Vector3(-1.1,-.4,-.9)
const CLOUD:=Vector3(-.4,-.1,.0)
const WAIT:=Vector3(-.6,-9.5,-12.)
var stream:=AudioStreamSynchronized.new()
var gain:=WAIT
var sea:=0.
var installed:=false

func install(player:AudioStreamPlayer) -> void:
	if installed:return
	stream.resource_name="潜行 · 第一层"
	stream.stream_count=4
	for i in STEMS.size():stream.set_sync_stream(i,STEMS[i])
	# The neighbouring coast keeps its existing track on a separate fader.
	stream.set_sync_stream(3,player.stream)
	_write()
	player.stream=stream
	installed=true

func target(game) -> Vector3:
	if game.mode=="title":return WAIT
	var pos:Vector3=game.player.position
	if Geo.on_deck(pos):return CLOUD
	if game.trial.active() or game.rite.running():return GATE
	var open_ground:=1.-smoothstep(12.,177.,pos.z)
	var north:=1.-smoothstep(-9185.,-8090.,pos.z)
	var act:=TOWN.lerp(GRASS,open_ground).lerp(GATE,north)
	if game.keep.cabin.aboard() or game.keep.engaged():act=act.lerp(CLOUD,.68)
	return act

func step(game,dt:float) -> void:
	if not installed or game.sound.muted or dt<=0.:return
	if game.place!="meadow" and game.place!="coast":return
	var goal:=target(game)
	var sea_target:=1. if game.place=="coast" else .0
	if goal.distance_squared_to(gain)<.000001 and is_equal_approx(sea,sea_target):return
	gain=gain.lerp(goal,1.-exp(-dt*1.67))
	sea=move_toward(sea,sea_target,dt/1.81)
	_write()

func _write() -> void:
	var theta:=sea*PI*.5
	var home:=HOME_TRIM_DB+linear_to_db(maxf(.00006,cos(theta)))
	for i in 3:stream.set_sync_stream_volume(i,maxf(-80.,gain[i]+home))
	stream.set_sync_stream_volume(3,linear_to_db(maxf(.0001,sin(theta))))

