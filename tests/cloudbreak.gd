extends SceneTree
## A locked production camera, the normal four QTE presses and no seek,
## retiming, optical flow or screen-space reveal. The silent lead-in is
## captured from the same audio bus as the game.
const DT:=1./60.
const TAKE:=408
var game
var out:=OS.get_environment("SAO_SHOTS")
var tag:=OS.get_environment("SAO_SUBJECTS")
var film:=tag in ["30","65","100"]
var checks:=0
var failures:=0
var logfile:=PackedStringArray(["strength,frame,seconds,front_m,remaining,quiet_db,origin_x,origin_y"])

func _initialize() -> void: call_deferred("run")
func check(ok:bool,label:String) -> void:
	checks+=1
	if not ok:
		failures+=1
		print("FAIL  ",label)

func press(code:int) -> void:
	var e:=InputEventKey.new()
	e.keycode=code
	e.pressed=true
	game._unhandled_input(e)
	e.pressed=false
	game._unhandled_input(e)

func start(strength:int) -> void:
	game.sound.muted=true
	game.reset_meadow()
	game.player.position=Vector3(11.19,.021,3.92)
	game.player.rotation.y=.32
	game.player.pitch=-.13
	game.player.set_view(true)
	press(KEY_0)
	while game.rite.magic_power!=strength: press(KEY_BRACKETLEFT)
	for n in 570:
		if n in [3,104,213,339]: press(KEY_Q)
		game._physics_process(DT)
	check(game.rite.fixed and game.rite.can_press(),"final QTE reached")
	game.sound.muted=not film
	game.hud.hide()

func take(level:int) -> void:
	start(level)
	var chart:=preload("res://tests/tailoring_probe.gd").new() if OS.has_environment("SAO_FIT_AUDIT") else null
	if chart:chart.build(game.player.avatar.rig.drape)
	if not out.is_empty(): await RenderingServer.frame_post_draw
	var r=game.rite
	var locked:Transform3D=game.player.camera.global_transform
	var optical:float=game.player.camera.fov
	var previous:=0.
	var solid:=0
	var quiet:=0
	var anchor:Vector2=game.player.camera.unproject_position(r.stroke_actor)
	var pinned:=true
	var steady:=true
	for n in TAKE:
		if n==48: press(KEY_Q)
		game._physics_process(DT)
		if chart:chart.sample(game.player.avatar.rig.drape,n)
		var front:float=r.radial_fraction()*r.FRONT_RANGE
		steady=steady and front+.001>=previous
		pinned=pinned and locked.is_equal_approx(game.player.camera.global_transform) and optical==game.player.camera.fov
		previous=front
		if front>.5 and front<33.: solid+=1
		if game.sound.field.quiet_db< -62.: quiet+=1
		logfile.append("%d,%d,%.4f,%.3f,%.4f,%.1f,%.2f,%.2f"%[level,n,(n-48)*DT,front,r.sky_water,game.sound.field.quiet_db,anchor.x,anchor.y])
		if not out.is_empty():
			var shot:=n in [0,24,51,54,61,68,84,105,127,138,141,144,147,150,154,160,166,174,181,191,208,226,244,271,299,333,352,371,396]
			if film or shot:
				await RenderingServer.frame_post_draw
				if shot: check(root.get_texture().get_image().save_png(out.path_join("p%d-%03d.png"%[level,n]))==OK,"save shot")
	if chart:
		chart.report()
		check(chart.samples>770000 and chart.high<.001,"garment stays clear of raised legs")
	print("strength ",level," | visible frames (0.5..33 m) ",solid," | near silent frames ",quiet," | anchor ",anchor)
	var expected:float=r.crossing_time()*60.*(sqrt(.48*.48+2.08*33./r.FRONT_RANGE)-sqrt(.48*.48+2.08*.5/r.FRONT_RANGE))/1.04
	check(absf(solid-expected)<=1.1,"visible frames agree with preset duration")
	check(steady,"front expands continuously")
	check(pinned,"production camera stays fixed")
	check(absf(quiet*DT-r.hush())<.06,"silence agrees with strength")
	check(r.sky_water==0. and r.cast_power==level,"reservoir depleted and strength locked")
	check(r.confirmations==4,"cannot skip a stage")
	game.sound.muted=true
	r.cancel(game)
	check(is_equal_approx(game.player.camera.fov,72.),"normal optics recovered")

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.begin()
	if tag=="verify":
		for level:int in [30,65,100]: await take(level)
	else: await take(tag.to_int() if film else 100)
	if not out.is_empty():
		var file:=FileAccess.open(out.path_join("timing.csv"),FileAccess.WRITE)
		file.store_string("\n".join(logfile)+"\n")
		file.close()
	print(checks," cloudbreak checks, ",failures," failed")
	for k in 5: await process_frame
	game.queue_free()
	for k in 3: await process_frame
	quit(int(failures!=0))
