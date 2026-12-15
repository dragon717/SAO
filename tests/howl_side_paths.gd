extends "res://tests/howl_crossings.gd"
## Walk up to the side rail under input. Test both approaches to the high
## sewing-room window, including a traveller separated by a latched pane.
const Vault=preload("res://scripts/world/howl/vault.gd")
var support_at:=INF
var guest_gap:=INF

func face(to:Vector3):
	var dir:Vector3=(cabin.deck_frame*to-p.eye.global_position).normalized()
	p.rotation.y=atan2(-dir.x,-dir.z)
	p.pitch=asin(dir.y)
	p.update_camera(0.)
	advance(6)

func side():
	team=cabin.crossing
	tap(KEY_V)
	tap(KEY_Y)
	advance(9)
	walk_to(.161,.237)
	walk_to(1.869,.219)
	walk_to(2.174,2.28)
	face(Vector3(3.133,1.57,1.919))
	key(KEY_W)
	advance(36)
	key(KEY_W,false)
	check(team.hero.route.get("kind","")=="Stair","Holding forward diagonally works against a solid rail")
	advance(78)
	var at:Vector3=cabin.local_player(game)
	print("Angled stair ",at," gap ",team.hero.actual_gap," slop ",team.hero.hand_error)
	check(at.x>3.5 and p.is_on_floor() and team.hero.actual_gap>.01,"Dynamic side step clears the rail and bears weight")
	for i in 146:
		if team.guest.count==1:break
		advance(1)
	print("Side partner ",team.guest_at," left ",team.breadcrumbs.size()," busy ",team.guest.busy()," count ",team.guest.count)
	check(team.guest.count==1,"Follower also uses angled stair entry")
	check(team.guest_at.distance_to(cabin.local_player(game))>.573,"Two bodies have room on the same staircase")
	walk_to(4.135,.912)
	walk_to(4.135,-1.318)
	walk_to(4.14,-3.414)
	walk_to(1.957,-3.745)
	walk_to(1.568,-1.089)
	walk_to(-.412,-1.078)
	walk_to(-3.427,-1.079)
	walk_to(-3.388,1.193)
	walk_to(-4.272,1.31)
	walk_to(-4.388,2.575)
	advance(26)

func window():
	var s:Dictionary=space.doors.sashes[6]
	face(space.pins.window6)
	check(team.candidate(game).is_empty(),"Solid casement above the bench blocks both routes")
	tap(KEY_E)
	advance(105)
	print("Opening ",s.open, " job ",team.candidate(game))
	check(s.open>.95 and team.candidate(game).get("window",-1)==6,"Handle and sewing bench approached from the hall")
	if s.open<.95:return
	tap(KEY_Y)
	tap(KEY_SPACE)
	for n in 176:
		advance(1)
		var foot:Vector3=cabin.local_player(game)
		if absf(foot.x+7.047)<.232:support_at=minf(support_at,foot.y)
		if n in [14,27,40,58]:
			await photo("S%d"%n,Vector3(-4.031,5.09,.947),Vector3(-5.31,4.85,2.365),73.)
		if n in [69,82,94,109,123,144,153,173]:
			await photo("S%d"%n,Vector3(-8.367,5.197,1.051),Vector3(-6.891,4.87,2.69),67.)
	print("OUT ",cabin.local_player(game)," gap ",team.hero.actual_gap," palm ",team.hero.hand_error," seat ",support_at)
	check(team.hero.count==2 and p.is_on_floor() and cabin.local_player(game).x< -7.81,"Land on clear boards past the teacups")
	check(support_at>3.91 and support_at<4.28 and team.hero.hand_error<.039,"Use chair seat and sill as separate contacts")
	check(not team.following and team.guest_at.x> -5.,"Waiting traveller stays in the hat room")
	face(s.center)
	tap(KEY_E)
	advance(100)
	print("Closed from outside ",s.open," focus ",space.action_id)
	check(s.open<.03 and team.candidate(game).is_empty(),"Close from the balcony and stay clear of the jamb")
	tap(KEY_Y)
	for n in 349:
		advance(1)
		if team.guest.busy() and team.guest.route.get("window",-1)==6:
			guest_gap=minf(guest_gap,s.open)
	print("FOLLOW ",team.guest_at," guest ",team.guest.count," waited ",guest_gap)
	check(team.guest.count==2 and guest_gap>.925 and guest_gap<=1.,"Guest opens glass and waits for the complete swing")
	check(team.guest_at.distance_to(cabin.local_player(game))>.572,"Clear the seat for a second landing")
	face(s.center)
	print("RETURN proposal ",team.candidate(game))
	tap(KEY_SPACE)
	for n in 349:
		advance(1)
		if n in [29,58,95,127]:
			await photo("R%d"%n,Vector3(-8.286,5.126,1.005),Vector3(-6.891,4.87,2.69),73.)
	print("BACK ",cabin.local_player(game)," guest ",team.guest_at," ",team.hero.count," ",team.guest.count)
	check(team.hero.count==3 and team.guest.count==3 and cabin.inside(),"Both can return through the same window")
	check(p.is_on_floor() and cabin.local_player(game).x> -4.795 and team.guest_at.x> -4.795,"Return beyond the edge of the worktop")
	check(team.guest_at.distance_to(cabin.local_player(game))>.573,"A free space by the bench for each visitor")

func run():
	await boot()
	board()
	if graphics:
		lens=Camera3D.new()
		lens.near=.044
		game.add_child(lens)
	await side()
	await window()
	await cleanup()
