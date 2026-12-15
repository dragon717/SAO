extends "res://tests/howl_sunlight.gd"
## Isolated contact tests complement the walk from spawn in howl_cabin.gd.
## Stand() sets an inspection pose. Commands go through the gameplay inputs.
var space
var rig
var original_id:int

func key(code:int,pressed:=true):
	if game.mode=="pause":game.begin()
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.keycode=code
	e.pressed=pressed
	game._unhandled_input(e)

func tap(code:int):
	key(code)
	key(code,false)

func snap(label:String):
	if graphics and not shots.is_empty():await picture(label)

func look(foot:Vector3,aim:Vector3,fov:=58.):
	stand(foot,aim,fov)
	step(5)
	space.see(game)
	print("FOCUS ",space.prompt(cabin.local_player(game))," id ",space.action_id)

func boot():
	graphics=DisplayServer.get_name()!="headless"
	mobile=RenderingServer.get_current_rendering_method()!="forward_plus"
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.set_process_unhandled_input(false)
	game.begin()
	game.sound.muted=true
	game.flight.opening=1.
	game.hud.hide()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	k=game.keep
	cabin=k.cabin
	space=cabin.space
	daylight=cabin.sunlit
	p=game.player
	rig=k.hull
	original_id=game.flight.ember.get_instance_id()
	step(4)

func board():
	tap(KEY_L)
	step(298)
	check(cabin.available(game),"Ready to board")
	p.position=k.grasp.lift.car.to_global(Vector3(1.795,.04,0))
	tap(KEY_E)
	step(380)
	check(cabin.inside() and cabin.passage,"Entered cabin")
	check(game.flight.in_hearth and game.flight.ember.get_instance_id()==original_id and game.flight.ember.get_parent()==space.hearth.body and not space.deck.has_meta("spirit"),"Same palm companion, no duplicate mesh or second character")

func friend():
	look(Vector3(.734,0.,-3.41),space.pins.ember+Vector3.UP*.23)
	key(KEY_H)
	step(92)
	check(space.hearth.hand_blend>.99 and game.flight.ember.get_instance_id()==original_id,"Call companion over to a hand")
	if not game.xr_active():
		print("Palm error ",game.flight.ember.global_position.distance_to(space.touch.palm_stamp))
		check(space.touch.palm_on and game.flight.ember.global_position.distance_to(space.touch.palm_stamp)<.188,"Palm contact on the player skeleton")
	await snap("hand")
	key(KEY_H,false)
	step(90)
	check(space.hearth.position.distance_to(space.pins.ember)<.012,"Released companion settles by the hearth")
	tap(KEY_E)
	step(138)
	check(space.hearth.shell.visible and space.hearth.elapsed>.5,"The same entity still eats the thrown shell")
	await snap("throw")
	step(255)
	check(space.hearth.elapsed<0. and not space.hearth.shell.visible and not space.focus.current,"Finish feeding and recover normal camera")

func joinery():
	var d:Dictionary=space.panels.Moon
	look(Vector3(-.462,3.45,-1.014),d.center)
	step(68)
	check(d.open>.992,"Door opens automatically")
	look(Vector3(-.47,3.45,-.91),space.doors.handle(d,d.open))
	tap(KEY_E)
	step(90)
	check(d.latched and d.open==0.,"Explicit close holds when nearby")
	await snap("closed")
	look(Vector3(1.92,3.45,-3.497),d.center)
	step(13)
	look(Vector3(-.542,3.45,-1.068),d.center)
	step(65)
	check(not d.latched and d.open>.98,"Leaving rearms the next approach")
	look(Vector3(-3.54,.01,-2.48),space.pins.window0,67.)
	await snap("before_window")
	tap(KEY_E)
	step(93)
	check(space.doors.sashes[0].open>.99 and space.doors.draft>.99,"Open handled panes through E, admit a breeze")
	await snap("window_open")
	tap(KEY_E)
	step(100)
	check(space.doors.sashes[0].open==0.,"Glazing closes with the hardware")
	var terrace=space.terrace
	look(Vector3(-7.16,3.45,-1.044),space.pins.extension,77.)
	tap(KEY_E)
	step(87)
	check(terrace.travel>.46 and terrace.travel<1.9,"Cranking opens the centre balcony bay")
	await snap("unfold")
	step(164)
	check(terrace.supported and terrace.travel>1.94,"Deck extension locks at full travel")
	look(Vector3(-7.46,3.45,-1.022),Vector3(-10.46,3.398,-1.05),76.)
	await snap("balcony")
	key(KEY_W)
	step(68)
	key(KEY_W,false)
	step(17)
	var q:Vector3=cabin.local_player(game)
	print("Extended walk ",q)
	check(q.x< -9.43 and p.is_on_floor() and absf(q.y-3.45)<.034,"Walk onto the moving floor, no hidden reset")
	terrace.command(game,q)
	step(25)
	check(terrace.travel>1.94,"Occupant keeps it extended")
	look(Vector3(-7.65,3.45,-1.21),space.pins.extension)
	tap(KEY_E)
	step(231)
	check(terrace.travel<.001,"Retract once everyone is inboard")

