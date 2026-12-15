extends "res://tests/howl_grip.gd"
func run():
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	k=game.keep
	g=k.grasp
	var home=k.cabin
	var lift=g.lift
	for key in [KEY_T,KEY_F]:
		start()
		tap(key)
		simulate(1330)
		check(g.clamped and lift.occupied(),"Clamp and existing passenger car ready")
		tap(KEY_E)
		game.player.position=lift.car.to_global(Vector3(1.89,.09,.091))
		check(home.at_gate(game),"Board the same car at the mooring")
		tap(KEY_E)
		simulate(153)
		print("rider ",home.stage," progress ", lift.progress, " turns ",lift.turn," traveler ",lift.passenger.global_position)
		check(g.clamped and not g.call_back and lift.recall,"No release during crew return")
		g.gust(game)
		simulate(44)
		var now:=float(lift.progress)
		simulate(12)
		check(absf(now-lift.progress)<.0001,"Gust pauses the boarding sequence")
		simulate(498)
		print("inside ",home.stage," pos ",home.local_player(game)," rest ",g.rest," clamp ", g.clamped)
		check(g.clamped and home.inside() and not lift.passenger.visible,"Passengers in at stable support")
		if key==KEY_T:
			tap(KEY_L)
			simulate(670)
			check(g.clamped and not home.active() and lift.occupied() and not lift.reserved,"Both visitors have disembarked")
		else:
			tap(KEY_F)
			simulate(349)
			check(not g.active() and not g.clamped and home.inside() and home.cruise,"Fly safely only after the car is stowed")
			check(k.flight.height>4. and game.player.is_on_floor(),"Cabin floor stays solid in flight")
	game.reset_meadow()
	check(not lift.reserved and not lift.visible and not home.active(),"No residual car")
	game.queue_free()
	for i in 7:await process_frame
	print(checks," moored lift checks, ",errors," failed")
	quit(0 if errors==0 else 1)
