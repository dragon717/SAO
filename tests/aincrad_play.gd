extends SceneTree
## Test the new default entry directly. Do not rely on the legacy test scene or on editor selection.
const G=preload("res://scripts/world/aincrad/geography.gd")
var game
var passed:=0
var failed:=0

func _initialize() -> void:
	call_deferred("check_game")

func check(ok:bool,what:String) -> void:
	if ok:
		passed+=1
		print("PASS  ",what)
	else:
		failed+=1
		printerr("FAIL  ",what)

func ticks(n:int) -> void:
	for i in n:await physics_frame

func key(code:Key) -> void:
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.pressed=true
	game._unhandled_input(e)
	e.pressed=false
	game._unhandled_input(e)

func move_to(x:float,z:float) -> void:
	game.player.position=Vector3(x,game.land.height_at(x,z)+.124,z)
	game.player.velocity=Vector3.ZERO
	game.player.update_camera(0.)
	await ticks(14)

func sweep(start:Vector3,direction:Vector3,length_m:float) -> float:
	var col:CollisionShape3D=game.player.get_child(0)
	var request:=PhysicsShapeQueryParameters3D.new()
	request.shape=col.shape
	request.transform=Transform3D(Basis.IDENTITY,start+col.position+Vector3.UP*.1)
	request.motion=direction*length_m
	request.collision_mask=3
	request.exclude=[game.player.get_rid()]
	return float(game.player.get_world_3d().direct_space_state.cast_motion(request)[0])*length_m

func test_destinations(world) -> void:
	check(world.posts.size()>=20 and world.country.get_meta("placements")>3500,"The western arc links the dressed first floor and exterior decks")
	check(world.disc.get_meta("water_triangles")>250 and game.land.river.lake==world.shallows,"Lake geometry and water state are live")
	for label in ["东街市集","浅草坡","林间遗迹","东北湖畔","托尔巴纳","迷宫入口","云海仰望","百层俯瞰"]:
		var post:Dictionary={}
		for candidate:Dictionary in world.posts:
			if candidate.label==label and candidate.base.z>300. and candidate.base.z<400.:post=candidate
		check(not post.is_empty(),"A labelled stone exists for "+label)
		if post.is_empty():continue
		await move_to(post.base.x+1.14,post.base.z)
		check(game.local_prompt().contains(label),"Approaching the correct stone selects "+label)
		key(KEY_E)
		await ticks(43)
		if not game.player.is_on_floor() or game.player.position.distance_to(post.target)>.57:
			print("CHECK STANDING ",label," aim ",post.target," got ",game.player.position," floor ",game.player.is_on_floor())
		check(game.player.is_on_floor() and game.player.position.distance_to(post.target)<.57,"Solid landing at "+label)
		check(game.flight.bird.global_position.distance_to(game.player.global_position)<4.2 or game.flight.in_hearth,"The palm companion can travel to "+label)
		var deck:=G.on_deck(post.target)
		check(deck==world.outside and world.observation.visible==deck and world.town.visible!=deck,"Exterior and inhabited floor are mutually exclusive in "+label)
		if label=="东北湖畔":
			var foot:=G.ground(G.LAKE)
			var river=game.land.river
			check(river.depth(game.land,foot)>1. and river.flow(game.land,foot)==Vector3.ZERO,"Lake depth does not apply the local stream current")
			river.feet(game.land,foot,2.)
			river.finger(game.land,&"test",Vector3(1040.,3.05,-1978.),.016)
			river.finger(game.land,&"test",Vector3(1040.,2.97,-1978.),.016)
			var state:Dictionary=river.capture()
			check(state.has("lake") and state.lake.next==2,"Feet and tracked finger disturb the water surface independently")
			for i in 37:river.advance(.1)
			check(not world.shallows.active,"Wake energy decays")
			river.restore(state)
			check(world.shallows.active and world.shallows.wavefronts==state.lake.fronts,"Time rewind restores both wake packets")
			river.restore({})
			check(not world.shallows.active,"Lake is still after reset")
		if deck:
			game.flight.send(game,true)
			check(Vector2(game.flight.to.x,game.flight.to.z).distance_to(Vector2(G.deck_center(G.deck(game.player.position)).x,G.deck_center(G.deck(game.player.position)).z))<G.DECK_RADIUS,"A released companion cannot target the void")
			check(world.observation.castle.get_meta("placements")>=100 and world.observation.air.get_shader_parameter("water")!=null,"Real castle geometry and atmosphere loaded at "+label)
			if label=="云海仰望":
				check(game.travel_to("arena"),"Travel from a deck")
				await ticks(5)
				check(game.travel_to("meadow"),"Return to the exterior deck")
				await ticks(8)
				check(world.outside and game.player.position.distance_to(post.target)<.34,"Exterior camera zone survives the trip")
		var home:Dictionary={}
		for candidate:Dictionary in world.posts:
			if candidate.label=="转移门广场" and candidate.base.distance_to(game.player.position)<5.5:home=candidate
		check(not home.is_empty(),"Return stone is within reach of "+label)
		if home.is_empty():game.reset_meadow();await ticks(8);continue
		var approach:Vector3=home.base.lerp(game.player.position,.39)
		await move_to(approach.x,approach.z)
		check(game.local_prompt().contains("广场"),"Return is available at "+label)
		key(KEY_E)
		await ticks(42)
		check(game.player.position.distance_to(world.PLAZA)<.47 and not world.outside,"Actual interact key from "+label+" returns to the crystal square")
	# Check that the deck boundary and the floor's void both restore normal collision.
	var below:Vector3=G.BELOW
	game.player.position=below+Vector3(9.5,.21,.0)
	await ticks(12)
	check(world.outside and game.player.position.distance_to(below)<6.2,"The camera deck is bounded")
	game.reset_meadow()
	await ticks(8)
	check(not world.outside and not world.observation.visible and world.town.visible,"Restore from sky returns to the town layer")

