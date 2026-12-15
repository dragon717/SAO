extends SceneTree
## Exercise the actual Meadow inputs, including the walk from spawn to the
## lowered car. The optional frames use the player's lens, never an inset.
## Set SAO_SHOTS to an existing folder for a graphical route check.
var g
var c
var k
var p
var dock
var path:=""
var frames:=0
var fail:=0
var previous:=Vector3.INF
var total_levels:={}
var in_air:=0
var jumps:=0
func _initialize():call_deferred("run")
func check(ok:bool,label:String):
	if not ok:
		print("FAIL ",label)
		fail+=1
	else:print("OK ",label)
func key(code:int,down:bool,physical:=false):
	if g.mode=="pause" and down and code!=KEY_F:
		print("UI PAUSED before input ",code," at ",frames)
		g.begin()
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.keycode=code
	e.pressed=down
	if physical:
		Input.parse_input_event(e)
		Input.flush_buffered_events()
	else:g._unhandled_input(e)
func tap(code:int):
	key(code,true)
	key(code,false)
func tick(n:=1):
	for i in n:
		if g.mode=="pause":g.begin()
		g._physics_process(1./60.)
		frames+=1
		if c.inside():
			var u:Vector3=c.local_player(g)
			if previous!=Vector3.INF and previous.distance_to(u)>.155:
				print("SLIP ",previous," => ",u)
				jumps+=1
			previous=u
			total_levels[c.title(u)]=true
			if not p.is_on_floor():in_air+=1
		else:previous=Vector3.INF
func snap(file:String,point:Vector3):
	if DisplayServer.get_name()=="headless" or path.is_empty():return
	p.look_at(c.deck_frame*point-Vector3.UP*1.65,Vector3.UP)
	p.pitch=p.rotation.x
	p.rotation.x=0.
	p.rotation.z=0.
	p.update_camera(0.)
	for j in 3:await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_jpg(path.path_join(file+".jpg"),.97)
func delta(target:Vector3) -> Vector3:
	var q:Vector3=target-p.position
	q.y=0.
	return q
func go(x:float,z:float):
	if not c.inside():return
	var pt:=Vector3(x,0,z)
	var u:Vector3=c.local_player(g)
	var start:=frames
	var n:=0
	key(KEY_W,true)
	while n<254:
		n+=1
		var r:=delta(c.deck_frame*pt)
		if r.length()<.155:break
		p.rotation.y=atan2(-r.x,-r.z)
		tick()
	key(KEY_W,false)
	tick(14)
	var last:Vector3=c.local_player(g)
	print("walk ",frames-start," ",last," => ",pt," F ",k.stage," at ",k.origin, " tag ",c.space.prompt(last))
	if delta(c.deck_frame*pt).length()>.23:check(false,"Reach "+str(pt))
func still(name:String):
	if DisplayServer.get_name()=="headless" or path.is_empty():return
	for k0 in 4:await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_jpg(path.path_join(name+".jpg"),.98)
