extends "res://tests/howl_cabin_movie.gd"
## In-game dolly shots of two real traversals. Only the camera leaves the
## player's head. Setup intervals use the same input route between shots.
var film:Camera3D
var team
var cut:=-1
var take_index:=0
var follow_anchor:=Transform3D.IDENTITY
var follow:=Vector3.ZERO
var stamped:=false
var worst_scale:=0.
var checked:=0

func frame(at:Vector3,point:Vector3,fov:=63.):
	film.fov=fov
	var anchor:Transform3D=c.deck_frame
	var outer:=cut in [3,4,6,7,11,12]
	film.set_meta("field_observer",outer)
	if outer:anchor=c.seam.external(9 if cut in [11,12] else 8 if cut in [3,4] else 0)
	film.global_position=anchor*at
	film.look_at(anchor*point,UP)
	film.current=true

func rail():
	var t:=take_index*DT
	var pos:Vector3=c.local_player(game) if c.inside() else Vector3.ZERO
	match cut:
		0:
			var u:=smoothstep(.21,2.756,t)
			frame(Vector3(3.018+u*.539,1.426+.484*u,4.011),Vector3(2.89+.326*u,1.231+.192*u,1.843),67.)
		1:
			frame(Vector3(4.913,pos.y+1.117,pos.z-.703),Vector3(4.114,pos.y+.198,pos.z+.031),65.)
		2:
			frame(Vector3(4.746,4.338,.032),Vector3(4.072,3.671,-1.768-1.156*smoothstep(.0,1.428,t)),64.)
		3:
			var u:=smoothstep(.17,4.624,t)
			frame(Vector3(-14.058-1.349*u,5.524+.596*u,-5.223-.618*u),Vector3(-7.728-.864*u,4.642,-.534),46.)
		4:
			var u:=smoothstep(.0,2.536,t)
			frame(Vector3(-11.681-.743*u,5.096+.126*u,-4.487-.381*u),Vector3(-9.524-1.245*u,4.661,-1.098),62.)
		5:
			fall_cam()
		6:
			frame(Vector3(-7.026-.49*smoothstep(.0,2.7,t),1.614+.153*sin(t*1.52),-3.082-.856*smoothstep(.03,2.8,t)),Vector3(-5.042,1.638,-2.871),58.)
		7:
			var u:=smoothstep(.0,2.428,t)
			frame(Vector3(-7.243-.346*u,1.755-.292*u,-5.309),Vector3(-5.397-.639*u,1.332,-3.01),63.)
		8:fall_cam()
		9:
			var u:=smoothstep(0.,1.8,t)
			frame(pos+UP*1.65,Vector3(4.122,4.761+u*.147,-5.219),85.)
		10:
			frame(pos+UP*1.612,Vector3(4.135,4.022,-12.52),73.)
		11:
			var u:=smoothstep(.0,2.311,t)
			frame(Vector3(5.629+.204*u,5.306,-7.499-.117*u),Vector3(4.23,4.788,-5.644),66.)
		12:
			var u:=smoothstep(.0,2.24,t)
			frame(Vector3(4.367-.163*u,5.28,-8.216),Vector3(4.125,4.721,-5.337),59.)

func fall_cam():
	film.set_meta("field_observer",true)
	# Follow each jumper in turn. They may be an entire deck height
	# apart, so a midpoint view can follow empty air between them.
	if not stamped:
		follow_anchor=c.deck_frame
		stamped=true
	var mid:Vector3=p.global_position+UP*.912
	var companion:Vector3=team.visitor.global_position+UP*.916
	var distance:=5.376
	var direction:=follow_anchor.basis*Vector3(-.341,.237,-.891)
	if cut==8:
		direction=Vector3(-.479,.225,-.892)
		if take_index>=83:
			mid=companion.lerp(mid,.41*smoothstep(100.,146.,take_index))
			direction=Vector3(.035,.134,-1.)
			distance=6.005
	elif take_index>=57:
		direction=Vector3(.76,.279,-.728)
		mid=companion.lerp(mid,.5*smoothstep(77.,112.,take_index))
		distance=5.17
	var camera:Vector3=mid+direction*distance
	camera.y=maxf(camera.y,game.land.height_at(camera.x,camera.z)+1.063)
	film.current=true
	film.fov=58.
	film.global_position=camera
	film.look_at(mid,UP)