func check_town_view(world) -> void:
	check(world.rooflines.size()>100 and world.rooflines.size()==world.street_ranges.size(),"Town meshes have restorable street visibility ranges")
	var shadow:float=game.sun.directional_shadow_max_distance
	world.roof_view(game,Vector3(-136.,74.,462.))
	var cleared:bool=world.over_town
	for i in world.rooflines.size():
		var wall:GeometryInstance3D=world.rooflines[i]
		if wall.get_meta("role") in ["district","highstreet","perimeter","abbey"]:
			cleared=cleared and wall.visibility_range_end>=735.
	check(cleared and game.sun.directional_shadow_max_distance>shadow,"High camera can see beyond the roofline and the curtain walls cast shadows")
	world.roof_view(game,Vector3(.0,13.,335.))
	check(world.over_town,"Small camera bobbing at the eaves does not repeatedly switch the city")
	world.roof_view(game,Vector3(.0,1.65,335.))
	var reset:bool=not world.over_town
	for i in world.rooflines.size():
		reset=reset and is_equal_approx(world.rooflines[i].visibility_range_end,world.street_ranges[i])
	check(reset and is_equal_approx(shadow,game.sun.directional_shadow_max_distance),"Every mesh and the sun recover their street range after descent")
	world.roof_view(game,Vector3(.0,32.,-3800.))
	check(not world.over_town,"Remote high ground leaves town visibility at its economical distance")

