extends "res://tests/howl_passage_movie.gd"
## One continuous lens move. Start on the breakfast curtains, pull out to
## the flying castle, round the brow and approach the stair-side loggia.
const TOTAL:=1800
var far_seen:=false
var start_range:=.0
var last_range:=.0
var far_range:=.0
var prior_eye:=Vector3.INF
var prior_dir:=Vector3.INF
var speed_peak:=.0
var degrees_peak:=.0
var minimum_clearance:=INF

func rail():
	var t:=record_frame*DT
	var pose:Transform3D=k.hull.global_transform
	var west:Transform3D=c.seam.links[0].b
	var east:Transform3D=c.seam.links[9].b
	var a:=pow(smoothstep(.869,13.919,t),1.76)
	var b:=1.-pow(1.-smoothstep(16.27,29.411,t),1.898)
	var v:=smoothstep(4.671,25.61,t)
	var angle:=lerpf(-1.168,1.311,v)
	var rad:=31.861+sin(v*PI)*2.419
	var top:=6.043-2.937*sin(PI*v)+.949*sin(TAU*v)
	var arc:=Vector3(cos(angle)*rad,top,sin(angle)*rad)
	var opening:=west*Vector3(.236-.441*smoothstep(.0,6.51,t),.107,-1.117)
	var ending:=east*Vector3(-.29+.185*smoothstep(24.,30.,t),.371,-3.155)
	var eye:=opening.lerp(arc,a).lerp(ending,b)
	var origin:=west*Vector3(.018,-.014,.0)
	var house:=Vector3(.389,-.937+.731*sin(v*PI),.277)
	var post:=east*Vector3(.0,-.032,-.419)
	var aim:=origin.lerp(house,smoothstep(3.994,13.18,t)).lerp(post,smoothstep(16.88,27.746,t))
	var field:=lerpf(38.98,45.947,smoothstep(1.82,12.,t))
	field=lerpf(field,45.67,smoothstep(17.,27.,t))
	film.fov=field
	film.global_position=pose*eye
	film.look_at(pose*aim,UP)
	film.current=true
	film.set_meta("field_observer",true)
	var ray:Vector3=-film.global_basis.z
	if prior_eye!=Vector3.INF:
		speed_peak=maxf(speed_peak,prior_eye.distance_to(film.global_position)/DT)
		degrees_peak=maxf(degrees_peak,rad_to_deg(prior_dir.angle_to(ray))/DT)
	prior_eye=film.global_position
	prior_dir=ray
	if not record_frame:start_range=eye.distance_to(origin)
	last_range=eye.distance_to(post)
	far_range=maxf(far_range,eye.length())
	far_seen=far_seen or (eye.length()>30. and k.flight.height>10.5)
	minimum_clearance=minf(minimum_clearance,film.global_position.y-game.land.height_at(film.global_position.x,film.global_position.z))

func setup_entry():
	await super.setup_entry()
	await move_to(-1.706,.04)
	await move_to(-3.378,-.89)
	await move_to(-3.546,-2.616)
	tap(KEY_F)
	await cycle(518)
	aim(c.space.pins.window0)
	await cycle(11)
	ensure(k.flight.height>11.95 and c.inside(),"Fly over the meadow")
	game.sound.muted=headless or preview

func until(n:int):
	if n>record_frame:await cycle(n-record_frame)

func itinerary():
	segment("One flight",0)
	await cycle(36)
	tap(KEY_E)
	await cycle(69)
	ensure(c.space.doors.sashes[0].open>.98,"Open the sofa window")
	await until(269)
	await move_to(-3.454,-.914)
	await move_to(-1.51,-.245)
	await move_to(.158,.215)
	await move_to(1.877,.229)
	await move_to(2.223,1.997)
	aim(Vector3(4.131,1.381,2.022))
	await cycle(14)
	tap(KEY_SPACE)
	await cycle(93)
	ensure(team.hero.count==1,"Cross the side railing")
	await move_to(4.117,.888)
	await move_to(4.142,-1.36)
	await move_to(4.128,-3.514)
	await cycle(31)
	print("Arrive ",record_frame," door ",c.space.panels.Lookout.open," ",c.local_player(game))
	aim(c.space.pins.lookout)
	await until(1476)
	if not c.space.panels.Lookout.request:tap(KEY_E)
	await cycle(74)
	ensure(c.space.panels.Lookout.open>.99,"Open the north door in view")
	await move_to(4.161,-6.393)
	await cycle(17)
	aim(Vector3(4.89,4.913,-10.214))
	await until(TOTAL)
	ensure(record_frame==TOTAL and far_seen and minimum_clearance>1.,"Show the whole castle between the two windows")
	ensure(start_range<1.35 and last_range<3.66,"Begin and end at a real opening")
	print("PANORAMA ",start_range," / ",far_range," / ",last_range," speed ",speed_peak," pan ",degrees_peak," clearance ",minimum_clearance)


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
	if not output.is_empty():log_file=FileAccess.open(output.path_join("actual.csv"),FileAccess.WRITE)
	cut=0
	rail()
	if not headless:
		for i in 8:await RenderingServer.frame_post_draw
	if not errors:await itinerary()
	if log_file:log_file.close()
	ensure(worst_scale<.001,"Armature scale changed")
	print("Checked bone transforms ",checked," worst scale ",worst_scale)
	print("PANORAMA TAKE ",errors==0," steps=",record_frame," errors=",errors)
	game.sound.muted=true
	game.keep.effects.silence()
	if not headless:
		for i in 13:await process_frame
	game.queue_free()
	for i in 6:await process_frame
	quit(0 if errors==0 else 1)