func draw():
	rail()
	for actor in [p.avatar.rig,team.visitor]:
		if not actor:continue
		var sk:Skeleton3D=actor.skeleton
		for j in sk.get_bone_count():
			var rest_scale:=sk.get_bone_global_rest(j).basis.get_scale()
			worst_scale=maxf(worst_scale,sk.get_bone_global_pose(j).basis.get_scale().distance_to(rest_scale))
			checked+=1
	if log_file:
		var q:=film.global_position
		var ray:Vector3=-film.global_basis.z
		log_file.store_line("%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.3f,%d"%[record_frame,q.x,q.y,q.z,ray.x,ray.y,ray.z,film.fov,cut])
	if not headless and (not preview or take_index%8==0):
		await RenderingServer.frame_post_draw
		if preview:root.get_texture().get_image().save_jpg(output.path_join("n%04d.jpg"%record_frame),.96)
	record_frame+=1
	take_index+=1

func segment(label:String,id:int):
	stamped=false
	take_index=0
	cut=id
	print("SHOT ",record_frame," ",label," local=",c.local_player(game) if c.inside() else p.position)

func cycle(count:int):
	for i in count:
		wake()
		game._physics_process(DT)
		if cut>=0:await draw()

func aim(at:Vector3):
	var dir:Vector3=(c.deck_frame*at-p.eye.global_position).normalized()
	p.rotation.y=atan2(-dir.x,-dir.z)
	p.pitch=asin(dir.y)
	p.update_camera(0.)

func move_to(x:float,z:float):
	if errors>1:return
	var target:=Vector3(x,0.,z)
	var ticks:=0
	button(true)
	while ticks<358 and c.inside():
		var q:Vector3=target-c.local_player(game)
		q.y=0.
		if q.length()<.143:break
		var dir:Vector3=c.deck_frame.basis*q
		p.rotation.y=atan2(-dir.x,-dir.z)
		await cycle(1)
		ticks+=1
	button(false)
	await cycle(12)
	var error:Vector3=c.local_player(game)-target
	ensure(Vector2(error.x,error.z).length()<.209,"Cannot walk to "+str(target)+" actual "+str(c.local_player(game)))

func setup_entry():
	cut=-1
	wake()
	game.sound.muted=true
	tap(KEY_L)
	await cycle(280)
	var stop:Vector3=dock.car.to_global(Vector3(1.862,.032,0.))
	button(true,true)
	for i in 166:
		var toward:Vector3=stop-p.global_position
		toward.y=.0
		if toward.length()<.237:break
		p.rotation.y=atan2(-toward.x,-toward.z)
		await cycle(1)
	button(false,true)
	await cycle(14)
	ensure(c.at_gate(game),"Reach platform")
	if errors:return
	tap(KEY_E)
	await cycle(391)
	ensure(c.inside(),"Enter from the meadow")
	tap(KEY_V)
	tap(KEY_Y)
	await cycle(8)
	ensure(team.walking_together and p.third_person,"Two travellers on deck")
	await move_to(.176,.228)
	game.sound.muted=preview or headless

func north_door():
	var d:Dictionary=c.space.panels.Lookout
	tap(KEY_Y)
	tap(KEY_V)
	aim(c.space.pins.lookout)
	segment("The door at the stair",9)
	await cycle(23)
	ensure(not d.request,"Start with the arched door closed")
	tap(KEY_E)
	await cycle(69)
	ensure(d.open>.99,"Brass handle on the stair landing")
	segment("Through the arch",10)
	await move_to(4.132,-6.453)
	await cycle(31)
	tap(KEY_V)
	aim(d.center+UP*.213)
	segment("Close from outside",11)
	await cycle(16)
	tap(KEY_E)
	await cycle(106)
	ensure(d.latched and d.open<.01,"Step aside and shut the door")
	segment("Return through the arch",12)
	aim(c.space.pins.lookout)
	await cycle(13)
	tap(KEY_E)
	await cycle(67)
	ensure(d.open>.99,"Outer handle")
	await move_to(4.135,-3.611)
	tap(KEY_Y)
	ensure(team.following,"Traveller rejoins")