func tea_service():
	look(Vector3(-8.04,3.45,2.15),space.pins.balcony,39.)
	var tea=space.tea
	tap(KEY_E)
	step(49)
	check(tea.level==0. and tea.residual>0.,"Airborne tea has not appeared in the cup")
	step(24)
	await snap("stream")
	check(tea.peak_curve>.032 and tea.level>0. and tea.level<1.,"Gravity curves the stream and only impacts raise the liquid")
	step(132)
	print("Tea ",tea.caught," wasted ",tea.wasted," balance ",tea.balance()," curve ",tea.peak_curve)
	check(tea.wasted<.04 and tea.level>.99 and tea.packets.is_empty() and absf(tea.balance()-tea.LIMIT*4.)<.002,"Tea volume conserved after all parcels land")
	tap(KEY_E)
	step(133)
	check(tea.consumed>.99*tea.LIMIT and tea.level<.01 and tea.cup.position==tea.saucer,"Lift cup, drink and replace")
	tea.target_shift=Vector3(.21,0.,0.)
	tea.use(game)
	step(196)
	print("Missed tea ",tea.wasted)
	check(tea.level<.002 and tea.wasted>150. and absf(tea.balance()-tea.LIMIT*4.)<.003,"Missed stream cannot fill the cup")
	tea.reset()

func tailor():
	var machine=space.sewing
	look(Vector3(-4.306,3.45,2.789),space.pins.ribbon,41.)
	await snap("thread0")
	tap(KEY_E)
	step(44)
	check(machine.bridge and machine.passes>0,"Needle passes alternate on a live thread")
	await snap("thread1")
	step(43)
	check(machine.passes==3 and machine.bridge and not machine.attached,"Pull taut before the knot is clipped")
	await snap("thread2")
	step(10)
	check(machine.attached and machine.cuts==1 and machine.fiber.loose and not machine.bridge,"Thread is physically severed before the flower is marked complete")
	await snap("thread3")
	step(96)
	var isolated:=true
	for q in machine.fiber.p:
		if q.distance_to(machine.ribbon)<.29 or q.y<4.298:isolated=false
	check(isolated and machine.eye.distance_to(space.pins.needle)<.14 and machine.blades[0].transform.is_equal_approx(machine.closed[0]),"Loose end falls by the needle, scissors return to the bench")
	await snap("thread4")
	tap(KEY_E)
	step(89)
	check(not machine.attached and machine.progress==0. and not machine.bridge,"Unpick the rosette without reconnecting the thread")

func test_pool():
	var pool=space.bath
	look(Vector3(-4.129,3.45,-2.837),space.pins.shower-Vector3.UP*.567,70.)
	await snap("pool_quiet")
	tap(KEY_E)
	step(13)
	check(space.faucet and pool.contacts==0 and pool.level==0.,"Water is still falling before first contact")
	step(90)
	print("Basin ",pool.level," contacts ",pool.contacts," wave range ",Array(pool.h).min()," / ",Array(pool.h).max())
	check(pool.contacts>100 and pool.level>.0006 and Array(pool.h).min()<-.00061,"Shower impacts the water field and raises the level")
	var h=pool.h.duplicate()
	var old:Vector3=pool.petals[0].leaf.position
	await snap("shower")
	game.menu()
	for n in 12:game._physics_process(STEP)
	check(h==pool.h and old==pool.petals[0].leaf.position,"Pause stops shower, petals and surface together")
	game.begin()
	tap(KEY_E)
	step(63)
	check(not space.faucet and pool.pressure==0. and pool.streams.count==0,"Close tap, let remaining jets land")
	look(Vector3(-4.236,3.45,-2.971),pool.CENTER,62.)
	tap(KEY_E)
	step(9)
	check(pool.hand_time>0. and Array(pool.h).min()<-.002,"Stir surface without toggling shower")
	await snap("ripples")
	step(72)
	check(pool.petals[0].leaf.position.distance_to(old)>.001,"Petals ride the moving surface")
	pool.finger(&"right",space.deck.to_global(pool.CENTER+Vector3.UP*.049),STEP)
	pool.finger(&"right",space.deck.to_global(pool.CENTER-Vector3.UP*.024),STEP)
	step(3)
	check(pool.h[pool.index(pool.CENTER)]<-.0001,"Tracked hand depresses bath surface")
	pool.finger(&"right",null,STEP)
	check(pool.last_tip.is_empty(),"Lost tracking clears previous tip")
	step(335)
	check(Array(pool.h).max()==0. and absf(pool.incoming-pool.spill-pool.level)<.0001,"Surface settles and inflow is accounted for")

