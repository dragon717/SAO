extends SceneTree
## A deterministic, input-driven visit. No position assignments, alternate
## meadow, background images or room swaps. Only the head turn and lens
## are choreographed separately, just as walking and looking are in XR.
const DT:=1./60.
const UP:=Vector3.UP
const ATTIC=preload("res://scripts/world/howl/rooms.gd").ATTIC
var game
var p
var k
var c
var dock
var output:=OS.get_environment("SAO_SHOTS")
var preview:="--angles" in OS.get_cmdline_user_args()
var headless:=false
var record_frame:=0
var errors:=0
var held:=false
var path_length:=0.
var gaze:=Quaternion.IDENTITY
var previous:=Vector3.INF
var air_frames:=0
var highest:=0.
var location_log:={}
var yaw_rate_peak:=0.
var last_camera:Quaternion=Quaternion.IDENTITY
var focus_frames:=0
var log_file:FileAccess

func _initialize():call_deferred("run")

func ensure(ok:bool,name:String):
	if not ok:
		print("FAIL ",record_frame," ",name)
		errors+=1

func wake():
	if game.mode=="pause":
		game.begin()
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
		if held and c.inside():key(KEY_W,true)

func key(code:int,down:bool,physical:=false):
	var evt:=InputEventKey.new()
	evt.keycode=code
	evt.physical_keycode=code
	evt.pressed=down
	if physical:
		Input.parse_input_event(evt)
		Input.flush_buffered_events()
	else:game._unhandled_input(evt)

func tap(code:int):
	wake()
	key(code,true)
	key(code,false)

func button(moving:bool,physical:=false):
	if held==moving:return
	held=moving
	key(KEY_W,moving,physical)

func head(dir:Vector3,fov:float,factor:=1.):
	var target:=Basis.looking_at(dir,UP).get_rotation_quaternion()
	gaze=gaze.slerp(target,clampf(factor,0.,1.)).normalized()
	p.camera.global_basis=Basis(gaze)
	p.camera.fov=fov

func draw():
	var cam:=root.get_camera_3d()
	if cam:
		var q:=cam.global_basis.get_rotation_quaternion()
		var speed:=rad_to_deg(last_camera.angle_to(q))*60.
		if record_frame>0:yaw_rate_peak=maxf(yaw_rate_peak,speed)
		last_camera=q
		if log_file:
			var f:Vector3=-cam.global_basis.z
			log_file.store_line("%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3f,%.3f"%[record_frame,cam.global_position.x,cam.global_position.y,cam.global_position.z,f.x,f.y,f.z,cam.fov,speed])
	if c.inside():
		var foot:Vector3=c.local_player(game)
		if previous!=Vector3.INF:
			var d:=foot.distance_to(previous)
			path_length+=d
			if d>.112:ensure(false,"foot jump "+str(d))
		previous=foot
		if not p.is_on_floor():air_frames+=1
		location_log[c.title(foot)]=true
		if c.space.focus.current:focus_frames+=1
	highest=maxf(highest,k.flight.height)
	if not headless and (not preview or record_frame%27==0 or (record_frame>=230 and record_frame<=641 and record_frame%12==0)):
		await RenderingServer.frame_post_draw
		if preview:root.get_texture().get_image().save_jpg(output.path_join("n%04d.jpg"%record_frame),.96)
	record_frame+=1

func mark(label:String):
	print("AT %04d  %.3f "%[record_frame,record_frame*DT],label," ",c.local_player(game) if c.inside() else p.position," height ",k.flight.height," mode ",c.stage," room ", c.title(c.local_player(game)) if c.inside() else "")

