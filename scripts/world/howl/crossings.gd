extends RefCounted
## One route, two independent skeletons. The seated traveller joins at
## the real lift and walks the recorded deck-local waypoints in order.
const Vault=preload("res://scripts/world/howl/vault.gd")
const UP:=Vector3.UP
const FEET=preload("res://scripts/world/howl/stair_feet.gd")
var hero:=Vault.new()
var guest:=Vault.new()
var walking_together:=false
var visitor
var breadcrumbs:Array[Dictionary]=[]
var last:=Vector3.INF
var guest_at:=Vector3.ZERO
var guest_heading:=.0
var following:=false
var started:=false
var push:=0.
var ashore:=false
var follower_speed:=0.
var flight_vault:=false
var waiting_at:=-1

func ready(game):
	if started:return
	started=true
	hero.reset(game.player.avatar.rig)
	guest.reset(null)
	guest_at=Vector3(.0,.016,3.118)
	guest_heading=0.
	last=Vector3.INF
	breadcrumbs.clear()
	following=false
	walking_together=false
	flight_vault=false
	waiting_at=-1
	push=0.

func stop(game,landed:=false):
	var dock=game.keep.grasp.lift
	var p=game.player
	p.eye.position.y=1.65
	if not landed:
		hero.reset(p.avatar.rig)
		if visitor:guest.reset(visitor)
	if visitor and is_instance_valid(visitor):
		var out:bool=landed and guest.landed
		if out:
			if visitor.get_parent()!=game.keep:visitor.reparent(game.keep)
			visitor.show()
			visitor.global_position=guest.last_contact
			visitor.animate(0.,0.,0.)
			ashore=true
		else:
			if visitor.get_parent()!=dock:visitor.reparent(dock)
			visitor.hide()
			visitor.reset_fabric()
			ashore=false
			visitor=null
	walking_together=false
	following=false
	breadcrumbs.clear()
	started=false
	waiting_at=-1
	push=0.

func field(game,dt:float):
	if not ashore or not visitor:return
	visitor.animate(dt,0.,0.)
	visitor.finish_pose(dt,game.keep.grasp.pressure,visitor.global_position.y)

func invite(game):
	var home=game.keep.cabin
	if not home.inside() or flight_vault:return
	ready(game)
	if walking_together:
		following=not following
		if not following:waiting_at=-1
		game.note("旅人跟随" if following else "旅人在原地等候")
		return
	var dock=game.keep.grasp.lift
	visitor=dock.passenger
	visitor.show()
	visitor.reset_fabric()
	visitor.global_transform=home.deck_frame*Transform3D(Basis.IDENTITY,guest_at)
	walking_together=true
	following=true
	follower_speed=0.
	game.note("旅人从升降台跟上来")

func candidate(game,check_space:=true) -> Dictionary:
	var home=game.keep.cabin
	if not home.inside() or hero.busy() or hero.landed or home.space.watching>=0.:return {}
	var look:Vector3=-game.xr.aim_ray().basis.z if game.xr_active() else game.player.facing()
	var direction:Vector3=home.deck_frame.basis.inverse()*look
	return Vault.possible(game,home,home.local_player(game),direction,check_space)

func held_window(i:int) -> bool:
	return i>=0 and (waiting_at==i or hero.route.get("window",-1)==i or guest.route.get("window",-1)==i)

func clear_for_guest(game,job:Dictionary) -> bool:
	# A guest invited late may find the window latched again. Re-open
	# it, wait for the moving glass and gather the fabric before pushing off.
	waiting_at=job.window
	if waiting_at<0:return true
	var room=game.keep.cabin.space
	var s:Dictionary=room.doors.sashes[waiting_at]
	if not s.unlatched:room.doors.sash(game,waiting_at)
	for cloth:Dictionary in room.linen.curtains.pairs:
		if cloth.window!=waiting_at:continue
		if cloth.draw>.27:return false
	return s.open>.961

func guest_landing(game,job:Dictionary,p:Vector3) -> Dictionary:
	if job.exterior:return job
	var end:Vector3=job.finish
	if not hero.route.is_empty():p=hero.route.finish
	if (p-end).slide(UP).length()>.719:return job
	var home=game.keep.cabin
	# Reserve the adjacent tread/board before letting go. Do not send
	# either person into a solid cabinet when both land and stand still.
	for offset:Vector3 in [Vector3.BACK,Vector3.FORWARD,job.face,-job.face]:
		var q:Vector3=end+offset*.703
		if (p-q).slide(UP).length()<.637:continue
		if job.kind=="Stair":
			if absf(offset.x)>.3:continue
			if q.x>3.19:q.y=FEET.height(q.z)+.068
		elif (q.x+5.90)*(end.x+5.90)<.0 or q.z>3.522 or q.z< -4.061:continue
		if not Vault.fits(game,home.deck_frame,q):continue
		var next:=job.duplicate()
		next.finish=q
		return next
	return {}

