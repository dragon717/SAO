extends "res://tests/howl_cabin_movie.gd"
## An extended tour. Every visitor movement is driven by a key; a separate
## look direction allows a pan while the player walks through a doorway.
func align_head():
	var look:Vector3=gaze*Vector3.FORWARD
	p.rotation.y=atan2(-look.x,-look.z)
	p.pitch=asin(look.y)
	p.update_camera(0.)

func activate(prefix:String):
	align_head()
	c.space.see(game)
	var message:String=c.space.prompt(c.local_player(game))
	print("Use ",record_frame," ",message," ",c.space.action_id)
	ensure(c.space.action_id.begins_with(prefix),"Expected interaction "+prefix+" got "+message)
	tap(KEY_E)

func pull(pixels:float):
	align_head()
	var b:=InputEventMouseButton.new()
	b.button_index=MOUSE_BUTTON_LEFT
	b.pressed=true
	game._unhandled_input(b)
	var move:=InputEventMouseMotion.new()
	move.relative=Vector2(pixels,0.)
	game._unhandled_input(move)
	b.pressed=false
	game._unhandled_input(b)

func detail(cue:String):
	if errors>0:return
	var room=c.space
	match cue:
		"hand":
			align_head()
			key(KEY_H,true)
			await look_for(1.773,room.pins.ember+UP*.28,58.,"Palm")
			ensure(room.hearth.hand_blend>.92,"Catch the hearth companion")
			key(KEY_H,false)
			await look_for(1.34,room.pins.ember+UP*.29,53.,"Return")
		"breakfast":
			await walk(.95,-2.192,-1.311,room.pins.bread,43.,"Loaf")
			await look_for(.52,room.pins.bread,38.)
			activate("Food")
			await look_for(1.268,room.pins.sideplate+UP*.088,51.,"Separate")
			await look_for(.613,room.pins.sideplate,45.)
			ensure(room.snacks.dishes[0]>=0,"A plate to share")
			if room.snacks.dishes[0]>=0:
				activate("Food")
				await look_for(.945,room.pins.sideplate+UP*.107,52.,"Taste")
				ensure(room.snacks.count==1,"Eat one slice")
		"window":
			await look_for(.641,room.pins.window0,62.,"Handles")
			activate("Sash0")
			await look_for(1.324,room.pins.window0+UP*.124,61.,"Casement")
			ensure(room.doors.sashes[0].open>.96,"Open the actual window")
			await look_for(.864,Vector3(-4.897,1.619,-1.288),72.,"Pull curtain")
			pull(83.)
			await look_for(.994,Vector3(-4.9,1.701,-2.12),76.)
			ensure(room.linen.curtains.pairs[0].draw>.21,"Draw curtain with a mouse drag")
			tap(KEY_B)
			await look_for(1.687,Vector3(-5.028,1.838,-2.37),79.,"Wind through the sash")
			print("GUST ",room.doors.sashes[0].air," wing ",room.linen.curtains.hems[0].max_swing)
			await look_for(1.611,room.pins.window0+UP*.041,68.)
		"door":
			var d:Dictionary=room.panels.Moon
			var handle:Vector3=room.doors.handle(d,1.).lerp(d.door.position+UP*1.53,.409)
			await walk(.85,-.423,-.774,handle,64.,"Door handle")
			await look_for(.23,handle,61.)
			activate("DoorMoon")
			await look_for(1.271,d.center,65.,"Latch")
			ensure(d.latched and d.open<.04,"Manual close")
			await look_for(.64,room.doors.handle(d,.0),61.)
			activate("DoorMoon")
			await look_for(.969,d.center,64.,"Unlatch")
			ensure(d.open>.91,"Clear the doorway")
		"pages":
			var envelope:Vector3=room.linen.pages[0].model.position
			var book:Vector3=room.linen.pages[1].model.position
			await walk(.967,.127,2.283,envelope,46.,"Letter")
			await look_for(.718,envelope,32.)
			activate("Page0")
			await look_for(1.211,envelope-UP*.02,32.)
			var plush:Vector3=room.linen.pads.toy.mesh.position
			await look_for(.961,plush,58.,"Toy")
			activate("Soft")
			await look_for(1.043,plush,71.)
			ensure(room.linen.pads.picked,"Hold the toy")
			activate("Soft")
			await look_for(1.574,plush,62.,"Bedding")
			ensure(room.linen.pads.quilt_impacts>0,"Toy settles onto the quilt")
			await walk(1.063,.223,3.69,book,48.,"Desk")
			await walk(.781,.841,3.769,book,37.)
			await look_for(.63,book,31.)
			activate("Page1")
			await look_for(1.437,book+Vector3(.162,.026,0.),33.,"Page")
			ensure(room.linen.pages[1].amount>.991,"Paper turn")
			await look_for(.523,book,34.)
			activate("Page")
			await look_for(1.123,book+Vector3(.106,.043,0),37.,"Illustration")
			await walk(.868,.231,3.719,envelope,63.)
			await walk(1.119,.091,2.442,ATTIC*Vector3(2.437,4.381,-3.2),58.)
		"splash":
			await look_for(.947,room.bath.CENTER,56.,"Basin")
			await look_for(.445,room.bath.CENTER,54.)
			activate("Swirl")
			await look_for(1.28,room.bath.CENTER,51.)
			ensure(room.bath.contacts>40,"Drops hit the surface")
		"mirror":
			await look_for(.747,room.sketch.position,47.,"Mirror")
			await look_for(.947,room.pins.shower-UP*.326,68.)
			align_head()
		"bay":
			var platform=room.terrace
			await look_for(.923,room.pins.extension,67.,"Crank")
			await look_for(.36,room.pins.extension,64.)
			activate("Bay")
			await look_for(1.537,Vector3(-9.81,3.893,-1.127),74.,"Extending")
			await look_for(1.713,Vector3(-10.46,3.962,-1.054),72.)
			ensure(platform.supported,"Outer rail and floor latched")
			await walk(1.874,-9.91,-1.073,Vector3(-19.,5.08,-2.927),68.,"Out on deck")
			await look_for(1.642,Vector3(-20.,5.11,2.786),60.)
			await walk(1.498,-7.531,-1.103,Vector3(-8.212,5.193,-3.514),62.)
		"laundry":
			await look_for(1.34,Vector3(-8.213,5.324,-3.329),56.,"Laundry")
			await look_for(.853,Vector3(-8.23,5.21,-3.417),54.)
		"cake":
			var cake:Vector3=room.snacks.portions[9].model.position
			await look_for(.852,cake,35.,"Pastry")
			activate("Food")
			await look_for(1.766,cake.lerp(room.pins.cakeplate,.51),38.)
			ensure(room.snacks.dishes[1]>=0,"Dessert split")
			await look_for(.819,room.linen.pages[2].model.position,38.,"Card")
			activate("Page2")
			await look_for(1.038,room.linen.pages[2].model.position+UP*.056,39.)


		"night":
			await walk(1.46,-7.058,-1.067,Vector3(-5.851,4.841,-1.059),63.,"Evening door")
			await walk(2.071,-3.395,-1.077,Vector3(-3.32,4.741,2.07),68.)
			await walk(1.82,-3.39,1.808,Vector3(-4.12,4.574,3.702),62.)
			await walk(1.06,-4.075,1.92,Vector3(-5.896,5.246,2.51),62.)
			var window:=Vector3(-5.92,5.013,2.54)
			await look_for(.84,window,64.,"Lamps")
			print("Before closing ",c.sunlit.night," time ",c.sunlit.late)
			for j in 21:
				if room.linen.curtains.night_latched:break
				await look_for(.61,window,64.)
			await look_for(2.41,window,58.,"Night curtains")
			ensure(room.linen.curtains.night_latched and room.linen.curtains.pairs[8].draw>.98,"Automatic night closure")
			await look_for(2.13,Vector3(-5.207,4.383,2.902),44.)