func enter():
	mark("Call")
	tap(KEY_L)
	var car_heading:float=k.yaw+PI*.5
	var look_at_car:Vector3=dock.landing
	var yaw:=0.
	var aim_y:=0.
	for n in 292:
		wake()
		var t:=n*DT
		var u:=smoothstep(.51,3.12,t)
		var stop:Vector3=dock.landing+dock.axes.x*1.823
		var delta:Vector3=stop-p.position
		delta.y=0.
		var walk:=t>2.70 and delta.length()>.245 and t<4.63
		button(walk,true)
		if walk:p.rotation.y=atan2(-delta.x,-delta.z)
		elif t>4.62:p.rotation.y=car_heading
		game._physics_process(DT)
		if n<5:look_at_car=dock.landing+UP*1.121
		var top:Vector3=k.origin+UP*6.758
		var aim:Vector3=top.lerp(look_at_car,u)+UP*.34*smoothstep(3.226,4.671,t)
		var approach:Vector3=(aim-p.eye.global_position).normalized()
		approach=approach.slerp((-dock.axes.x-UP*.073).normalized(),smoothstep(3.72,4.85,t))
		head(approach,83.-14.*u,.18 if n else 1.)
		await draw()
	button(false,true)
	ensure(c.at_gate(game),"No gate from spawn")
	if errors:return
	p.rotation.y=car_heading
	p.pitch=-.073
	mark("Step aboard")
	tap(KEY_E)
	var angle0:float=p.rotation.y
	for n in 440:
		wake()
		game._physics_process(DT)
		var t:=n*DT
		var turn:=smoothstep(.391,4.152,t)
		yaw=angle0-PI*turn
		aim_y=-.083+.091*sin(PI*turn)-.084*sin(PI*smoothstep(1.26,4.101,t))
		head(Basis(UP,yaw)*Basis(Vector3.RIGHT,aim_y)*Vector3.FORWARD,69.-6.*smoothstep(3.48,5.486,t))
		if n==182:mark("Shaft")
		await draw()
		if c.inside():break
	ensure(c.inside(),"Did not enter")
	mark("Door")

func walk(span:float,x:float,z:float,look:Vector3,fov:float,label:String=""):
	if errors>4:return
	if label!="":mark(label)
	var goal:=Vector3(x,0,z)
	var nframes:=roundi(span*60.)
	var initial:float=p.camera.fov
	var begin:=gaze
	var initial_yaw:float=k.yaw
	var finish:=false
	# Use a stable aim over the entire move, including corners where the
	# traveller passes very close to the target. Avoid pivoting through 180°.
	var height:float=c.local_player(game).y
	if label=="Climb":height=2.89
	if z< -3. and x>3.1:height=3.44
	var arriving_eye:=goal+UP*(height+1.65)
	var heading:Basis=c.deck_frame.basis*Basis.looking_at(look-arriving_eye,UP)
	var last:Quaternion=heading.orthonormalized().get_rotation_quaternion()
	var arc:=rad_to_deg(begin.angle_to(last))
	if nframes<ceil(arc/76.*60.):nframes=ceili(arc/76.*60.)
	for i in nframes:
		wake()
		var u:=smoothstep(0.,1.,(i+1.)/nframes)
		var delta:Vector3=c.deck_frame*goal-p.position
		delta.y=0.
		if delta.length()<.155:finish=true
		if not finish:p.rotation.y=atan2(-delta.x,-delta.z)
		button(not finish)
		game._physics_process(DT)
		var ship:=Quaternion(UP,angle_difference(initial_yaw,k.yaw))
		var aim:=ship*begin.slerp(last,u)
		var curve:Vector3=aim*Vector3.FORWARD
		head(curve,lerpf(initial,fov,u),.243)
		await draw()
	button(false)
	var at:Vector3=c.local_player(game)
	var miss:=Vector2(x-at.x,z-at.z).length()
	ensure(miss<.188,"Walk to "+str(goal)+" at "+str(at)+" miss "+str(miss))

func look_for(span:float,look:Vector3,fov:float,label:String=""):
	var at:Vector3=c.local_player(game)
	await walk(span,at.x,at.z,look,fov,label)

func loft(span:float,x:float,z:float,look:Vector3,fov:float,label:String=""):
	var to:Vector3=ATTIC*Vector3(x,0,z)
	await walk(span,to.x,to.z,ATTIC*look,fov,label)