func itinerary():
	segment("Side of stair",0)
	await cycle(18)
	tap(KEY_SPACE)
	await cycle(82)
	ensure(team.hero.count==1,"Side mount")
	await move_to(4.116,.985)
	for i in 68:
		if team.guest.count==1:break
		await cycle(1)
	await cycle(8)
	ensure(team.guest.count==1,"Guest side mount")
	segment("Treads",1)
	await move_to(4.144,-1.32)
	segment("Stair landing",2)
	await move_to(4.14,-3.493)
	await cycle(22)
	ensure(team.hero.feet.peak_vertical<.021 and team.guest.feet.peak_vertical<.021,"Soles flush on contact")
	await north_door()
	segment("Between stair and door",-1)
	await move_to(1.957,-3.694)
	await move_to(1.574,-1.08)
	await move_to(-.446,-1.07)
	await move_to(-3.402,-1.062)
	await move_to(-6.934,-1.064)
	aim(c.space.pins.extension)
	tap(KEY_V)
	await cycle(4)
	aim(c.space.pins.extension)
	await cycle(5)
	tap(KEY_E)
	tap(KEY_V)
	await cycle(2)
	segment("Winding out the balcony",3)
	await cycle(196)
	ensure(c.space.terrace.supported,"Open balcony")
	await move_to(-9.941,-1.073)
	aim(Vector3(-13.,4.45,-1.076))
	segment("Guard rail",4)
	await cycle(23)
	tap(KEY_SPACE)
	await cycle(92)
	ensure(team.hero.dropping or team.hero.landed,"Over the balcony")
	segment("Over the side",5)
	await cycle(151)
	ensure(team.hero.landed and team.guest.landed,"Both reach the field")
	segment("New entry",-1)
	if errors:return
	game.reset_meadow()
	game.flight.opening=1.
	await setup_entry()
	await move_to(-1.706,.039)
	await move_to(-3.368,-.898)
	await move_to(-3.544,-2.616)
	tap(KEY_V)
	aim(c.space.pins.window0)
	await cycle(4)
	tap(KEY_E)
	tap(KEY_V)
	await cycle(86)
	ensure(c.space.doors.sashes[0].open>.99,"Open casement")
	tap(KEY_F)
	await cycle(602)
	aim(c.space.pins.window0)
	segment("Sill",6)
	await cycle(19)
	tap(KEY_SPACE)
	await cycle(91)
	ensure(team.hero.busy(),"First on sill")
	segment("Through the window",7)
	await cycle(42)
	ensure(team.guest.busy() or team.guest.landed,"Second on sill")
	segment("Back to the meadow",8)
	await cycle(179)
	ensure(team.hero.landed and team.guest.landed and not c.active(),"Restore world input after landing")
	print("FLIGHT END ",p.position," escort ",team.guest.last_contact)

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
	game.sound.muted=true
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	root.msaa_3d=Viewport.MSAA_4X
	k=game.keep
	p=game.player
	c=k.cabin
	team=c.crossing
	dock=k.grasp.lift
	film=Camera3D.new()
	film.near=.039
	film.far=321.
	game.add_child(film)
	await setup_entry()
	if not errors:
		await move_to(1.884,.221)
		await move_to(2.201,1.998)
		aim(Vector3(3.9,1.476,2.026))
		await cycle(29)
	if not output.is_empty():log_file=FileAccess.open(output.path_join("actual.csv"),FileAccess.WRITE)
	cut=0
	rail()
	if not headless:
		for i in 8:await RenderingServer.frame_post_draw
	if not errors:await itinerary()
	if log_file:log_file.close()
	ensure(worst_scale<.001,"Armature scale changed")
	print("Checked bone transforms ",checked," worst scale ",worst_scale)
	print("PASSAGE TAKE ",errors==0," steps=",record_frame," errors=",errors)
	game.sound.muted=true
	game.keep.effects.silence()
	if not headless:
		for i in 13:await process_frame
	game.queue_free()
	for i in 6:await process_frame
	quit(0 if errors==0 else 1)