func check_game() -> void:
	var path:String=ProjectSettings.get_setting("application/run/main_scene")
	check(path=="res://scenes/Aincrad.tscn","The game starts in the new scene")
	if change_scene_to_file(path)!=OK:quit(1);return
	await scene_changed
	game=current_scene
	game.sound.muted=true
	await ticks(5)
	var world=game.aincrad
	var start:Vector3=game.spawn_point()
	check(game.mode=="title" and game.player.position.distance_to(start)<.4 and start.z>340.,"The starting camera belongs to the plaza")
	check(world.town.get_meta("placements")>1200 and world.town.get_meta("shapes")>900 and world.town.get_meta("travellers")>70,"The packed city contains the street ensemble, architecture and solid bodies")
	check(world.disc.get_meta("tiles")>200 and game.land.get_node_or_null("WindwardScenery/River")!=null,"The terrain and baked river assets are both loaded")
	key(KEY_ENTER)
	await ticks(8)
	check(game.mode=="play" and game.link.active and game.player.is_on_floor(),"Link Start opens over a solid plaza")
	game.link.stop()
	check_town_view(world)
	var friend:Vector3=game.guests.target(0)
	check(friend.z>338 and game.guests.actors.size()==4 and game.guests.sprites.size()==9,"The existing guests live in the town")
	check(game.guests.touch(game,&"finger",friend),"Physical touch finds the relocated forest guest")
	await ticks(16)
	check(game.guests.smile.visible,"Touch response is visible at the new position")
	game.guests.touch(game,&"finger",null)
	await ticks(297)
	check(game.flight.bird.global_position.distance_to(game.flight.arrival_roost)<.86,"The opening delivery returns to the town roost, not the river")
	var swift=game.flight.swift
	check(swift.visible and swift.get_parent()==game.flight.day_roost and swift.global_position.distance_to(world.PERCH)<1.6,"The real swift perches near the other visitors while the flame is active")
	await move_to(world.PERCH.x-.7,world.PERCH.z+.56)
	check(game.local_prompt().contains("灯翎"),"The bird has an approach prompt")
	key(KEY_E)
	await ticks(4)
	check(not game.flight.fire_first and swift.get_parent()==game.flight.bird and swift.global_position.distance_to(game.player.position)<2.54,"The same swift becomes an interactive palm companion")
	game.flight.companion(true)
	await ticks(3)
	check(swift.get_parent()==game.flight.day_roost and game.flight.ember.visible,"The swift goes back to its home post when the flame is selected")
	check(game.rite.sample(game,game.player.position)>=0.,"Cloud sampling is safe outside the old texture")
	check(sweep(Vector3(0,0,329),Vector3.FORWARD,95.)>90.,"A player capsule fits the full northern walk and arch")
	check(sweep(Vector3(10.,0.,334),Vector3.RIGHT,107.)>106.,"East shopping street is passable through the arch")
	check(sweep(Vector3(80.,0.,334),Vector3.BACK,10.)<7.,"Market walls stop the player")
	check(sweep(Vector3(.0,.0,52.),Vector3.FORWARD,19.)>18.8,"North gate opens to the valley")
	await move_to(.02,337.1)
	check(game.local_prompt().contains("北门"),"Central crystal offers onward transfer")
	game.time_stopped=true
	check(world.near_station(game)==-1 and not game.local_action(),"Time stop suppresses transfer")
	game.time_stopped=false
	key(KEY_E)
	await ticks(11)
	check(game.player.position.distance_to(world.FIELD)<.51 and game.player.is_on_floor(),"E takes the player to the northern valley")
	check(game.keep.is_inside_tree() and game.keep.visible and game.keep.origin.distance_to(game.player.position)<15.,"The walking castle is reachable from the arrival point")
	var aim:Vector3=game.keep.origin-game.player.position
	game.player.rotation.y=atan2(-aim.x,-aim.z)
	game.player.update_camera(0.)
	check(game.keep.nearby(game),"The castle pilot can take control")
	key(KEY_E)
	check(game.keep.engaged(),"Actual interact key takes the helm")
	key(KEY_E)
	check(not game.keep.engaged(),"Releasing the helm returns control")
	await ticks(34)
	await move_to(3.11,11.39)
	game.player.rotation.y=0.
	check(game.local_prompt().contains("广场"),"The north stone offers a return trip")
	key(KEY_E)
	await ticks(13)
	check(game.player.position.distance_to(start)<.48,"The return anchor is clear")
	check(game.travel_to("arena"),"Arena still loads")
	await ticks(5)
	check(game.travel_to("meadow"),"Town state reattaches after travel")
	await ticks(4)
	check(game.player.position.z>340. and game.player.max_extent>9000. and world.is_inside_tree(),"A saved town pose is not clamped to the old square")
	game.reset_meadow()
	await ticks(10)
	check(game.player.is_on_floor() and game.player.position.distance_to(start)<.32 and game.guests.actors[0].global_position.z>340.,"Reset preserves the plaza and NPCs")
	for p in [Vector2(0,33.),Vector2(0,31.),Vector2(-735,-1050.),Vector2(884,-1636.),Vector2(0,-9138.)]:
		var point:=Vector3(p.x,game.land.height_at(p.x,p.y),p.y)
		var trace:Dictionary=game.player.trace(point+Vector3.UP*13.,point-Vector3.UP*6.,1)
		check(not trace.is_empty() and trace.position.distance_to(point)<.22,"Walk surface and query agree at "+str(p))
	await test_destinations(world)
	print("Aincrad play ",passed," passed, ",failed," failed")
	game.queue_free()
	await ticks(6)
	quit(int(failed>0))

