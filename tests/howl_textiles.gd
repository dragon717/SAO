extends "res://tests/howl_motion.gd"
## Shape probes. The separate tour visits these places through real input.
func click_curtain(drag_pixels:float):
	var b:=InputEventMouseButton.new()
	b.button_index=MOUSE_BUTTON_LEFT
	b.pressed=true
	game._unhandled_input(b)
	var m:=InputEventMouseMotion.new()
	m.relative=Vector2(drag_pixels,0.)
	game._unhandled_input(m)
	b.pressed=false
	game._unhandled_input(b)

func impose(speed:float,n:int) -> Vector2:
	# Equal and opposite measured tunnel flow in the same cabin coordinates.
	var curtain=space.linen.curtains
	var result:=Vector2(.0,.0)
	var q:Vector3=cabin.local_player(game)
	for k0 in n:
		space.forces.wind=Vector3.RIGHT*speed
		space.doors.step(game,STEP,q,1.)
		space.linen.step(game,space,STEP,q)
		for j in 2:
			var panel=curtain.hems[j]
			for pt:Vector3 in panel.p:
				result=Vector2(minf(result.x,pt.z),maxf(result.y,pt.z))
	print("Tunnel ",speed," pressure ",space.doors.sashes[0].air," swing ",result," draw ",curtain.pairs[0].draw)
	return result

func curtains():
	var ctl=space.linen.curtains
	var rail:Dictionary=ctl.pairs[0]
	var q:=Vector3(-3.46,0.,-2.56)
	var aim:Vector3=space.pins.window0
	var left:Vector3=space.pins.cord0L
	look(q,aim,73.)
	check(space.panels.Entry.open>.981 and not rig.works.frame.get_node("Crown").visible,"No wall across the docked landing")
	for part in ["MoveSash0L","MoveSash0R"]:
		var m:MeshInstance3D=space.deck.get_node(part)
		check(absf(m.get_aabb().size.z-.74)<.05,"Moving stile contains no opposite jamb "+part)
	await snap("A0window")
	tap(KEY_E)
	step(85)
	check(space.doors.sashes[0].open>.991,"Handles still accessible at centre")
	await snap("A1open")
	look(q,left,77.)
	click_curtain(108.)
	step(65)
	check(rail.draw>.34 and rail.draw<.54,"Pointer drag can draw a curtain halfway")
	await snap("A2half")
	look(q,aim,75.)
	var inward:=impose(11.,158)
	await snap("A3in")
	var outward:=impose(-11.,199)
	await snap("A4out")
	check(inward.y>.41 and outward.x<-.28,"A reversed pressure difference reverses the cloth")
	space.doors.sash(game,0)
	step(128)
	var blocked:=impose(-11.,91)
	check(blocked.x>-.212 and blocked.y<.39,"Shut glass blocks the wind")
	look(q,left,72.)
	tap(KEY_E)
	step(128)
	await snap("A5covered")
	check(rail.draw>.99,"Cord closes the full pair")
	look(q,aim,74.)
	tap(KEY_E)
	step(130)
	check(rail.draw<.01,"Drawn curtain can be reopened from the middle")
	daylight.voyage=63.
	daylight.late=19.
	step(33)
	await snap("A6evening")
	daylight.late=69.
	step(130)
	await snap("A7night")
	var sealed:=true
	for entry:Dictionary in ctl.pairs:
		if entry.draw<.991:sealed=false
	check(daylight.night>.78 and ctl.night_latched and sealed,"Nightfall closes every rail, including distant rooms")
	tap(KEY_E)
	step(145)
	check(rail.draw<.01,"A manual night override is respected")
	await snap("A8moon")
	game.next_style()
	check(daylight.night>.78 and ctl.night_latched,"Changing the palette keeps the time and the manual override")
	daylight.late=0.
	daylight.voyage=0.
	daylight.stay=0.
	step(3)
	ctl.reset(space.linen.atlas)
	step(40)

func pages():
	var cloth=space.linen
	var book:Array=cloth.bindings[0]
	var foot:=Vector3(.88,3.45,3.718)
	var target:Vector3=book[0].model.position
	for i in 3:
		look(foot,target,36.)
		tap(KEY_E)
		step(71)
		check(book[i].open and book[i].amount>.99,"Turn separate leaf "+str(i+1))
		await snap("Book%d"%i)
	look(foot,target+Vector3.RIGHT*.255,36.)
	tap(KEY_E)
	step(78)
	check(book[0].open and book[1].open and not book[2].open,"Reverse a single leaf from the left stack")

func bedding():
	var pads=space.linen.pads
	var plush=pads.toy
	var bed=pads.parts[0]
	var q:=Vector3(.078,3.45,2.312)
	look(q,plush.mesh.position,53.)
	await snap("B0quilt")
	tap(KEY_E)
	step(54)
	print("Toy held ",pads.picked," strain ",plush.peak," local ",plush.mesh.position)
	check(pads.picked and plush.peak>.006,"Lift the stuffed toy and grip the filling")
	await snap("B1toy")
	tap(KEY_E)
	step(71)
	await snap("B2bounce")
	step(43)
	check(not pads.picked and not pads.released and pads.quilt_impacts>0,"Toy returns under gravity and compresses the quilt")
	await snap("B3rest")
	look(q,Vector3(.948,4.23,1.82),45.)
	tap(KEY_E)
	step(13)
	print("Bed peak ",bed.peak," active ",pads.active)
	check(bed.peak>.014 and pads.active==0,"The applied pressure spreads across the bedding")
	await snap("B4press")
	step(154)
	check(bed.peak<.018,"Quilt recovers after release")
	look(Vector3(-3.49,.0,-2.65),pads.parts[6].mesh.position,60.)
	tap(KEY_E)
	step(15)
	check(pads.active>=2 and pads.active<12 and pads.parts[pads.active].peak>.014,"Press the sofa cushions independently of the wood")
	await snap("C0indent")
	look(Vector3(-4.136,3.45,-2.786),space.deck.get_node("MoveTowel").position,62.)
	await snap("C1towel")

func run():
	await boot()
	board()
	await curtains()
	await bedding()
	await pages()
	await cleanup()

