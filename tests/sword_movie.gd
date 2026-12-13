extends SceneTree
## Nine four-second locked takes from active combat, F and the in-game
## stroke input. The camera only observes. A per-take log records hit counts.
var game
var out:=OS.get_environment("SAO_SHOTS")
var subjects:=OS.get_environment("SAO_SUBJECTS")
var filmed:=subjects=="film" or OS.has_environment("SAO_GM_TRIAL_FILE")
var failure:=0
var checks:=0
const FRAMES:=240
const DT:=1./60.
const NAMES:=["挥剑","流金回旋","穿星","天幕坠光","赤月震地","绯弧","月潮","霜华","雷闪"]
var camera:Camera3D

func _initialize() -> void: call_deferred("run")
func key(code:int) -> void:
	var e:=InputEventKey.new()
	e.keycode=code
	e.pressed=true
	game._unhandled_input(e)
	e.pressed=false
	game._unhandled_input(e)

func click_at(p:Vector2,pressed:bool) -> void:
	var click:=InputEventMouseButton.new()
	click.position=p
	click.button_index=MOUSE_BUTTON_LEFT
	click.pressed=pressed
	game._unhandled_input(click)

func verify(ok:bool,reason:String) -> void:
	checks+=1
	if not ok:
		failure+=1
		print("FAIL  ",reason)

func write_frame(label:String) -> void:
	if root.get_texture().get_image().save_png(out.path_join(label+".png"))!=OK: failure+=1

func prepare(i:int) -> void:
	game.reset_meadow()
	game.player.position=Vector3(.61,.049,12.39)
	game.player.rotation.y=.0
	game.player.pitch=-.072
	if i in [6,7]:
		game.player.position=Vector3(10.591,.087,4.64)
		game.player.rotation.y=-PI*.5
		game.flight.evening=.77 if i==6 else .17
	if i==8:
		game.player.position=Vector3(-.181,.04,-4.02)
		game.player.pitch=.047
	game.flight.opening=1.
	game.player.set_view(true)
	for k in 4: game._physics_process(DT)
	key(KEY_B)
	verify(game.mode=="techniques","B opens the page")
	key(KEY_1+i)
	verify(game.mode=="play" and ((i==8 and game.slot==game.Arts.CLEAVE) or (i!=8 and game.single_sword and game.dance.selected==i-1)),"select "+NAMES[i])
	game.status_time=0.
	if i==8:
		game.player.camera.current=true
	else:
		camera.current=true
		camera.fov=54.
		if i==0:
			camera.position=game.player.position+Vector3(-1.96,1.27,-1.79)
			camera.look_at(game.player.position+Vector3.UP)
		else:
			var stroke=game.dance
			# Preview the fixed performance camera from the same terrain query.
			var base:=Transform3D(Basis.looking_at(game.player.facing()),game.player.global_position)
			var aim:Vector3=stroke.cast_point(game,base,stroke.REACH[i-1])
			camera.global_transform=stroke.preview_shot(game,i-1,base,aim)
			camera.fov=stroke.controls(i-1).fov

func record(i:int) -> void:
	prepare(i)
	var chart:=preload("res://tests/tailoring_probe.gd").new() if OS.has_environment("SAO_FIT_AUDIT") else null
	if chart:chart.build(game.player.avatar.rig.drape)
	var cd:=false
	var direction:=Vector2(321.,361.)
	var ending:=Vector2(908.,309.)
	var locked:Transform3D=game.vista.global_transform
	for n in FRAMES:
		if i==8:
			if n==18: click_at(direction,true)
			if n==21: click_at(direction,false)
			if n==43: click_at(direction,true)
			if n>=44 and n<81: game.line_end=direction.lerp(ending,float(n-43)/37.)
			if n==81: click_at(ending,false)
		elif n==25 or (i==0 and n in [86,150]):
			key(KEY_F)
			cd=game.trial.melee_cd>.0
		game._physics_process(DT)
		if chart: chart.sample(game.player.avatar.rig.drape,n)
		if not out.is_empty():
			var select_image:=n in [35,39,55,74,88,104,119,140,164,191,219]
			if filmed or select_image:
				await RenderingServer.frame_post_draw
				if select_image: write_frame("%02d-%03d"%[i+1,n])
	if chart:
		chart.report()
		verify(chart.samples>400000 and chart.high<.001,"ankle and thigh sheet contact "+NAMES[i])
	if i==8: verify(game.ruins.fragments.size()>0 and not game.cleave_mode,"lightning released a piece")
	else: verify(cd and not game.dance.playing() and camera.global_transform.is_equal_approx(locked),"accepted and recovered "+NAMES[i])
	if i in range(1,8):
		verify(game.dance.marked==[3,1,1,2,1,2,5][i-1],"separate beats "+NAMES[i])
		verify(game.dance.brush.marks.is_empty() and not game.player.avatar.weapon.top_level and game.player.avatar.rig.transform.is_equal_approx(Transform3D.IDENTITY),"clean pose "+NAMES[i])
		if i==6: verify(not game.land.moisture.is_empty(),"tide left a wet patch")
		if i==7: verify(not game.land.ice_tiles.is_empty(),"rime changed river collision")
	print("TAKE ",i+1," ",NAMES[i]," cue ticks ",game.dance.marked if i in range(1,8) else 0," frozen ",game.land.ice_tiles.size()," moisture ",game.land.moisture.size()," pieces ",game.ruins.fragments.size())

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=not filmed
	game.set_physics_process(false)
	game.begin()
	camera=game.vista
	game.open_techniques()
	if not out.is_empty():
		for k in 4: await RenderingServer.frame_post_draw
		write_frame("book")
	game.hud.hide()
	for i in NAMES.size():
		if subjects.is_valid_int() and i+1!=subjects.to_int(): continue
		await record(i)
	game.sound.muted=true
	game.reset_meadow()
	game.learn(3)
	key(KEY_F)
	for i in 32: game._physics_process(DT)
	game.menu()
	verify(not game.dance.playing() and not game.player.avatar.weapon.top_level,"interruption before the second impact")
	game.begin()
	for i in 75: game._physics_process(DT)
	verify(game.land.fires.is_empty(),"interrupted cast does not release late")
	print(checks," sword checks, ",failure," failed")
	for i in 6: await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit(int(failure>0))