func breakfast():
	var food=space.snacks
	look(Vector3(-2.41,0.,-1.453),space.pins.bread,40.)
	await snap("bread0")
	tap(KEY_E)
	step(13)
	check(food.active==0 and food.pressed>.034,"Compress soft crust at the exposed end")
	await snap("bread1")
	step(16)
	check(food.torn==1 and not food.crumbs.is_empty(),"Split a real scored seam and shed crumbs")
	await snap("bread2")
	step(60)
	check(food.dishes[0]==0 and food.portions[0].state==food.State.SHARED and food.portions[1].model.visible,"One serving lands on the separate plate, loaf remains")
	look(Vector3(-2.438,0.,-1.309),food.portions[0].model.position+Vector3.UP*.051,47.)
	await snap("bread3")
	tap(KEY_E)
	step(48)
	check(food.count==1 and food.dishes[0]==-1 and not food.portions[0].model.visible,"Eat just the offered portion")
	var old:int=food.count
	look(Vector3(-8.033,3.45,2.016),food.portions[9].model.position,33.)
	tap(KEY_E)
	step(37)
	await snap("cake1")
	step(54)
	check(food.torn==2 and food.dishes[1]>=9 and food.count==old,"A separate frosted cake portion can be shared")
	await snap("cake2")
	food.reset()
	check(food.count==0 and food.crumbs.is_empty() and food.portions[0].model.visible,"Reset restores whole food and removes crumbs")

func cloth_and_paper():
	var cloth=space.linen
	var q=cloth.items[0]
	look(Vector3(-6.848,3.45,-3.141),Vector3(-8.14,5.227,-3.094),59.)
	step(61)
	var before=q.p.duplicate()
	await snap("pegs")
	cabin.toggle_flight(game)
	step(389)
	print("Laundry deflection ",q.max_bend," pins ",q.p[0]-q.base[0]," / ",q.p[6]-q.base[6])
	check(q.max_bend>.114 and q.p[0]==q.base[0] and q.p[6]==q.base[6] and q.p!=before,"Wind bows the linen, both pegs stay fixed")
	await snap("laundry")
	game.menu()
	var frozen=q.p.duplicate()
	for j in 15:game._physics_process(STEP)
	check(q.p==frozen,"Pause also suspends the cloth solver")
	game.begin()
	look(Vector3(.88,3.45,3.718),cloth.pages[1].model.position,38.)
	await snap("notebook0")
	tap(KEY_E)
	step(23)
	var page=cloth.pages[1]
	print("Page ",page.open," fold ",page.amount," deflect ",page.max_bend)
	check(page.open and page.max_bend>.047,"Turn an actual bound sheet")
	await snap("notebook1")
	step(76)
	var held:=true
	for j in 7:held=held and page.base[j]==page.p[j]
	check(held and page.p[61].x>page.p[3].x,"Spine stays fixed, free edge reaches the opposite side")
	await snap("notebook2")
	look(Vector3(.109,3.45,2.338),cloth.pages[0].model.position,34.)
	tap(KEY_E)
	step(68)
	var letter=cloth.pages[0]
	check(letter.max_bend>.096 and letter.p[3]==letter.base[3],"Lift a pinned letter with the wax seal attached")
	await snap("letter")
	look(Vector3(-8.071,3.45,1.997),cloth.pages[2].model.position,36.)
	tap(KEY_E)
	step(53)
	var card=cloth.pages[2]
	check(card.max_bend>.122,"Stiff postcard lifts off the tea table")
	await snap("postcard")
	check(cloth.atlas.get_format()==Image.FORMAT_RGBAF,"Shared physics displacement for the two eyes")
	print("Sheets ",cloth.items.size()," pages ",cloth.pages.size())

func cleanup():
	game.reset_meadow()
	check(not game.flight.in_hearth and game.flight.ember.get_instance_id()==original_id and game.flight.ember.get_parent()==game.flight.bird,"Reset returns the original ember to the meadow")
	game.queue_free()
	for n in 6:await process_frame
	print(checks," mechanics checks, ",failed," failed")
	quit(0 if failed==0 else 1)

func run():
	await boot()
	board()
	await friend()
	await joinery()
	await tea_service()
	await tailor()
	await test_pool()
	await breakfast()
	await cloth_and_paper()
	print("Arm error ",space.touch.max_length_error)
	check(space.touch.max_length_error<.012,"Anatomical reach with original upper and lower arm lengths")
	await cleanup()
