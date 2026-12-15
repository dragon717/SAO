extends "res://tests/howl_motion.gd"
## Input-driven companion route, side entry, steps and overboard landing.
const UP:=Vector3.UP
var team
var lens:Camera3D
var frames:=0
var trace:=false
var nearest:=0.
var sequence:=0
var spin_view:=false
var stage_label:="Board"
var lens_start:=0
var view:Transform3D
var span_start:=Vector3.ZERO
var maximum_gap:=0.
var footstep:=0
var jump_caps:=0

func camera(at:Vector3,point:Vector3,fov:=67.):
	if not lens:return
	lens.current=true
	lens.global_position=cabin.deck_frame*at
	lens.look_at(cabin.deck_frame*point,UP)
	lens.fov=fov

func photo(id:String,at:Vector3,point:Vector3,fov:=67.):
	if not graphics:return
	camera(at,point,fov)
	await snap(id)

func advance(ticks:int):
	for i in ticks:
		step(1)
		frames+=1

func walk_to(x:float,z:float,limit:=408):
	var mark:=Vector3(x,0.,z)
	var travelled:=0
	key(KEY_W)
	while travelled<limit and cabin.inside():
		var local:Vector3=cabin.local_player(game)
		var delta:=mark-local
		delta.y=0.
		if delta.length()<.14:break
		var aim:Vector3=cabin.deck_frame.basis*delta
		p.rotation.y=atan2(-aim.x,-aim.z)
		advance(1)
		travelled+=1
	key(KEY_W,false)
	advance(13)
	var q:Vector3=cabin.local_player(game)
	var gap:=Vector2(q.x-x,q.z-z).length()
	print("Walk ",mark," -> ",q," visitor ",team.guest_at," steps ",travelled)
	check(gap<.23,"Walk to "+str(mark))

func entry():
	team=cabin.crossing
	tap(KEY_V)
	tap(KEY_Y)
	advance(9)
	check(p.third_person and team.walking_together and team.visitor==k.grasp.lift.passenger,"The same lift passenger can follow")
	walk_to(.161,.237)
	walk_to(1.869,.219)
	walk_to(2.194,1.994)
	advance(37)
	p.rotation.y=k.yaw
	# World direction is obtained from the same deck as the contacts.
	var aim:Vector3=cabin.deck_frame.basis.x
	p.rotation.y=atan2(-aim.x,-aim.z)
	advance(4)
	var job:Dictionary=team.candidate(game)
	print("Step proposal ",job)
	check(job.get("kind","")=="Stair","Side approach offers a crossing")
	tap(KEY_SPACE)
	advance(17)
	await photo("A0reach",Vector3(1.16,1.751,-.113),Vector3(3.144,1.242,1.981))
	advance(15)
	await photo("A1lift",Vector3(1.836,1.669,.245),Vector3(3.195,1.618,2.023),74.)
	advance(15)
	await photo("A2land",Vector3(2.175,2.11,.17),Vector3(3.567,1.697,2.003),72.)
	advance(36)
	check(team.hero.count==1 and p.is_on_floor() and cabin.local_player(game).x>3.4,"Player clears side without using the stair entrance")
	print("Vault touch ",team.hero.hand_error," samples ",team.hero.visits," foot clearance ",team.hero.clearance," shoe ",team.hero.actual_gap)
	check(team.hero.hand_error<.032,"Palms contact the sloping handrail")
	advance(25)
	await photo("A3guest",Vector3(1.81,1.911,.043),Vector3(3.147,1.561,1.918),74.)
	advance(63)
	check(team.guest.count==1,"Traveller uses the same side vault")
	walk_to(4.135,.912)
	await photo("A4steps",Vector3(1.96,2.36,.819),Vector3(4.09,1.58,1.463),69.)
	walk_to(4.135,-1.318)
	await photo("A5treads",Vector3(3.623,4.913,-3.934),Vector3(4.103,3.02,-1.148),64.)
	walk_to(4.14,-3.414)
	advance(25)
	for shoes in [team.hero.feet,team.guest.feet]:
		print("TREADS ",shoes.visited.keys()," hits ",shoes.grounded," max_error=",shoes.max_error," slide=",shoes.slide," peak_vertical=",shoes.peak_vertical)
		check(shoes.visited.size()>=11 and shoes.grounded>70,"Plant soles on individual treads")
		check(shoes.slide<.016 and shoes.peak_vertical<.023,"Keep planted foot fixed to the moving oak")
	walk_to(1.957,-3.745)
	walk_to(1.568,-1.089)
	walk_to(-.412,-1.078)
	walk_to(-3.395,-1.048)
	walk_to(-6.839,-1.064)

func rail():
	var target:Vector3=space.pins.extension
	var dir:Vector3=cabin.deck_frame*target-p.eye.global_position
	p.rotation.y=atan2(-dir.x,-dir.z)
	p.pitch=asin(dir.normalized().y)
	p.update_camera(0.)
	advance(6)
	tap(KEY_E)
	advance(210)
	check(space.terrace.supported,"Extend the balcony through the crank")
	walk_to(-9.988,-1.074)
	advance(75)
	var heading:Vector3=-cabin.deck_frame.basis.x
	p.rotation.y=atan2(-heading.x,-heading.z)
	advance(4)
	check(team.candidate(game).get("kind","")=="Rail","Front guard moves with the outer bay")
	var stamp:float=k.flight.height
	tap(KEY_SPACE)
	advance(32)
	await photo("B0rail",Vector3(-11.722,5.138,-4.021),Vector3(-10.411,4.986,-1.016))
	advance(40)
	await photo("B1leap",Vector3(-12.122,4.561,-4.621),Vector3(-10.67,4.671,-1.12))
	advance(179)
	print("Left balcony ",team.hero.count," guest ",team.guest.count," y ",p.position.y," air ",stamp," stage ",cabin.stage," distance ",team.hero.last_contact.distance_to(team.guest.last_contact))
	check(team.hero.last_contact.distance_to(team.guest.last_contact)>.658,"Separate landing spots")
	check(team.hero.landed and team.guest.landed and team.ashore and not cabin.active(),"Both vault to the real meadow")
	check(p.collision_mask==3 and p.is_on_floor() and game.flight.ember.get_parent()==game.flight.bird,"Player feet and companion restore outside")

func run():
	await boot()
	board()
	if graphics:
		lens=Camera3D.new()
		lens.near=.041
		game.add_child(lens)
	await entry()
	await rail()
	await cleanup()

