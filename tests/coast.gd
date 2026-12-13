extends SceneTree
var game
var sea
var train
var checks:=0
var failures:=0
var folder:=OS.get_environment("SAO_SHOTS")
var filmed:=OS.get_environment("SAO_SUBJECTS")=="film"
const DT:=1./30.

func _initialize() -> void: call_deferred("run")
func check(ok:bool,message:String) -> void:
	checks+=1
	if not ok:
		print("FAIL  ",message)
		failures+=1

func key(k:int) -> void:
	var e:=InputEventKey.new()
	e.keycode=k
	e.pressed=true
	game._unhandled_input(e)
	e.pressed=false
	game._unhandled_input(e)

func step(frames:int) -> void:
	for i in frames: game._physics_process(DT)

func camera(p:Vector3,target:Vector3,fov:=54.) -> void:
	game.vista.position=p
	game.vista.look_at(target)
	game.vista.current=true
	game.vista.fov=fov
	game.vista.far=470.

func snap(label:String) -> void:
	if folder.is_empty(): return
	await RenderingServer.frame_post_draw
	if root.get_texture().get_image().save_png(folder.path_join(label+".png"))!=OK: failures+=1

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.flight.opening=1.
	game.sound.muted=not filmed
	game.player.position=game.RAIL_SIGN+Vector3.BACK*.52
	check("海上列车" in game.local_prompt(),"walk to sign")
	key(KEY_E)
	check(game.place=="coast","E takes player to the station")
	if game.place!="coast": quit(1);return
	sea=game.land
	train=sea.train
	await physics_frame
	step(3)
	var path=sea.track
	print("route in metres ",path.length," piers ",path.spans)
	check(path.point(path.length).distance_to(path.point(.0))<.001 and path.point(-.01).distance_to(path.point(.01))<.04,"continuous end join")
	check(train.stopped>0. and "上车" in game.local_prompt(),"station at arrival")
	check(game.player.is_on_floor() or game.player.position.y>.99,"platform supports player")
	if filmed:
		await movie()
	else:
		await samples()
	print(checks," coast checks, ",failures," failed")
	game.sound.muted=true
	for i in 6:
		if filmed and not "--write-movie" in OS.get_cmdline_args(): OS.delay_msec(19)
		await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit(int(failures!=0))

func movie() -> void:
	for n in 870:
		var t:=float(n)/30.
		if n==55:
			key(KEY_E)
			game.hud.hide()
		if n==162: key(KEY_V)
		if n==527: key(KEY_T)
		game._physics_process(DT)
		var s:float=train.station
		var at:Vector3=train.cars[0].global_position
		if n in [235,385,524,698]: game.vista.current=true
		if n>=235 and n<385:
			camera(Vector3(-13.,5.77,-71.-t*.72),Vector3(14.,.0,-71.3),51.)
		if n>=385 and n<524:
			camera(sea.track.pose(s+27.)*Vector3(-9.,-1.09,.0),at+Vector3.UP*1.83,52.)
		if n>=524 and n<698:
			camera(sea.track.pose(s+6.)*Vector3(-29.,9.82,38.),sea.track.point(s+12.),58.)
		if n==698:
			key(KEY_V)
			key(KEY_V)
			game.player.camera.current=true
			game.player.rotation.y=sea.bearing+1.3
		await RenderingServer.frame_post_draw
	check(train.riding and train.speed>10.,"unbroken ride")

func samples() -> void:
	await snap("boarding")
	game.hud.hide()
	camera(Vector3(-4.05,2.57,5.77),Vector3(-4.52,2.66,-6.32))
	await snap("platform")
	key(KEY_E)
	check(train.riding and not game.player.third_person,"board local")
	game.player.camera.current=true
	step(185)
	check(train.station>10. and train.speed>9.,"wheels turn on leaving station")
	await snap("seat")
	key(KEY_V)
	step(50)
	await snap("front")
	key(KEY_V)
	step(30)
	await snap("right")
	key(KEY_V)
	step(35)
	await snap("left")
	var s:float=train.station
	var frame:Dictionary=game._snapshot()
	game.time_stopped=true
	step(24)
	check(train.station==s,"time stop includes train")
	game.time_stopped=false
	step(30)
	check(train.station>s,"departure resumes")
	game._restore(frame)
	check(train.station==s,"time history restores train")
	camera(Vector3(-13.,6.67,-27.),Vector3(10.,.12,-57.),56.)
	await snap("bay")
	camera(sea.track.pose(s+31.)*Vector3(-9.,-.64,0.),train.cars[0].position+Vector3.UP*1.7,49.)
	await snap("wheels")
	camera(Vector3(27.,.49,-43.),Vector3(44.,3.7,-48.))
	await snap("lighthouse")
	camera(Vector3(-2.,-3.43,-28.),Vector3(21.,-.26,-92.),69.)
	await snap("foam")
	camera(Vector3(-16.,8.4,-101.),Vector3(27.,.39,-79.),57.)
	await snap("long")
	key(KEY_T)
	step(128)
	check(sea.evening>.9,"sunset")
	await snap("dusk")
	var then:float=train.station
	key(KEY_E)
	check(not train.riding and game.player.global_position.distance_to(sea.player_start())<.2,"alight early")
	check(train.station==then,"alighting doesn't rewind the train")
	step(4)
	key(KEY_E)
	check(train.stopped>0. and train.station==0.,"wait for the next local")
	key(KEY_E)
	check(train.riding,"can board twice")
	for j in 1600:
		if not train.riding: break
		sea.step(game,.05)
	step(1)
	check(train.laps>=1 and not train.riding and train.station==0.,"loop returns to the departure station")
	game.reset_meadow()
	check(not train.riding and train.station==0. and not sea.dusk,"reset returns to morning platform")
	step(6)
	key(KEY_E)
	step(74)
	check(game.travel_to("meadow") and game.site==null and not train.riding and game.player.max_extent==52.,"transfer from the car")
	check(game.player.position.distance_to(game.RAIL_SIGN)<2.6,"returns by the sign")
	check(game.travel_to("coast") and game.land==sea and game.player.max_extent==300.,"coast remains available")
