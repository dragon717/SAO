extends SceneTree
## Fifteen-second unbroken inspection of the live collision/grip path.
## --load=wood | pipe | tree | rail. No direct changes to the claw, cargo or lift.
var directory:=OS.get_environment("SAO_SHOTS")
var game
var k
var g
var take:="tree"
var cam:Camera3D
var cargo:bool
var start:int
var code:int
var anchor:Vector3
var last_step:=-1
var achieved:=false
var drift:=0.
var sway:=0.
var actual_lift:=0.
var focus:=Vector3.ZERO

func _initialize():call_deferred("run")

func key(button:int,down:=true):
	var event:=InputEventKey.new()
	event.physical_keycode=button
	event.pressed=down
	game._unhandled_input(event)

func tap(button:int):
	key(button)
	key(button,false)

func command(n:int):
	if cargo:
		if n==32:tap(code)
		if n==215 or n==485:tap(KEY_SPACE)
		if n==437:key(KEY_W)
		if n==466:key(KEY_W,false)
		if n==795:tap(code)
	elif n==0:tap(code)

func camera(t:float,point:Vector3):
	var core:Vector3=k.origin+Vector3.UP*(8.2+k.flight.height)
	if not cargo:
		var steel:=take=="rail"
		var dock:Vector3=g.moor_at
		dock.y=game.land.height_at(dock.x,dock.z)+.13
		var closeup:=smoothstep(.08,3.48,t)
		var open:=smoothstep(5.85,8.76,t)
		var follow:=smoothstep(7.68,10.55,t)
		var step:=smoothstep(10.76,13.95,t)
		var angle:=smoothstep(2.56,6.2,t)
		var start_view:=core+Vector3(17.,5.7,-29.6) if not steel else core+Vector3(19.,6.5,30.)
		var close_view:=anchor+Vector3(3.1+2.1*angle,1.05-angle*1.16,-5.2+1.42*angle)
		if steel:close_view=anchor+Vector3(2.8+1.28*angle,1.35-.87*angle,4.75-1.21*angle)
		var end_view:=dock+Vector3(5.4-step*3.2,3.0-follow*1.59,-5.93+step*1.13)
		if steel:end_view=dock+Vector3(7.98+step*.83,3.14-follow*1.9,-3.2+step*.24)
		var eye:=start_view.lerp(close_view,closeup).lerp(end_view,open)
		var aim:=core.lerp(anchor+Vector3.UP*(.83-.54*angle),closeup)
		var floor_aim:=dock+Vector3.UP*(5.6-follow*4.16)+Basis(Vector3.UP,k.yaw).x*step*1.75
		aim=aim.lerp(floor_aim,open)
		cam.position=eye
		cam.look_at(aim,Vector3.UP)
		cam.fov=44.+open*4.
	else:
		var steel:=take=="pipe"
		var pan:=smoothstep(.1,3.25,t)
		var up:=smoothstep(2.83,6.25,t)
		var orbit:=smoothstep(4.9,10.3,t)
		var land:=smoothstep(10.4,13.7,t)
		var high:=up*(1.-land)
		var close_eye:=Vector3(3.71-pan,1.28-pan*.75,-5.73+pan*.7)
		if steel:close_eye=Vector3(5.93,1.25,-.83+pan*1.58)
		var az:=2.47+.78*orbit if not steel else .40-.42*orbit
		var wide_eye:=Vector3(sin(az)*34.,.1+6.4*orbit,cos(az)*34.)+core
		var near_point:=point+Vector3.UP*(.63+.47*land)
		var eye:=near_point+close_eye.lerp(Vector3(5.2,1.27,.3) if steel else Vector3(3.8,.52,-6.8),land)
		cam.position=eye.lerp(wide_eye,high)
		cam.position.y=maxf(cam.position.y,game.land.height_at(cam.position.x,cam.position.z)+1.23)
		cam.look_at(near_point.lerp(core,high),Vector3.UP)
		cam.fov=43.+high*.8
	cam.current=true

func run():
	if directory.is_empty() or DisplayServer.get_name()=="headless":
		quit(2)
		return
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--load="):take=arg.get_slice("=",1)
	var sample:bool="--check-angles" in OS.get_cmdline_user_args()
	var slot:=["wood","pipe","tree","rail"].find(take)
	assert(slot>=0)
	cargo=slot<2
	code=[KEY_G,KEY_J,KEY_F,KEY_T][slot]
	start=0 if cargo else 210
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	game.hud.hide()
	game.guests.hide()
	game.flight.opening=1.
	game.next_style()
	k=game.keep
	g=k.grasp
	cam=game.vista
	root.msaa_3d=Viewport.MSAA_4X
	if not sample:
		k.hull.enamel.set_shader_parameter("paint",load(k.hull.HD))
		k.hull.sharp=true
	game.player.rotation.y=PI*.5
	tap(KEY_E)
	anchor=g.stock.at(slot).origin
	focus=anchor
	for n in start:
		command(n)
		game._physics_process(1./60.)
	camera(0.,anchor)
	for warm in 8:await RenderingServer.frame_post_draw
	for frame in 900:
		var n:=frame+start
		if game.mode=="pause":
			game.begin()
			if cargo and n>437 and n<466:key(KEY_W)
		command(n)
		if n==786 and not cargo:game.flight.awaken(game,Vector3(game.land.stream_x(3.),-.17,3.))
		game._physics_process(1./60.)
		var point:Vector3=g.stock.at(slot).origin
		focus=focus.lerp(point,.24)
		camera(frame/60.,focus)
		if g.clamped:
			var b:Transform3D=k.hull.legs.get_bone_global_pose(g.foot*3+3)
			drift=maxf(drift,point.distance_to((k.hull.global_transform*b*g.socket).origin))
			sway=maxf(sway,g.offset.length())
			actual_lift=maxf(actual_lift,point.y-anchor.y)
			if cargo and actual_lift>8. or not cargo and g.lift.occupied():achieved=true
		if frame%60==0 or frame==899 or last_step!=g.state:
			print("FRAME ",frame," ",k.pilot," action ",g.state," flight ",k.stage," altitude ",k.flight.height," offset ",g.offset.length()," lift ",g.lift.progress)
		last_step=g.state
		if not sample or frame%30==0 or frame==899:
			await RenderingServer.frame_post_draw
			if sample:root.get_texture().get_image().save_jpg(directory.path_join("angle%03d.jpg"%frame),.94)
	var ok:bool=achieved and drift<.005 and (not g.clamped if cargo else g.clamped and sway>.1)
	print("HOWL ",take," take ",ok," claw slip ",drift," speed-induced sway ",sway," raised ",actual_lift)
	game.sound.muted=true
	k.effects.silence()
	for i in 18:await process_frame
	game.queue_free()
	for i in 4:await process_frame
	quit(0 if ok else 1)