func request(game,job:Dictionary={}):
	if hero.busy() or hero.landed:return
	var home=game.keep.cabin
	if not home.inside():return
	if home.space.drinks.index>=0 or home.space.tea.drink>=0. or home.space.tea.serve>=0.:
		game.note("把杯子放稳再翻越")
		return
	ready(game)
	if job.is_empty():job=candidate(game)
	if job.is_empty():
		game.note("靠近低栏杆或先打开窗扇")
		return
	if job.window>=0 and held_window(job.window):
		game.note("等旅人先翻过去")
		return
	if walking_together and following and job.exterior and (guest_at.distance_to(job.start)>2.93 or guest.busy()):
		game.note("等待旅人跟上")
		return
	if walking_together and not following and job.exterior:
		following=true
		game.note("等旅人跟上再一起出去")
		return
	var rig=game.player.avatar.rig
	if not hero.start(job,rig):return
	home.space.stop_watching()
	home.space.hearth.hand_held=false
	home.space.touch.duration=0.
	home.space.linen.curtains.drag=-1
	if walking_together or not job.exterior:
		breadcrumbs.append({"p":job.start,"job":job.duplicate()})
		last=job.finish
	if job.exterior:flight_vault=true
	push=0.
	game.sound.field.hit(&"ink",game.player.global_position,-16.,1.21,1.94)

func check_side(game,planar:Vector3,dt:float):
	var home=game.keep.cabin
	if game.xr_active() or hero.busy() or planar.length_squared()<.1 or not home.keys.has(KEY_W):
		push=0.
		return
	var q:Vector3=home.local_player(game)
	if q.x<2.514 or q.x>3.155 or q.z<1.258 or q.z>2.662:
		push=0.
		return
	var along:Vector3=home.deck_frame.basis.inverse()*planar.normalized()
	if along.x>.703 and game.player.is_on_floor():push+=dt
	else:push=0.
	if push>.223:
		var job:=candidate(game)
		if job.get("kind","")=="Stair":request(game,job)
		push=0.

func walk_done(game,dt:float):
	var home=game.keep.cabin
	var p=game.player
	var pos:Vector3=home.local_player(game)
	if p.third_person or FEET.stair(pos):
		if not p.third_person:p.avatar.rig.animate(dt,Vector2(p.velocity.x,p.velocity.z).length(),.0)
		hero.feet.walk(p.avatar.rig,home.deck_frame,pos,dt)
	elif hero.feet.active:hero.feet.release(p.avatar.rig)
	if pos.distance_to(last)>.113:
		breadcrumbs.append({"p":pos})
		last=pos

func advance_guest(game,dt:float):
	if not walking_together:return
	var cabin=game.keep.cabin
	var deck:Transform3D=cabin.deck_frame
	if guest.busy():
		guest_at=guest.update(game,cabin,visitor,dt,false)
		visitor.finish_pose(dt,cabin.space.forces.wind,visitor.global_position.y)
		return
	if guest.landed:
		guest.absorb(game,visitor,dt)
		visitor.finish_pose(dt,Vector3.ZERO,visitor.global_position.y)
		return
	var p:Vector3=cabin.local_player(game)
	var active:bool=following and (flight_vault or guest_at.distance_to(p)>.926)
	if not hero.route.is_empty() and hero.pose_time<hero.route.duration*.54:active=false
	var previous:=guest_at
	if active:
		var remaining:=dt*minf(3.39,maxf(1.47,game.player.velocity.length()+.547))
		if flight_vault:remaining=dt*3.04
		while not breadcrumbs.is_empty() and remaining>.00001:
			var target:Dictionary=breadcrumbs[0]
			var needed:float=guest_at.distance_to(target.p)
			if needed>remaining:
				guest_at=guest_at.move_toward(target.p,remaining)
				break
			guest_at=target.p
			remaining-=needed
			if target.has("job"):
				if hero.busy() and not hero.dropping and hero.pose_time<.677:break
				if not clear_for_guest(game,target.job):break
				var adjusted:=guest_landing(game,target.job,p)
				if adjusted.is_empty():break
				guest.start(adjusted,visitor)
				waiting_at=-1
				breadcrumbs.pop_front()
				break
			breadcrumbs.pop_front()
	var shift:=guest_at-previous
	shift.y=0.
	if shift.length_squared()>.000002:guest_heading=lerp_angle(guest_heading,atan2(-shift.x,-shift.z),minf(dt*11.,1.))
	follower_speed=move_toward(follower_speed,shift.length()/maxf(.004,dt),dt*17.)
	visitor.global_transform=deck*Transform3D(Basis(UP,guest_heading),guest_at)
	visitor.animate(dt,follower_speed,.0)
	guest.feet.walk(visitor,deck,guest_at,dt)
	visitor.finish_pose(dt,cabin.space.forces.wind,visitor.global_position.y)

func advance(game,dt:float) -> bool:
	var home=game.keep.cabin
	var p=game.player
	ready(game)
	var busy:bool=hero.busy() or hero.landed
	if hero.busy():hero.update(game,home,p.avatar.rig,dt,true)
	elif hero.landed:
		hero.absorb(game,p.avatar.rig,dt)
		p.global_position=hero.last_contact
		p.velocity=Vector3.ZERO
		p.update_camera(dt)
	advance_guest(game,dt)
	if home.passage and (hero.dropping or hero.landed) and hero.air_time+hero.land_age>.67 and (not walking_together or (guest.dropping or guest.landed) and guest.air_time+guest.land_age>.67):
		home._expose(game,false)
	if hero.landed:
		if hero.land_age>=.35 and (not walking_together or guest.landed and guest.land_age>=.35):
			var point:=hero.last_contact
			var third:bool=p.third_person
			stop(game,true)
			home._restore_player(game)
			home.shutdown(game)
			p.global_position=point
			p.set_view(third and not game.xr_active())
			if game.xr_active():p.first_hand.hide()
			p.update_camera(dt)
			game.note("回到原野")
	return busy
