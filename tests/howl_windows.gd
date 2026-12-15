extends "res://tests/howl_crossings.gd"
## Player-only aperture checks and two actual travellers departing together.
func pane_route(airborne:bool):
	team=cabin.crossing
	tap(KEY_V)
	tap(KEY_Y)
	advance(10)
	walk_to(.175,.226)
	walk_to(-1.72,.048)
	walk_to(-3.37,-.907)
	walk_to(-3.563,-2.614)
	var hinge:Vector3=space.pins.window0
	var dir:Vector3=cabin.deck_frame*hinge-p.eye.global_position
	p.rotation.y=atan2(-dir.x,-dir.z)
	p.pitch=asin(dir.normalized().y)
	p.update_camera(0.)
	advance(19)
	check(team.candidate(game).is_empty(),"Closed glass rejects the crossing")
	tap(KEY_SPACE)
	check(not team.hero.busy(),"Closed pane is never traversed")
	tap(KEY_V)
	advance(2)
	tap(KEY_E)
	advance(87)
	check(space.doors.sashes[0].open>.996,"Open first-floor window by the brass grips")
	var rail:Dictionary=space.linen.curtains.pairs[0]
	space.linen.curtains.toggle(game,0)
	advance(118)
	check(rail.draw>.88 and team.candidate(game).is_empty(),"Closed curtain must be drawn first")
	space.linen.curtains.toggle(game,0)
	advance(121)
	tap(KEY_V)
	if airborne:
		tap(KEY_F)
		advance(439)
		check(k.flight.height>11.8,"Fly over the meadow")
	print("Window proposal ",team.candidate(game))
	check(team.candidate(game).get("kind","")=="Window","Sill has an exterior destination")
	tap(KEY_SPACE)
	advance(36)
	await photo("C9seat",Vector3(-2.635,1.974,-1.54),Vector3(-4.423,1.197,-3.02),72.)
	advance(16)
	await photo("D0hand",Vector3(-6.841,1.858,-3.318),Vector3(-4.719,1.447,-2.934),67.)
	check(team.held_window(0),"Sash held open during the crossing")
	advance(19)
	await photo("D1turn",Vector3(-7.116,1.574,-3.915),Vector3(-5.198,1.551,-3.031),67.)
	advance(21)
	await photo("D2free",Vector3(-7.317,1.691,-5.132),Vector3(-5.258,1.367,-2.971),70.)
	advance(30)
	await photo("D3guest",Vector3(-7.091,1.553,-3.045),Vector3(-5.126,1.412,-2.914),69.)
	advance(243)
	print("WINDOW player ",team.hero.last_contact," traveler ",team.guest.last_contact," state ",cabin.stage," clearance ",team.hero.clearance," palms ",team.hero.hand_error," shoe ",team.hero.actual_gap)
	check(team.hero.landed and team.guest.landed and not cabin.aboard(),"Both leave the open window")
	check(team.hero.last_contact.distance_to(team.guest.last_contact)>.635,"Landing positions are distinct")
	check(p.collision_mask==3 and p.is_on_floor(),"Control and real world collisions restored")

func run():
	await boot()
	board()
	if graphics:
		lens=Camera3D.new()
		lens.near=.041
		game.add_child(lens)
	await pane_route(true)
	await cleanup()

