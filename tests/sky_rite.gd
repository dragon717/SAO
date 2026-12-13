extends SceneTree
## Rapid deterministic integration cases. No quest progress, persistent
## controller preferences or game save files are used.
var game
var rite
var checks:=0
var failed:=0
var bank:=Vector3(11.93,.02,3.92)

func _initialize() -> void: call_deferred("run")

func check(value:bool,what:String) -> void:
	checks+=1
	if not value:
		failed+=1
		print("FAIL  ",what)
	else: print("ok    ",what)

func step(n:int) -> void:
	for i in n: game._physics_process(1./60.)

func key(echo:=false) -> void:
	var event:=InputEventKey.new()
	event.pressed=true
	event.echo=echo
	event.keycode=KEY_Q
	game._unhandled_input(event)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	rite=game.rite
	bank.y=game.land.height_at(bank.x,bank.z)+.025
	game.begin()
	game.set_physics_process(false)
	game.select_slot(game.Arts.WATER)
	check(not rite.prepare(game),"dry spawn")
	var frozen:=Vector3(game.land.stream_x(14.),.04,14.)
	game.player.position=frozen
	game.land.paint(frozen,5.9,game.Landscape.FROST)
	check(not rite.prepare(game),"a frozen reach offers no supply")
	game.reset_meadow()
	game.select_slot(game.Arts.WATER)
	var p:Vector3=game.player.position
	game.land.soak(p,3.1)
	check(rite.prepare(game),"a large new wet patch supports dew")
	game.land.moisture.clear()
	step(82)
	key()
	check(not rite.running(),"dried patch is checked again before launch")
	game.reset_meadow()
	game.select_slot(game.Arts.WATER)
	game.player.position=bank
	game.player.pitch=-.21
	game.player.update_camera(0.)
	game.time_stopped=true
	check(not rite.prepare(game),"no action in frozen time")
	game.time_stopped=false
	var roof:=StaticBody3D.new()
	game.add_child(roof)
	var box:=BoxShape3D.new()
	box.size=Vector3(3.,.6,3.)
	var col:=CollisionShape3D.new()
	roof.add_child(col)
	col.shape=box
	roof.position=bank+Vector3.UP*4.5
	await physics_frame
	check(not rite.prepare(game),"overhead collider prevents ascent")
	roof.free()
	await physics_frame
	key()
	check(rite.stage==rite.Step.DEW,"explicit preparation at riverbank")
	var energy:float=rite.moisture
	key()
	step(140)
	check(rite.stage==rite.Step.DEW and rite.can_press() and game.player.position.distance_to(bank)<.01,"one key alone never flies")
	step(130)
	check(rite.attempts==1 and not rite.can_press(),"expired window leaves player in place")
	key(true)
	step(84)
	check(rite.can_press() and rite.confirmations==0,"opens again without chain")
	key()
	step(59)
	check(rite.stage==rite.Step.LIFT and game.player.position.y>6.,"wind is a separate input")
	key()
	key()
	check(rite.buffered,"half-second buffer")
	step(32)
	check(rite.stage==rite.Step.CLOUD and rite.confirmations==2,"two overlapping inputs count once")
	step(153)
	check(rite.can_press() and absf(game.player.position.y-bank.y-23.)<.02,"cloud shelf holds")
	key()
	step(173)
	check(rite.stage==rite.Step.ORBIT and game.player.position.y>71. and not game.scene_root.visible and rite.sky_water==1.,"capped ascent, intact cloud sea")
	var sh=game.player.avatar.rig.flexors.mesh
	var peak:=0.
	var stray:=0.
	for i in sh.get_surface_count():
		var base:PackedVector3Array=sh.surface_get_arrays(i)[0]
		var shapes:Array=sh.surface_get_blend_shape_arrays(i)
		for j in shapes.size():
			var arm:bool=sh.get_blend_shape_name(j).contains("Arm")
			for k in base.size():
				var dist:=base[k].distance_to(shapes[j][0][k])
				peak=maxf(peak,dist)
				if arm!=(sh.surface_get_material(i).resource_name=="Midnight wool"): stray=maxf(stray,dist)
	check(peak>.005 and peak<.025 and stray<.0002,"no accumulated shape keys across arms and legs")
	var before:=game._snapshot() as Dictionary
	var to:Vector3=bank+game.player.facing()*9.
	game.land.paint(to+Vector3.LEFT*5.,1.7,game.Landscape.ASH,true)
	key()
	step(48)
	check(rite.releasing() and rite.sky_water==1. and game.sound.field.quiet_db < -65.,"intentional silence and blue arc precede impact")
	step(51)
	check(rite.sky_water<1. and rite.sky_water>.65 and game.sound.field.quiet_db==0.,"cloud removal begins at the caster with an audible transient")
	step(394)
	game.land.paint(to+Vector3.LEFT*5.,1.7,game.Landscape.ASH,true)
	check(not game.land.fires.is_empty(),"impact test has live fuel")
	step(30)
	check(rite.rain>.88 and game.land.fires.is_empty() and game.land.moisture.size()>110,"runoff wets and extinguishes the local world")
	step(69)
	var after:=game._snapshot() as Dictionary
	print("landing ",game.player.position," anchor ",bank," pitch ",game.player.pitch)
	check(not rite.running() and game.scene_root.visible and game.player.position.distance_to(bank)<.15 and is_equal_approx(game.player.pitch,-.21),"landing restores camera and world")
	check(energy>.23 and not rite.prepare(game),"reservoir must recover")
	game._restore(before)
	check(rite.sky_water==1. and not rite.stage_world.rain.visible and not rite.running(),"rewind restores weather without replaying controls")
	game._restore(after)
	check(rite.sky_water<.1 and rite.stage_world.rain.visible,"rain can be restored")
	game.reset_meadow()
	game.select_slot(game.Arts.WATER)
	game.player.position=bank
	key()
	step(84)
	key()
	step(74)
	game.menu()
	check(not rite.running() and absf(game.player.position.y-bank.y)<.01 and game.sound.field.quiet_db==0.,"pause interrupts lift safely")
	game.begin()
	key()
	check(game.travel_to("arena") and not rite.running() and not rite.visible,"transfer clears temporary sky")
	check(game.travel_to("meadow") and rite.visible and not rite.running(),"return has no stale QTE")
	print(checks," sky rite checks, ",failed," failed")
	game.sound.muted=true
	for i in 5:
		OS.delay_msec(18) # Let the separate dummy audio thread consume its release queue.
		await process_frame
	game.queue_free()
	for i in 3: await process_frame
	quit(1 if failed else 0)
