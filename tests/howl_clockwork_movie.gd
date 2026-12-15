extends "res://tests/howl_cabin_movie.gd"
## Fifteen continuous seconds in the meadow, four camera marks.
## Walking, salute, star and both lift directions use game controls.
var film:Camera3D

func rail(t:float):
	var axes:=Basis(UP,k.yaw)
	var base:Vector3=k.origin
	var point:=Vector3.ZERO
	var aim:=Vector3.ZERO
	var fov:=50.
	if t<2.407:
		var u:=smoothstep(-.44,2.886,t)
		var angle:=lerpf(-.728,-.136,u)
		point=Vector3(cos(angle),0,sin(angle))*lerpf(24.86,19.77,u)+UP*lerpf(7.67,9.745,u)
		aim=Vector3(1.+3.*u,8.92-.63*u,.18)
		fov=lerpf(47.,38.41,u)
	elif t<3.978:
		var u:=smoothstep(2.131,3.657,t)
		var slide:=smoothstep(2.,5.316,t)
		point=Vector3(9.306+10.334*u,10.64-5.98*u,-11.281+4.268*slide)
		aim=Vector3(6.84+11.246*u,8.605-7.511*u+1.02*sin(u*PI),1.361*(1.-u))
		fov=53.-12.5*slide
	elif (3.978<=t and t<5.18) or t>13.593:
		var u:=smoothstep(13.158,16.212,t) if t>13. else .57-.495*smoothstep(3.86,5.541,t)
		point=Vector3(24.17+u*2.33,4.387+u*1.36,-18.62)
		aim=Vector3(.0,8.44,.34)
		fov=39.3
	elif t<6.552 or t>=12.12:
		var u:=t-5.18 if t<7. else 15.-t
		point=Vector3(1.19+.285*u,.477+.09*u,-.562+.182*u)
		aim=Vector3(.071,4.97,.0)
		fov=84.8-3.5*u
	else:
		var u:=smoothstep(6.32,12.14,t)
		var lift:=clampf((dock.car.position.y-base.y)/4.7,0.,1.)
		var near:=smoothstep(6.517,8.954,t)*(1.-smoothstep(10.5,12.063,t))
		var a:=lerpf(-.363,.242,u)
		point=Vector3(7.24*cos(a),.714+near*.523,7.24*sin(a))
		aim=Vector3(0.,1.629+lift*2.17,0.)
		fov=59.3-18.9*near
	film.current=true
	film.fov=fov
	film.position=base+axes*point
	film.look_at(base+axes*aim,UP)
	gaze=film.global_basis.get_rotation_quaternion()

func itinerary():
	var salute:=false
	var opened:=false
	var dropped:=false
	for n in 900:
		wake()
		match n:
			0:button(true)
			14:tap(KEY_N)
			69:button(false)
			113:tap(KEY_K)
			317:tap(KEY_L)
			573:tap(KEY_L)
			827:tap(KEY_E)
			832:tap(KEY_N)
		game._physics_process(DT)
		rail(n*DT)
		salute=salute or k.hull.works.smile>.83
		opened=opened or k.hull.works.opening>.992
		dropped=dropped or (dock.visible and dock.progress>3.77)
		if n%30==0:print("EXT ",n," dock ",dock.progress," plate ",k.hull.works.opening," impact ",k.spell.hits," step ",k.contacts)
		await draw()
	ensure(salute and k.spell.hits==1 and k.contacts>0,"Life, step and star impact")
	ensure(opened and dropped and not dock.visible and not c.active(),"Call, land and retract car on time")
	ensure(k.hull.works.scales[0].position.length()<.0001,"Close on the original skin")

func run():
	headless=DisplayServer.get_name()=="headless"
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.set_process_unhandled_input(false)
	game.begin()
	game.hud.hide()
	game.guests.hide()
	game.flight.opening=1.
	game.next_style()
	game.sound.muted=preview or headless
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	root.msaa_3d=Viewport.MSAA_4X
	k=game.keep
	p=game.player
	c=k.cabin
	dock=k.grasp.lift
	film=Camera3D.new()
	film.near=.041
	film.far=307.
	game.add_child(film)
	if not headless:
		k.hull.enamel.set_shader_parameter("paint",load(k.hull.HD))
		k.hull.sharp=true
	p.rotation.y=PI*.5
	tap(KEY_E)
	rail(0.)
	if not output.is_empty():log_file=FileAccess.open(output.path_join("actual.csv"),FileAccess.WRITE)
	if not headless:
		for i in 8:await RenderingServer.frame_post_draw
	await itinerary()
	if log_file:log_file.close()
	print("WORKSHOP EXTERIOR ",errors==0," steps=",record_frame," errors=",errors)
	game.sound.muted=true
	game.keep.effects.silence()
	if not headless:
		for i in 13:await process_frame
	game.queue_free()
	for i in 5:await process_frame
	quit(0 if errors==0 else 1)

