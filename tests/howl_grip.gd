extends SceneTree
## Host-independent interaction tests: use the same keys as the desktop.
## Also check the actual skinned contact samples against the collision barrel.
var errors:=0
var checks:=0
var game
var k
var g
var worst_gap:=0.
var worst_drift:=0.
var worst_reach:=0.
var wind_peak:=0.
var bearing=preload("res://scripts/world/howl/grasp.gd")
func _initialize():call_deferred("run")

func check(ok:bool,label:String):
	if not ok:errors+=1
	print("PASS " if ok else "FAIL ",label)
	checks+=1

func press(code:int,down:=true):
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.pressed=down
	game._unhandled_input(e)
func tap(code:int):
	press(code)
	press(code,false)
func start(delay:=0):
	game.reset_meadow()
	simulate(delay)
	game.player.rotation.y=PI*.5
	tap(KEY_E)

func simulate(n:int):
	for i in n:
		k.advance(game,1./60.)
		if not g.clamped:continue
		var idx:int=g.foot*3+3
		var leg:Skeleton3D=k.hull.legs
		var position:Transform3D=k.hull.global_transform*leg.get_bone_global_pose(idx)*g.socket
		worst_drift=maxf(worst_drift,position.origin.distance_to(g.stock.at(g.index).origin))
		worst_reach=maxf(worst_reach,leg.get_bone_pose_scale(idx-1).y)
		if g.fixed():wind_peak=maxf(wind_peak,g.offset.length())

func verify_pad(id:int):
	if not g.clamped or g.foot<0:
		check(false,"No load-bearing contact for "+str(id))
		return
	var model=k.hull
	var t=model.talons
	var j:int=g.foot
	var world:Transform3D=g.stock.at(id)
	var radius:float=g.stock.radius(id)
	var s:Skeleton3D=model.legs
	var ankle:=s.get_bone_global_pose(3*j+3)
	var sides:=0
	var holes:=0.
	for n in 6:
		var digit=t.digits[j*6+n]
		var base:=s.get_bone_global_pose(digit.base)
		var tip:=s.get_bone_global_pose(digit.base+1)
		var gap:=INF
		for v in digit.points.size():
			var w:Vector2=digit.weights[v]
			var pos:Vector3=digit.points[v]
			var skinned:Vector3=(ankle*pos)*(1.-w.x-w.y)+(base*(pos-digit.knuckle))*w.x+(tip*(pos-digit.hinge))*w.y
			var local:Vector3=world.affine_inverse()*(model.global_transform*skinned)
			var dist:=Vector2(local.x,local.y).length()-radius
			gap=minf(gap,dist)
			if absf(dist)<.018 and local.y<-.018 and absf(local.z)<2.08:sides|=1 if local.x>0. else 2
		holes=maxf(holes,absf(gap))
	worst_gap=maxf(worst_gap,holes)
	check(sides==3 and holes<.004,"Grip %d closes below the centre on both sides, mesh gap %.4f m"%[id,holes])
	check(not t.counterhold(j,radius,g.stops,.0),"The open foot cannot grip %d"%id)

