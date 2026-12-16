extends SceneTree
## Run with --audio-driver Dummy, in real time. Capture only this test's private mix bus.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
var total:=0
var failures:=0
var spy:=AudioEffectCapture.new()
var listen:=AudioStreamPlayer.new()
var index:=-1
func _initialize() -> void:
	call_deferred("inspect")
func check(ok:bool,note:String) -> void:
	total+=1
	if ok:print("PASS  ",note)
	else:
		failures+=1
		printerr("FAIL  ",note)
func energy() -> float:
	await create_timer(.09).timeout
	spy.clear_buffer()
	await create_timer(.24).timeout
	var samples:=spy.get_buffer(spy.get_frames_available())
	var power:=.0
	for v in samples:power+=v.length_squared()
	return sqrt(power/maxf(1.,2.*samples.size()))
func inspect() -> void:
	var scene:String=ProjectSettings.get_setting("application/run/main_scene")
	check(change_scene_to_file(scene)==OK,"Default game can be loaded")
	await scene_changed
	var game=current_scene
	await physics_frame
	var o=game.orchestra
	var stream:AudioStreamSynchronized=game.sound.score.stream
	check(stream==o.stream and stream.stream_count==4,"Existing score player owns the three orchestral groups and sea fader")
	for n in 3:
		var part:=stream.get_sync_stream(n) as AudioStreamMP3
		check(part!=null and part.loop and absf(part.get_length()-90.)<.05 and absf(part.get_length()-stream.get_sync_stream(0).get_length())<.0001,"Time-aligned score part %d"%(n+1))
	game.begin()
	game.link.stop()
	game.set_physics_process(false)
	game.sound.muted=true
	check(not game.sound.score.playing,"Mute immediately stops the synchronized player")
	game.sound.muted=false
	game.sound.mix_world(game,.1)
	check(game.sound.score.playing,"Unmute restores the game score")
	game.sound.score.stop()
	game.player.position=Geo.START
	o.step(game,8.)
	check(o.gain.distance_to(o.TOWN)<.01,"Plaza favours the woodwind and string theme")
	game.player.position=Vector3(0.,3.,-1428.)
	o.step(game,.16)
	check(o.gain.z>o.GRASS.z and o.gain.z<o.TOWN.z,"Changing regions does not snap the brass volume")
	o.step(game,8.)
	check(o.gain.distance_to(o.GRASS)<.01,"The open field holds space for ambient movement")
	game.player.position=Geo.MAZE
	o.step(game,8.)
	check(o.gain.distance_to(o.GATE)<.01,"The maze brings up ostinato and timpani")
	game.player.position=Geo.ABOVE
	o.step(game,8.)
	check(o.gain.distance_to(o.CLOUD)<.01,"Full orchestra on the observation deck")
	game.place="coast"
	o.step(game,2.)
	check(stream.get_sync_stream_volume(3)>-.01 and stream.get_sync_stream_volume(0)<-75.,"The adjacent coast keeps its own music")
	game.place="meadow"
	o.step(game,3.)
	check(stream.get_sync_stream_volume(3)<-75. and stream.get_sync_stream_volume(2)>-.01,"Return from shore releases the coast channel")
	index=AudioServer.bus_count
	AudioServer.add_bus()
	AudioServer.set_bus_name(index,"Aincrad_Orchestra_Verification")
	AudioServer.add_bus_effect(index,spy)
	root.add_child(listen)
	listen.bus=AudioServer.get_bus_name(index)
	listen.stream=stream
	listen.play(74.)
	var audible:=await energy()
	var clock:=listen.get_playback_position()
	for n in 4:stream.set_sync_stream_volume(n,-80.)
	var quiet:=await energy()
	o._write()
	var again:=await energy()
	print("RMS ",audible," | ",quiet," | ",again,"  clock ",clock," -> ",listen.get_playback_position())
	check(audible>.001 and again>.001,"The synchronized score actually decodes and plays")
	check(quiet<maxf(audible,again)*.008,"Moving a fader changes the running audio mix")
	check(listen.get_playback_position()>clock and clock>=73.9,"Changes preserve the playhead")
	listen.play(89.91)
	await create_timer(.48).timeout
	check(listen.playing,"The three stems stay alive over the loop boundary")
	listen.stop()
	listen.queue_free()
	AudioServer.remove_bus(index)
	game.queue_free()
	for k in 5:await process_frame
	print("Aincrad orchestra ",total," checks, ",failures," failed")
	quit(1 if failures else 0)

