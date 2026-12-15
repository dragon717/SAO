extends "res://tests/howl_crossings.gd"
## Macro shots complement the full walk. Only the observation bay and the
## tabletop probes use fixed inspection poses. Movement uses normal input.
func look_out():
	var door:Dictionary=space.panels.Lookout
	look(Vector3(4.101,3.45,-3.309),door.center+UP*.268,61.)
	await snap("01landing")
	check(space.action_id=="DoorLookout" and not door.request,"Door can be used before entering its automatic approach")
	tap(KEY_E)
	step(23)
	await snap("02ajar")
	step(61)
	check(door.open>.99,"Open the arched door by hand")
	await snap("03outside")
	key(KEY_W)
	step(100)
	key(KEY_W,false)
	step(21)
	var end:Vector3=cabin.local_player(game)
	print("Lookout position ",end)
	check(end.x>3.1 and end.z< -6.14 and p.is_on_floor(),"Walk through the opening onto a supported platform")
	await snap("04field")
	check(cabin.crossing.candidate(game).get("kind","")=="Rail","New lookout has traversable rails")
	look(end,door.center+UP*.15,68.)
	tap(KEY_E)
	step(79)
	print("Outside door ",door.open," ",door.latched)
	check(door.latched and door.open<.002,"Close the door from the lookout")
	await snap("05closed")
	tap(KEY_E)
	step(82)
	check(door.open>.99,"Use the outside handle to return")
	key(KEY_W)
	step(83)
	key(KEY_W,false)
	step(16)
	check(cabin.local_player(game).z> -4.586,"Walk back to the landing")
	look(Vector3(4.133,3.45,-3.366),space.doors.handle(door,1.),61.)
	tap(KEY_E)
	step(81)
	look(Vector3(4.021,3.45,-2.472),door.center,66.)
	step(11)
	look(Vector3(4.202,3.45,-4.104),door.center,61.)
	step(83)
	check(door.open>.99 and not door.latched,"Leaving the door rearms automatic opening")

func swatches():
	var cloth=space.linen.resting
	var spots=[Vector3(-4.46,3.45,-2.768),Vector3(-3.532,.0,-2.557),Vector3(-1.844,.0,-1.266)]
	for i in 3:
		var patch=cloth.panels[i]
		var at:Vector3=patch.model.position+patch.p[9*21+4]
		look(spots[i],at+UP*.183,54.)
		step(78)
		await snap("B%drest"%i)
		look(spots[i],patch.model.position+patch.p[9*21+4],59.)
		space.prompt(cabin.local_player(game))
		check(space.action_id=="Hem"+str(i),"Aim at the free edge of "+str(patch.model.name))
		var base:PackedVector3Array=patch.p.duplicate()
		tap(KEY_E)
		var worst:=0.
		var motion:=0.
		var held:=0.
		for k0 in 130:
			step(1)
			for j in patch.p.size():
				var delta:Vector3=patch.p[j]-patch.supports[j]
				worst=minf(worst,delta.dot(patch.normals[j])+patch.allowance[j])
				if patch.flex[j]>0.:motion=maxf(motion,base[j].distance_to(patch.p[j]))
				else:held=maxf(held,delta.length())
			if k0==17:await snap("B%dpull"%i)
			if k0==105:await snap("B%dfall"%i)
		print("Support ",patch.model.name," motion ",motion," drift ",held," depth ",worst," NeDO ",patch.optimizer.applied," peak ",patch.peak)
		check(worst>-.00008 and held<.0001,"Contact and friction after the learned pass")
		check(motion>.03 and patch.optimizer.applied>22 and patch.touch_index>=0,"Free fabric reacts to a real input")
		check(patch.flex[9*24+4]>.99,"Gravity acts at the outer hem")
	check(cloth.touches==3,"All three hems are interactive")
	look(Vector3(-3.532,.0,-2.557),space.pins.window0,64.)
	tap(KEY_E)
	step(97)
	tap(KEY_B)
	step(46)
	await snap("C0voile")
	look(Vector3(-4.397,3.45,2.485),space.pins.window6+UP*.21,67.)
	await snap("C1white")
	daylight.late=69.
	step(163)
	await snap("C2night")
	daylight.late=0.
	daylight.voyage=0.
	daylight.stay=0.
	step(4)
	space.linen.curtains.reset(space.linen.atlas)

func service():
	var cake=space.snacks.portions[7]
	look(Vector3(-2.931,.0,-1.322),cake.model.position,36.)
	await snap("D0berry")
	check(space.action_id=="Food7" and cake.kind=="Slice","Select the rounded cake on the paddle")
	tap(KEY_E)
	step(113)
	await snap("D1half")
	check(cake.seated and space.snacks.portions[8].model.visible,"Divide cake and keep the other slice")
	look(Vector3(-2.842,.0,-1.294),space.pins.sideplate,44.)
	await snap("D2plate")

func drinking():
	var hot=space.drinks
	var places:=[Vector3(-2.615,.0,-1.275),Vector3(-1.092,.0,-1.304),Vector3(-7.952,3.45,1.799)]
	for i in hot.cups.size():
		var cup:Dictionary=hot.cups[i]
		look(places[i],cup.fill.position,53.)
		check(space.action_id=="Drink"+str(i),"Interact directly with "+cup.tag)
		await snap("E%dhome"%i)
		tap(KEY_E)
		var low:=1.
		var rigid:=.0
		for n in 159:
			step(1)
			rigid=maxf(rigid,cup.node.basis.get_scale().distance_to(Vector3.ONE))
			low=minf(low,cup.fill.basis.y.normalized().dot(UP))
			if n in [32,52,71,95,126]:await snap("E%d_%d"%[i,n])
		print("DRINK ",cup.tag," level ",cup.level," lip ",hot.closest," peak ",hot.peak," rigid ",rigid," up ",low)
		check(hot.peak>.4 and hot.closest<.012 and rigid<.0003,"Lift porcelain to the lip as a rigid object")
		check(low>.97 and absf(cup.level-.6666667)<.002,"The drink keeps a level surface and loses one sip")
		check(cup.node.transform.is_equal_approx(cup.rest) and hot.index<0,"Set the cup back on its own saucer")
	look(places[0],hot.cups[0].fill.position,58.)
	for n in 2:
		tap(KEY_E)
		step(158)
	check(not hot.cups[0].fill.visible and hot.cups[0].sips==3 and not hot.cups[0].steam.visible,"Empty cup has neither liquid nor steam")
	check(hot.cups[1].sips==1 and hot.cups[2].sips==1,"Other cups stay independent")
	await snap("E3empty")

func run():
	await boot()
	board()
	await look_out()
	await swatches()
	await service()
	await drinking()
	await cleanup()