func fire():
	var look:Vector3=gaze*Vector3.FORWARD
	p.rotation.y=atan2(-look.x,-look.z)
	p.pitch=asin(look.y)
	p.update_camera(0.)
	tap(KEY_E)
	ensure(c.space.watching>=0.,"No hearth")
	mark("Eggshell")
	for i in 398:
		wake()
		game._physics_process(DT)
		gaze=p.camera.global_basis.get_rotation_quaternion()
		await draw()
	ensure(not c.space.focus.current and not c.space.hearth.shell.visible,"Hearth left active")

func detail(_cue:String):pass

func itinerary():
	await enter()
	if errors:return
	await walk(1.75,-.299,.926,Vector3(-.52,.938,-5.623),70.9,"Welcome")
	await look_for(1.52,Vector3(-.866,1.063,-5.641),66.181)
	await walk(2.658,.711,-3.07,Vector3(.769,.785,-5.046),56.4,"Stove")
	await look_for(.48,Vector3(.759,.775,-5.121),53.)
	await detail("hand")
	await fire()
	await walk(1.334,.467,-1.377,Vector3(-.532,1.011,-3.468),58.,"Table")
	await walk(1.268,-1.171,-1.212,Vector3(-1.941,.941,-2.519),53.)
	await look_for(1.387,Vector3(-2.011,.911,-2.662),46.)
	await detail("breakfast")
	await walk(1.015,-2.651,-.902,Vector3(-3.51,1.028,-2.732),53.,"Sofa")
	await look_for(1.21,Vector3(-4.314,1.107,-2.776),56.)
	await walk(.747,-3.477,-1.322,Vector3(-5.253,1.263,-2.627),63.)
	await walk(.985,-3.545,-2.486,Vector3(-5.136,1.474,-2.688),67.,"Window")
	await detail("window")
	tap(KEY_F)
	mark("Lift off")
	await look_for(4.352,Vector3(-5.254,1.379,-2.798),62.)
	await look_for(3.792,Vector3(-5.24,1.27,-3.763),60.)
	ensure(highest>11.97 and k.stage==3,"No flight at window")
	await walk(1.036,-3.451,-.898,Vector3(-4.407,1.238,-3.486),65.,"Cross the hall")
	await walk(1.253,-1.52,-.264,Vector3(-1.274,1.084,-4.062),65.)
	await walk(1.318,.554,.003,Vector3(2.679,1.334,-4.342),62.)
	await walk(.967,1.912,.326,Vector3(4.689,1.573,-1.468),62.)
	await walk(1.387,1.971,2.769,Vector3(3.987,2.169,-.576),64.,"Stair")
	await walk(.584,2.375,3.366,Vector3(4.182,2.297,-.408),64.)
	await walk(1.012,4.098,3.368,Vector3(4.094,2.921,-.818),63.)
	await walk(3.027,4.122,-1.448,Vector3(4.075,4.923,-5.14),59.5,"Climb")
	await walk(1.395,4.152,-3.578,Vector3(2.33,5.11,-3.608),62.)
	ensure(c.local_player(game).y>3.38,"Upstairs")
	await walk(1.329,1.947,-3.609,Vector3(1.463,5.128,-2.117),62.)
	await walk(1.446,1.583,-1.117,ATTIC*Vector3(-1.071,4.957,3.877),58.,"Gallery")
	await loft(1.17,-1.071,-1.187,Vector3(-.918,4.951,3.919),56.)
	await detail("door")
	await loft(1.58,1.194,-.897,Vector3(2.372,4.897,-2.796),67.,"Moon")
	await loft(.717,1.291,-.477,Vector3(2.753,4.825,-3.335),62.)
	await detail("pages")
	await loft(1.489,2.446,-1.206,Vector3(2.457,4.724,-3.497),53.)
	await look_for(1.59,ATTIC*Vector3(2.419,4.489,-3.218),43.,"Quilt")
	await loft(1.056,.716,-1.137,Vector3(2.571,4.976,-3.939),63.)
	await loft(1.067,-1.041,-1.095,Vector3(1.919,4.941,-2.169),64.)
	await loft(1.745,-1.072,1.891,Vector3(.771,4.91,2.875),61.,"Blue door")
	await loft(1.342,1.232,1.859,Vector3(3.278,4.783,2.481),66.)
	await loft(.729,1.324,2.736,Vector3(3.316,4.558,3.551),57.)
	await loft(.989,2.814,2.776,Vector3(2.921,4.426,3.826),43.,"Hat")
	tap(KEY_E)
	await look_for(2.079,ATTIC*Vector3(2.886,4.41,3.786),40.)
	ensure(c.space.blossom and c.space.flower_motion>.99,"Thread")
	await loft(1.021,1.271,2.769,Vector3(2.962,4.404,3.714),56.)
	await loft(.681,1.181,1.876,Vector3(.066,4.879,2.443),66.)
	await loft(1.382,-1.009,1.876,Vector3(-2.507,4.953,2.53),62.,"Bath door")
	await loft(.626,-1.056,2.571,Vector3(-2.743,4.817,2.624),67.)
	await loft(1.092,-2.78,2.566,Vector3(-4.174,4.817,3.185),72.)
	tap(KEY_E)
	await look_for(2.49,ATTIC*Vector3(-3.817,4.797,3.096),72.,"Shower")
	await detail("splash")
	await look_for(1.703,ATTIC*Vector3(-3.894,5.249,1.323),61.)
	ensure(c.space.sketch.visible,"Steam")
	await detail("mirror")
	tap(KEY_E)
	ensure(not c.space.faucet,"Close tap")
	await loft(1.078,-1.022,2.589,Vector3(-1.184,5.091,4.192),66.)
	await loft(1.724,-1.042,5.478,Vector3(-.613,4.73,8.813),63.,"Terrace")
	await detail("bay")
	await loft(.894,-1.186,6.337,Vector3(2.161,4.872,5.791),64.)
	await detail("laundry")
	await loft(1.908,2.082,6.527,Vector3(2.066,4.457,5.452),56.,"Tea")
	tap(KEY_E)
	await look_for(3.127,ATTIC*Vector3(2.169,4.425,5.445),48.)
	ensure(c.space.tea_level>.99,"Tea served")
	await detail("cake")
	await loft(1.647,-.643,6.475,Vector3(-1.434,4.481,8.979),62.,"Wind")
	tap(KEY_F)
	await return_at_dusk()
	mark("Final")

