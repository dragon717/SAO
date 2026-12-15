extends "res://tests/howl_passage_movie.gd"
## One physics tick, two independent Godot cameras, one sound track.
## The left view stays in the room, the right follows the actual casting.
var outer:SubViewport
var witness:Camera3D
var data_image:Image
var porch_id:=0
var still:=0
var opening_idx:=9
var checks:=0
var slip:=.0
var door_was_closed:=false
var window_departure:=false
var frame_mark:=0
var near_chart:=0
var recorded_pairs:=0
var exterior_error:=0.

func cameras():
	film=Camera3D.new()
	film.near=.042
	film.far=262.
	film.set_meta("field_observer",false)
	game.add_child(film)
	if headless:return
	outer=SubViewport.new()
	outer.name="ShellWitness"
	outer.size=Vector2i(root.get_visible_rect().size)
	outer.disable_3d=false
	outer.gui_disable_input=true
	outer.canvas_cull_mask=0
	outer.render_target_update_mode=SubViewport.UPDATE_ALWAYS
	outer.world_3d=game.get_world_3d()
	outer.msaa_3d=root.msaa_3d
	game.add_child(outer)
	witness=Camera3D.new()
	witness.near=.021
	witness.far=283.
	outer.add_child(witness)
	witness.current=true
	c.seam.observer=witness

func set_shot(lens:Camera3D,pose:Transform3D,eye:Vector3,look:Vector3,zoom:float):
	if not lens:return
	lens.fov=zoom
	lens.global_position=pose*eye
	lens.look_at(pose*look,UP)
	lens.current=true

func rail():
	var n:=record_frame
	var base:Transform3D=c.deck_frame
	var skin:Transform3D=c.seam.external(opening_idx)
	if opening_idx==9:
		var turn:=smoothstep(.0,258.,n)
		var ease:=smoothstep(11.,153.,n)
		var widen:=smoothstep(384.,547.,n)
		var door:=Vector3(4.133,4.758,-5.247)
		var eye:=Vector3(3.533+.651*turn-.673*widen,4.991-.073*turn+.118*widen,-2.739+.184*turn+.418*widen)
		set_shot(film,base,eye,door,69.-5.4*turn)
		var outside:=Vector3(5.297+.495*turn,5.417+.163*turn,-10.543+2.41*ease)
		outside+=Vector3(2.4,.89,-4.046)*widen
		var focus:=door+Vector3(.0,-.096,-.47*ease)
		set_shot(witness,skin,outside,focus,54.6+6.*turn)
	else:
		var u:=smoothstep(529.,867.,n)
		var eye:=Vector3(-2.121-.517*u,1.71+.277*u,-1.156-.156*u)
		var aim0:=Vector3(-4.411-.429*u,1.376,-2.827)
		set_shot(film,base,eye,aim0,66.)
		var arc:=smoothstep(791.,917.,n)
		var outside:=Vector3(-10.103+1.353*u-2.551*arc,2.15-.392*u+.388*arc,-4.48+.93*u-1.587*arc)
		set_shot(witness,skin,outside,Vector3(-5.169-1.49*arc,1.763-.809*arc,-3.015),57.-9.*u+15.*arc)

func pair() -> Image:
	var inside:=root.get_texture().get_image()
	var out0:=outer.get_texture().get_image()
	var size:=inside.get_size()
	if out0.get_size()!=size or inside.get_format()!=out0.get_format():push_error("Mismatched views")
	if not data_image:data_image=Image.create(2*size.x,size.y,false,inside.get_format())
	data_image.blit_rect(inside,Rect2i(Vector2i.ZERO,size),Vector2i.ZERO)
	data_image.blit_rect(out0,Rect2i(Vector2i.ZERO,size),Vector2i(size.x,0))
	data_image.fill_rect(Rect2i(size.x-1,0,2,size.y),Color("#1d2025"))
	return data_image

func draw():
	rail()
	if log_file:
		var a:=film.global_position
		var b:Vector3=witness.global_position if witness else Vector3.ZERO
		log_file.store_line("%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f"%[record_frame,opening_idx,a.x,a.y,a.z,b.x,b.y,b.z,c.space.panels.Lookout.open,c.space.doors.sashes[0].open])
	if opening_idx==9:
		var deck:Node3D=c.seam.outer.permanent.get_node("North/NorthLookout")
		var rest:Transform3D=c.seam.external(9)*c.space.deck.get_node("NorthLookout").transform
		var drift:=deck.global_position.distance_to(rest.origin)
		slip=maxf(slip,drift)
		if not deck.is_visible_in_tree() or deck.get_instance_id()!=porch_id:errors+=1
		if record_frame>197 and c.space.panels.Lookout.open<.002:still+=1
	if not headless and (not preview or record_frame%9==0):
		await RenderingServer.frame_post_draw
		for lens in c.seam.eyes:
			if lens.used:exterior_error=maxf(exterior_error,lens.offset_error)
		if preview:pair().save_jpg(output.path_join("n%04d.jpg"%record_frame),.96)
		recorded_pairs+=1
	record_frame+=1
	take_index+=1
	checks+=1