func run():
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	k=game.keep
	g=k.grasp
	for i in 4:
		start()
		var key:int=[KEY_G,KEY_J,KEY_F,KEY_T][i]
		tap(key)
		if i<2:
			var from:=Vector3(g.stock.berths[i].origin)
			simulate(185)
			check(g.state==bearing.Step.CARRY and g.stock.at(i).origin.y>from.y+.35,"Free load %d moves with the claw"%i)
			verify_pad(i)
			tap(key)
			simulate(167)
			check(not g.active() and g.stock.at(i).is_equal_approx(g.stock.berths[i]),"Load %d returned to supports"%i)
			tap(key)
			simulate(175)
			tap(KEY_SPACE)
			simulate(290)
			check(k.flight.height>11.9 and g.stock.at(i).origin.y>from.y+11.,"Transport %d in flight"%i)
			verify_pad(i)
			press(KEY_W)
			simulate(32)
			press(KEY_W,false)
			tap(key)
			simulate(27)
			var load=g.stock.targets[i]
			check(not g.clamped and g.stock.loose[i] and not load.freeze,"Released body %d returns to physics"%i)
			var height:float=load.global_position.y
			for n in 36:await physics_frame
			check(load.global_position.y<height-.45,"Released load falls under gravity")
			game._set_pause(true)
			var at:Vector3=load.global_position
			for n in 12:await physics_frame
			check(load.freeze and at.distance_to(load.global_position)<.001,"Time stop arrests loose load")
			game._set_pause(false)
		else:
			simulate(590)
			check(g.clamped and g.state==bearing.Step.TIED and g.stock.at(i).is_equal_approx(g.stock.berths[i]),"Static support %d remains fixed"%i)
			verify_pad(i)
			var snapshot:Dictionary=game._snapshot()
			simulate(220)
			game._restore(snapshot)
			check(g.clamped and g.state==bearing.Step.TIED and absf(g.lift.progress-snapshot.howl_castle.grasp.lift[0])<.001,"Rewind restores clamp and car phase")
			tap(KEY_B)
			simulate(50)
			check(g.state==bearing.Step.TIED and g.clamped and g.offset.length()<.50,"Gust opposed by mooring")
			simulate(620)
			check(g.lift.occupied() and g.lift.passenger.position.distance_to(g.lift.landing)>3. and g.lift.car.position.distance_to(g.lift.landing)<.01,"Passenger leaves only after landing")
			var agent:Vector3=g.lift.passenger.position
			check(absf(agent.y-game.land.height_at(agent.x,agent.z))<.01,"Passenger reaches the actual terrain")
			tap(KEY_E)
			check(not k.pilot and g.clamped,"Handing back the helm preserves the stop")
			check(game.travel_to("arena") and not k.is_inside_tree(),"Mooring sleeps with meadow")
			check(game.travel_to("meadow") and g.lift.occupied() and g.clamped,"Temporary stop survives return")
			k.engage(game,true)
			tap(key)
			simulate(114)
			check(g.clamped and g.lift.visible and g.lift.recall,"The claw does not let go during boarding")
			game.player.position=g.lift.landing
			simulate(370)
			check(g.clamped and g.lift.waiting and g.lift.progress>=g.lift.TRAVEL,"Occupied landing interlock")
			game.player.position=game.spawn_point()
			simulate(425)
			check(g.lift.stowed() and not g.lift.visible and not g.active() and not g.clamped,"Retract the car before unlocking")
	start()
	var prev_mass:float=g.stock.targets[0].mass
	g.stock.targets[0].mass=bearing.CAPACITY+1.
	tap(KEY_G)
	simulate(230)
	check(not g.active() and not g.clamped and g.stock.at(0).is_equal_approx(g.stock.berths[0]),"Reject loads over capacity")
	g.stock.targets[0].mass=prev_mass
	for key in [KEY_G,KEY_J,KEY_F,KEY_T]:
		start(360)
		var helm:bool=k.pilot
		tap(key)
		# Allow the approach step to finish, but never accept a timeout,
		# an aborted reach or an overextended leg as a successful hold.
		var elapsed:=0
		var limit:=250 if key in [KEY_G,KEY_J] else 640
		while elapsed<limit and g.active() and not g.clamped:
			simulate(1)
			elapsed+=1
		check(helm and g.clamped,"After 6 s at spawn: %s latches in %.2f s"%[OS.get_keycode_string(key),elapsed/60.])
		if key in [KEY_G,KEY_J]:
			check(k.origin.distance_to(game.player.position)>8.,"Automatic cruise keeps feet clear of spawn")
			verify_pad(g.index)
	for key in [KEY_G,KEY_J]:
		start()
		press(KEY_W)
		simulate(137)
		press(KEY_W,false)
		simulate(120)
		var x_before:float=k.origin.x
		tap(key)
		simulate(265)
		check(g.clamped and k.origin.x<x_before-.2,"Approach with actual steps from beyond reach")
	game.reset_meadow()
	check(not g.active() and not g.clamped and not g.lift.visible and not k.pilot and k.flight.height==0.,"Reset clears all interactions")
	check(worst_drift<.001 and worst_reach<1.4 and wind_peak>.1,"Slip %.6f m, leg ratio %.3f, sway %.3f m"%[worst_drift,worst_reach,wind_peak])
	print(checks," grip checks, ",errors," failed")
	game.queue_free()
	for i in 6:await process_frame
	quit(0 if errors==0 else 1)