func return_at_dusk():
	for j in 44:
		await look_for(1.,ATTIC*Vector3(-1.25+.083*min(j,17),4.21-.044*min(j,16),9.626),64.)
		if k.stage==0:break
	await look_for(1.35,ATTIC*Vector3(.461,4.277,9.039),64.,"Settle")
	await detail("night")

func run():
	headless=DisplayServer.get_name()=="headless"
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.set_process_unhandled_input(false)
	game.begin()
	game.hud.hide()
	game.flight.opening=1.
	game.next_style()
	game.sound.muted=preview or headless
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	root.msaa_3d=Viewport.MSAA_4X
	k=game.keep
	c=k.cabin
	p=game.player
	dock=k.grasp.lift
	if not output.is_empty():log_file=FileAccess.open(output.path_join("actual.csv"),FileAccess.WRITE)
	var look:Vector3=k.origin+UP*6.758-p.eye.global_position
	p.rotation.y=atan2(-look.x,-look.z)
	p.pitch=asin(look.normalized().y)
	p.update_camera(0.)
	head(look,83.)
	if not headless:
		for i in 8:await RenderingServer.frame_post_draw
	await itinerary()
	ensure(highest>11.97 and path_length>42. and location_log.size()>=9,"Reach the full house")
	ensure(air_frames<3 and focus_frames>336,"Feet remain down and fire shot runs in game")
	ensure(k.stage==0 and c.inside(),"Complete landing")
	print("CABIN VISIT ",errors==0," errors=",errors," steps=",record_frame," distance=",path_length," air=",air_frames," focus=",focus_frames," peak=",highest," yaw_max=",yaw_rate_peak," rooms=",location_log.keys())
	if log_file:log_file.close()
	game.sound.muted=true
	game.keep.effects.silence()
	if not headless:
		for i in 11:await process_frame
	game.queue_free()
	for i in 5:await process_frame
	quit(0 if errors==0 else 1)