func turn_to(toward:Vector3,ticks:int):
	var direction:Vector3=c.deck_frame*toward-p.eye.global_position
	var from:float=p.rotation.y
	var to:=atan2(-direction.x,-direction.z)
	var start:float=p.pitch
	for j in ticks:
		var progress:=smoothstep(0.,1.,(j+1.)/ticks)
		p.rotation.y=lerp_angle(from,to,progress)
		p.pitch=lerpf(start,asin(direction.normalized().y),progress)
		p.update_camera(0.)
		await cycle(1)

func prepare_landing():
	await setup_entry()
	tap(KEY_Y)
	await move_to(1.876,.223)
	await move_to(2.211,2.035)
	aim(Vector3(4.07,1.474,2.025))
	tap(KEY_SPACE)
	await cycle(86)
	await move_to(4.111,.935)
	await move_to(4.123,-1.32)
	await move_to(4.143,-3.526)
	await cycle(17)
	aim(c.space.pins.lookout)
	await cycle(6)
	porch_id=c.seam.outer.permanent.get_node("North/NorthLookout").get_instance_id()

func until(n:int):
	if record_frame>n:ensure(false,"Shot too long, reached "+str(record_frame)+" before "+str(n))
	else:await cycle(n-record_frame)

func itinerary():
	segment("Both sides of the arched door",9)
	var door:Dictionary=c.space.panels.Lookout
	await cycle(35)
	tap(KEY_E)
	await cycle(64)
	ensure(door.open>.99,"Handle opens door")
	await move_to(4.128,-6.487)
	await turn_to(door.center+UP*.22,37)
	print("OUTSIDE ",record_frame," ",c.local_player(game))
	tap(KEY_E)
	await cycle(103)
	door_was_closed=door.latched and door.open<.003
	ensure(door_was_closed,"Close from the outer deck")
	await until(372)
	aim(c.space.pins.lookout)
	tap(KEY_E)
	await cycle(62)
	ensure(door.open>.989,"Reopen for the return")
	await move_to(4.142,-3.518)
	await until(552)
	ensure(c.local_player(game).z> -4.,"Back inside")
	ensure(still>=22 and slip<.001,"The permanent lookout does not toggle with the door")
	segment("Window setup",-1)
	tap(KEY_Y)
	# Walk downstairs and cross the room in the same game. Omit the walk
	# between the two takes. Both cameras skip the very same interval.
	await move_to(4.131,-2.773)
	await move_to(4.112,1.715)
	await move_to(4.097,3.332)
	await move_to(1.946,3.233)
	await move_to(1.937,.272)
	await move_to(.182,.16)
	await move_to(-1.716,.037)
	await move_to(-3.383,-.895)
	await move_to(-3.537,-2.626)
	tap(KEY_F)
	await cycle(492)
	aim(c.space.pins.window0)
	await cycle(9)
	opening_idx=0
	segment("Both sides of the casement",6)
	await cycle(18)
	tap(KEY_E)
	await cycle(68)
	ensure(c.space.doors.sashes[0].open>.99,"Open the brass catch")
	aim(c.space.pins.window0)
	tap(KEY_E)
	await cycle(75)
	ensure(c.space.doors.sashes[0].open<.002,"Close behind the same copper sill")
	await cycle(6)
	aim(c.space.pins.window0)
	tap(KEY_E)
	tap(KEY_B)
	await cycle(67)
	ensure(c.space.doors.sashes[0].open>.99,"Re-open for the crossing")
	print("WINDOW TEAM ",c.local_player(game)," ",team.guest_at," ",team.following)
	aim(c.space.pins.window0)
	tap(KEY_SPACE)
	await until(900)
	window_departure=team.hero.dropping or team.hero.landed
	ensure(window_departure and c.seam.last_slot==0,"Character emerges through the matching painted bay")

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
	dock=k.grasp.lift
	team=c.crossing
	cameras()
	await prepare_landing()
	if not output.is_empty():log_file=FileAccess.open(output.path_join("actual.csv"),FileAccess.WRITE)
	cut=9
	rail()
	if not headless:
		for i in 8:await RenderingServer.frame_post_draw
	if not errors:await itinerary()
	if log_file:log_file.close()
	ensure(record_frame==900 and errors==0 and exterior_error<.001,"Paired frame verification")
	print("DUAL TAKE ",errors==0," frames=",record_frame," checks=",checks," views=",recorded_pairs," closed=",still," distance=",slip," projection=",exterior_error," slot=",c.seam.last_slot)
	c.seam.observer=null
	game.sound.muted=true
	game.keep.effects.silence()
	if not headless:
		for i in 12:await process_frame
	game.queue_free()
	for i in 5:await process_frame
	quit(0 if errors==0 else 1)
