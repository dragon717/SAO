extends SceneTree
var game
var out:=OS.get_environment("SAO_SHOTS")
var camera:Camera3D
var fur
var failures:=0
var checks:=0
var mark:Vector3
var visual:=DisplayServer.get_name()!="headless"
const STEP:=1./60.

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool,label:String) -> void:
	checks+=1
	if not ok:
		failures+=1
		printerr("FAIL ",label)
	else: print("PASS ",label)

func capture(label:String) -> void:
	if not visual: return
	for i in 5: await RenderingServer.frame_post_draw
	var frame:=root.get_texture().get_image()
	check(frame.save_png(out.path_join(label+".png"))==OK,label)

func settle(ticks:int) -> void:
	for k in ticks:
		game.elements.advance_coats(STEP)
		game.land.advance_weather(STEP,1.)
	game.appearance.sync(game.elements)

func run() -> void:
	if visual and out.is_empty():
		quit(1)
		return
	if visual: DirAccess.make_dir_recursive_absolute(out)
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=true
	game.set_physics_process(false)
	game.begin()
	game.reset_meadow()
	game.hud.hide()
	game.player.first_hand.hide()
	game.flight.bird.hide()
	game.flight.opening=1.
	game._meadow_light()
	camera=game.vista
	camera.current=true
	fur=game.elements.coats[0]
	mark=game.guests.target(0)
	var center:Vector3=game.guests.actors[0].position+Vector3.UP*1.243
	camera.fov=51.
	camera.position=center+game.guests.actors[0].basis.z*2.37+Vector3.UP*.16
	camera.look_at(center)
	var initial:Dictionary=game._snapshot()
	check(game.appearance.fur[0].get_child(0).multimesh.instance_count==17200,"Baked stable roots loaded")
	await capture("dry")
	game.guests.interact(game,0)
	settle(8)
	var raised=fur.lift_profile()
	check(raised[3]>.55 and raised[7]<.05,"Contact raises the nearest band before remote bands")
	await capture("raised")
	settle(124)
	check(absf(fur.lift_profile()[3])<.01,"Damped lift settles")
	game._restore(initial)
	game.elements.hit(game,game.Arts.FROST,mark,1.,1.)
	settle(4)
	var dry:float=fur.ice
	check(dry>.03 and dry<.2,"Dry fur takes sparse rime")
	await capture("dry-frost")
	game._restore(initial)
	game.aqua.splash(game,mark,1.,Vector3.ZERO)
	settle(6)
	check(fur.wet>.8 and fur.heat==0.,"Water gathers adjacent tips")
	await capture("wet")
	game.elements.hit(game,game.Arts.FROST,mark,1.,1.)
	settle(6)
	check(fur.ice>dry*4. and game.appearance.fur[0].get_child(2).visible,"Wet roots accrete larger faceted ice")
	await capture("ice")
	var frozen:Dictionary=game._snapshot()
	var same:PackedByteArray=fur.image.get_data().duplicate()
	game.elements.hit(game,game.Arts.WIND,mark,.9,.9)
	check(fur.shed>0,"Wind dislodges ice fragments")
	game._restore(frozen)
	check(fur.image.get_data()==same and fur.shed==0,"Rewind restores the same patch map and fragment count")
	game.elements.hit(game,game.Arts.FIRE,mark,1.,.55)
	settle(5)
	check(fur.ice<.28 and fur.wet>.14 and fur.scorch<.04,"Thaw consumes heat and leaves damp roots")
	await capture("thaw")
	game._restore(initial)
	game.elements.hit(game,game.Arts.FIRE,mark,1.,.7)
	settle(31)
	var count:=0
	for v in fur.cells:
		if v.x>.3: count+=1
	print("burning cells ",count," / ",fur.cells.size())
	check(fur.scorch>.08 and count>0 and count<fur.cells.size()/2 and game.appearance.fur[0].get_child(3).visible,"Heat is local and tips char")
	await capture("burn")
	game.aqua.splash(game,mark,1.,Vector3.ZERO)
	settle(24)
	check(fur.scorch>.08 and fur.wet>.1,"Water does not regenerate a singed fibre")
	await capture("quenched")
	game.elements.hit(game,game.Arts.GROWTH,mark,1.,1.)
	check(fur.scorch==0. and fur.ice==0.,"Bloom restores damaged coat")
	game._restore(initial)
	game.hud.show()
	game.book()
	game.hud.book_index=game.Arts.WATER
	await capture("book")
	game.open_spell_palette()
	await capture("palette")
	print(checks," coat checks, ",failures," failed")
	game.queue_free()
	for j in 6: await process_frame
	quit(1 if failures else 0)