func to_upper(x:float,z:float):go(-1.55-z,x)
func panorama(name:String,aim:Vector3):await snap(name,c.Rooms.ATTIC*aim)
func run():
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	g=current_scene
	g.set_physics_process(false)
	g.set_process_unhandled_input(false)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	g.begin()
	g.sound.muted=false
	g.flight.opening=1.
	g.next_style()
	g.hud.hide()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	root.msaa_3d=Viewport.MSAA_4X
	k=g.keep
	c=k.cabin
	p=g.player
	dock=k.grasp.lift
	path=OS.get_environment("SAO_SHOTS")
	print("start ",p.position)
	tap(KEY_L)
	tick(271)
	check(c.available(g),"platform")
	await physics_frame
	var entry:Vector3=dock.car.to_global(Vector3(1.87,.04,0))
	key(KEY_W,true,true)
	for i in 171:
		var r:=delta(entry)
		if r.length()<.242:break
		p.rotation.y=atan2(-r.x,-r.z)
		tick()
	key(KEY_W,false,true)
	tick(12)
	print("board ",p.position," -> ",entry, " local ",dock.car.to_local(p.position)," mode ",g.mode)
	check(c.at_gate(g),"arrive from spawn")
	if not c.at_gate(g):
		g.queue_free()
		quit(1)
		return
	tap(KEY_E)
	tick(353)
	check(c.inside(),"lift up")
	check(c.space.deck.get_world_3d()==p.get_world_3d() and p.collision_mask==32,"Shared world, only cabin layer underfoot")
	check(c.space.entry.rotation.y>1.5 and dock.visible,"Car is level before green door opens")
	var lift_snapshot:Array=dock.capture()
	check(lift_snapshot[0]==0.,"Manual lift does not resurrect in a rewind")
	tap(KEY_P)
	var pause_frame:Transform3D=c.deck_frame
	tap(KEY_F)
	g._physics_process(1./60.)
	check(g.mode!="play" and pause_frame==c.deck_frame,"No flight or deck drift in pause")
	g.begin()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	go(.208,.296)
	p.camera.fov=62.
	await snap("open",Vector3(-.198,1.283,-5.619))
	go(.734,-3.474)
	await snap("coal",Vector3(.763,.763,-5.08))
	tap(KEY_E)
	tick(105)
	await still("idle")
	check(c.space.focus.current and c.space.hearth.elapsed>0.,"Fire interaction takes the close camera")
	tick(30)
	await still("throw")
	check(c.space.hearth.shell.visible,"Eggshell thrown in 3D")
	tick(34)
	await still("bite")
	tick(37)
	await still("eat")
	tick(59)
	await still("wow")
	tick(137)
	check(c.space.hearth.elapsed<0. and not c.space.hearth.shell.visible and p.camera.current,"Shell consumed and controls restored")
	go(.466,-1.378)
	go(-1.314,-1.262)
	p.camera.fov=51.
	await snap("brunch",Vector3(-1.895,.871,-2.536))
	go(-2.658,-.908)
	p.camera.fov=67.
	await snap("sofa",Vector3(-4.749,1.299,-2.673))
	go(-3.427,-1.171)
	go(-3.568,-2.592)
	await snap("bench",Vector3(-5.147,1.326,-2.533))
	var ground_eye:Vector3=p.eye.global_position
	var window_world:World3D=p.get_world_3d()
	tap(KEY_F)
	var hold:Vector3=c.local_player(g)
	tick(454)
	check(k.flight.height>11.9,"flight")
	check(hold.distance_to(c.local_player(g))<.006,"no drift")
	check(p.eye.global_position.y-ground_eye.y>10. and p.get_world_3d()==window_world and p.camera.current,"Real meadow visible in flight, continuous camera")
	tap(KEY_L)
	check(c.inside() and not c.landing_requested,"Lift blocked in flight")
	tap(KEY_V)
	tick(3)
	check(p.third_person and p.camera.position.length()<=1.56,"Interior camera obstruction clamp")
	tap(KEY_V)
	tick(2)
	await snap("window",Vector3(-5.147,1.236,-2.533))
	go(-3.511,-1.005)
	go(-3.365,2.237)
	await snap("helm",Vector3(-3.17,1.129,3.663))
	go(-3.312,.216)
	go(-1.657,-.231)
	go(.603,.054)
	p.camera.fov=71.
	await snap("steps",Vector3(4.212,2.12,-1.997))
	go(1.896,.321)
	go(1.93,2.735)
	go(2.378,3.361)
	go(4.115,3.368)
	go(4.186,-3.496)
	check(c.local_player(g).y>3.4,"stairs")
	await snap("upper",Vector3(3.01,5.23,-3.619))
	go(1.938,-3.66)
	go(1.558,-1.151)
	p.camera.fov=61.
	await panorama("hall",Vector3(-1.041,4.822,4.419))
	to_upper(-1.038,-1.105)
	to_upper(1.271,-.613)
	await panorama("bed",Vector3(2.695,4.821,-3.457))
	to_upper(2.692,-1.149)
	await panorama("headboard",Vector3(2.417,4.812,-3.855))
	to_upper(.782,-1.295)
	to_upper(.707,-2.49)
	tap(KEY_E)
	tick(26)
	check(not c.space.light_enabled,"bed lamp")
	await panorama("dark",Vector3(3.305,4.627,-3.451))
	to_upper(.691,-1.137)
	to_upper(-1.002,-1.054)
	to_upper(-1.083,1.82)
	to_upper(1.246,1.886)
	await panorama("sew",Vector3(3.107,4.562,2.717))
	to_upper(1.346,2.704)
	to_upper(2.809,2.758)
	p.camera.fov=41.
	await panorama("hat",Vector3(2.871,4.479,3.942))
	tap(KEY_E)
	tick(45)
	await panorama("thread",Vector3(2.865,4.39,3.798))
	tick(54)
	check(c.space.blossom and c.space.flower.position.distance_to(c.space.pins.ribbon)<.001,"blue ribbon")
	to_upper(1.27,2.729)
	to_upper(1.19,1.861)
	to_upper(-1.093,1.868)
	to_upper(-1.08,2.564)
	to_upper(-2.866,2.526)
	p.camera.fov=69.
	tap(KEY_E)
	tick(137)
	check(c.space.faucet and c.space.sketch.visible and c.space.steam_tap.playing,"shower")
	await panorama("shower",Vector3(-3.89,4.814,3.171))
	await panorama("mirror",Vector3(-3.91,5.124,1.376))
	tap(KEY_E)
	to_upper(-1.057,2.566)
	to_upper(-1.005,5.513)
	await panorama("view",Vector3(-.364,4.516,9.533))
	to_upper(-1.19,6.329)
	await panorama("sun",Vector3(2.017,4.454,5.231))
	to_upper(2.171,6.484)
	p.camera.fov=49.
	await panorama("tea",Vector3(2.076,4.398,5.524))
	tap(KEY_E)
	tick(68)
	await panorama("pour",Vector3(2.076,4.475,5.524))
	tick(105)
	check(c.space.tea_level>.99,"served")
	to_upper(-1.083,6.401)
	to_upper(-1.021,4.825)
	tap(KEY_F)
	to_upper(-1.067,-3.162)
	go(1.947,-3.604)
	go(4.073,-3.61)
	go(4.081,3.347)
	check(c.local_player(g).y<.1,"downstairs")
	go(2.123,3.273)
	go(1.913,.426)
	go(.167,.487)
	go(.13,1.223)
	for i in 3600:
		if k.stage==0:break
		tick()
	check(in_air==0 and jumps==0 and total_levels.size()>=10,"Continuous contact through all rooms")
	print("total=",frames," air=",in_air," jumps=",jumps," levels=",total_levels," stage=",k.stage, " where ",k.origin)
	check(k.stage==0,"landing")
	tap(KEY_L)
	tick(480)
	check(not c.aboard() and p.collision_mask==3,"back on meadow")
	tap(KEY_E)
	tick(398)
	check(c.inside(),"Board a second time")
	g.reset_meadow()
	tick(2)
	check(not c.active() and not c.space.deck.visible and not dock.visible and p.collision_mask==3,"Reset removes the car and restores the player")
	g.player.rotation.y=PI*.5
	tap(KEY_L)
	tick(373)
	print("after reset ",c.stage," ",g.mode," ",k.stage," ",g.status," ",k.origin," ",p.position)
	check(c.available(g),"Second call after reset")
	g.travel_to("coast")
	check(not c.active() and not dock.visible and p.collision_mask==3,"Switch region with car out")
	g.travel_to("meadow")
	print("HOWL CABIN ",fail," failed")
	g.queue_free()
	for j in 7:await process_frame
	quit(1 if fail else 0)
