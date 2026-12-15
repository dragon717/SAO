extends RefCounted
## The player, the two decks, the sky and the meadow all use the same World3D.
## The cabin follows the chassis in yaw and height; the suspension absorbs roll.
## A saved reference frame transports the standing player once per physics tick.
const Flight=preload("res://scripts/world/howl/flight.gd")
const Grasp=preload("res://scripts/world/howl/grasp.gd")
const Landing=preload("res://scripts/world/howl/landing.gd")
const Rooms=preload("res://scripts/world/howl/rooms.gd")
const LIFT=Vector3(0,0,2.95)
const UP=Vector3.UP
const OPEN=Landing.TRAVEL+.64
const DECK_LEVEL=-3.18
const CLEAR_WINDOW=15.
enum State { FREE, STOP, CALL, DOCK, BOARD, CREW, UPWARD, INSIDE, STEP_IN, DOWNWARD, EXIT, RETRACT }
var stage:=State.FREE
var space:=Rooms.new()
var crossing:=preload("res://scripts/world/howl/crossings.gd").new()
var sunlit:=preload("res://scripts/world/howl/sunlight.gd").new()
var keys:Dictionary={}
var seconds:=0.
var amount:=0.
var opening:=0.
var seam:=preload("res://scripts/world/howl/room_seams.gd").new()
var passage:=false
var escort:=false
var ride_yaw:=0.
var walked:=0.
var old_view:=false
var approach:=Vector3.ZERO
var walk_time:=.0
var deck_frame:=Transform3D.IDENTITY
var cruise:=false
var landing_requested:=false
var safe_origin:=Vector3.ZERO
var safe_heading:=0.
var quiet:=false

func active() -> bool:return stage!=State.FREE
func aboard() -> bool:return stage>=State.BOARD and stage<=State.EXIT
func inside() -> bool:return stage==State.INSIDE

func enter_state(step:State):
	stage=step
	seconds=0.

func _near(game) -> bool:
	var delta:Vector3=game.player.position-game.keep.origin
	return delta.x*delta.x+delta.z*delta.z<CLEAR_WINDOW*CLEAR_WINDOW

func _allowed(game) -> bool:
	return game.place=="meadow" and game.mode=="play" and not (game.link.active or game.trial.active() or game.held or game.cleave_mode or game.time_stopped or game.dance.playing() or game.rite.running())

func available(game) -> bool:
	var g=game.keep.grasp
	return stage==State.DOCK or (stage==State.FREE and g.state==Grasp.Step.TIED and g.lift.occupied() and not g.lift.recall)

func at_gate(game) -> bool:
	if not available(game) or not _allowed(game):return false
	var car=game.keep.grasp.lift.car
	var p:Vector3=car.to_local(game.player.global_position)
	return p.x>=-.97 and p.x<=2.72 and absf(p.z)<1.27 and absf(p.y)<1.27

func ground_prompt(game) -> String:
	if at_gate(game):return "乘升降台进城堡"
	if stage==State.DOCK:
		var m:float=game.player.position.distance_to(game.keep.grasp.lift.landing)
		return "升降台 · %.0f 米    L 收回"%m if not game.xr_active() else "升降台 · %.0f 米"%m
	if stage==State.CALL and game.keep.grasp.lift.waiting:return "请退到吊篮侧面"
	if stage==State.CALL or stage==State.STOP:return "升降台正在下放"
	return ""

func call_lift(game):
	if not _allowed(game):return
	var w=game.keep
	var dock:Landing=w.grasp.lift
	if at_gate(game):
		board(game)
		return
	if stage==State.DOCK:
		recall(game)
		game.note("升降台收回舱内")
		return
	if available(game):
		if w.engaged():w.release(game)
		game.note("走上吊篮前的木坡板")
		return
	if active():return
	if w.grasp.active() or w.stage!=Flight.Stage.GROUND:
		game.note("请先降落，或等临时站的旅人下地")
		return
	if not _near(game):
		game.note("走近城堡再叫梯")
		return
	if crossing.ashore:crossing.stop(game)
	if w.engaged():w.release(game)
	game.flight.let_go()
	space.preload_rooms()
	dock.build()
	dock.reserved=true
	w.cruise=0.
	enter_state(State.STOP)
	game.note("已叫梯 · 等四足站稳")

func board(game):
	if not at_gate(game):return
	var w=game.keep
	var dock:Landing=w.grasp.lift
	escort=w.grasp.state==Grasp.Step.TIED
	if w.engaged():w.release(game)
	game.cancel_cast()
	game.flight.let_go()
	space.preload_rooms()
	var player=game.player
	safe_origin=player.position
	safe_heading=player.rotation.y
	old_view=player.third_person
	player.set_view(false)
	player.first_hand.hide()
	player.velocity=Vector3.ZERO
	player.dash=0.
	player.jump_requested=false
	player.collision_mask=Rooms.LAYER
	if game.xr_active():
		game.xr.travel=false
		game.xr.pinching=false
		game.xr.right_down=false
		game.xr.blocked=false
		game.xr.weapon.hide()
	keys.clear()
	ride_yaw=player.rotation.y
	approach=dock.car.to_local(player.position)
	walk_time=maxf(.36,approach.length()/2.28)
	quiet=false
	passage=false
	amount=OPEN
	enter_state(State.BOARD)
	game.note("升降台 · 进舱")

func _station(w) -> bool:return w.grasp.state==Grasp.Step.TIED

func _top(w) -> Transform3D:
	var pivot:Vector3=w.origin
	pivot.y=w.hull.position.y+DECK_LEVEL
	return Transform3D(Basis(UP,w.yaw),pivot)

func _deck(w) -> Transform3D:
	var top:=_top(w)
	var axis:=top.basis*Basis(UP,-PI*.5)
	return Transform3D(axis,top.origin-axis*LIFT)

func _expose(game,yes:bool):
	var w=game.keep
	if yes:
		space.register(w,game)
		space.deck.global_transform=_deck(w)
		space.deck.show()
		space.atmosphere.enter(game,space.focus)
		space.hearth.enter(game.flight)
		space.touch.enter(game)
	elif space.deck:space.clear()
	w.hull.works.occupied(yes)
	if yes:seam.open()
	else:seam.close()
	w.hull.body.mesh=w.hull.NEAR
	w.effects.lights.visible=not yes and game.flight.evening*.67>.12
	w.effects.aura.visible=not yes and game.flight.evening*.67>.01
	passage=yes

func _set_frame(game):
	var next:=_deck(game.keep)
	if passage:
		space.deck.global_transform=next
		# Physics otherwise consumes the previous transform during ascent.
		space.deck.get_node("Walkable").force_update_transform()
		space.terrace.movable.force_update_transform()
		for pair:Dictionary in space.doors.sashes:
			for leaf in pair.parts:leaf.get_node("CasementBody").force_update_transform()
		for door:Dictionary in space.panels.values():door.latch.force_update_transform()
	if inside() and not (crossing.hero.dropping or crossing.hero.landed):
		var p=game.player
		var update:=next*deck_frame.affine_inverse()
		p.global_transform=(update*p.global_transform).orthonormalized()
		p.velocity=update.basis*p.velocity
	deck_frame=next

func _travel(game,dt:float):
	var w=game.keep
	var dock:Landing=w.grasp.lift
	var player=game.player
	var top:=_top(w)
	dock.platform(w.hull,top.origin,top.basis,amount,opening)
	var car:=dock.car.global_transform
	var side:=.415 if escort else 0.
	var rest:=Vector3(-.16,.024,side)
	if stage==State.BOARD or stage==State.STEP_IN:
		var u:=smoothstep(0.,walk_time,seconds)
		var p:=approach.lerp(rest,u)
		if stage==State.BOARD:
			p.y=lerpf(approach.y,.023,smoothstep(0.,.58,u))
			if escort and u>.55 and not dock.recall:dock.recall=true
		player.global_position=car*p
		if u>=1.:
			if stage==State.BOARD:
				if escort:
					dock.recall=true
					enter_state(State.CREW)
				else:enter_state(State.UPWARD)
			else:enter_state(State.DOWNWARD)
			passage=seam.occupied
	elif stage==State.EXIT:
		var u:=smoothstep(0.,1.22,seconds)
		var point:=car*(rest+Vector3(2.67*u,0.,0.))
		var h:float=game.land.height_at(point.x,point.z)
		point.y=lerpf(point.y,h+.056,smoothstep(.39,1.,u))
		player.global_position=point
		if u>=1.:
			_restore_player(game)
			if escort:
				dock.progress=OPEN
				dock.turn=0.
				dock.recall=false
				dock.reserved=false
				dock.passenger.show()
				enter_state(State.FREE)
			else:enter_state(State.DOCK)
			escort=false
			game.note("回到原野")
	else:
		player.global_position=car*rest
	if escort and dock.reserved and dock.passenger.visible:
		dock.passenger.position=car*Vector3(-.18,.02,-.446)
		dock.passenger.animate(dt,0.)
		dock.passenger.finish_pose(dt,Vector3.ZERO,dock.car.position.y)
	if not game.xr_active() and stage in [State.UPWARD,State.DOWNWARD] and not quiet:
		var u:=smoothstep(.17,1.91,seconds)
		player.rotation.y=lerp_angle(ride_yaw,w.yaw-PI/2.,u)
		player.pitch=lerpf(player.pitch,-.036,1.-exp(-dt*2.93))
	player.update_camera(dt)

func _restore_player(game):
	var p=game.player
	p.collision_mask=3
	p.velocity=Vector3.ZERO
	p.floor_snap_length=.30
	p.floor_constant_speed=false
	p.jump_requested=false
	p.set_view(old_view and not game.xr_active())
	if game.xr_active():p.first_hand.hide()
	if game.xr_active():
		game.xr.travel=false
		game.xr.pinching=false
	keys.clear()

func before_transfer(game):
	seam.restore_scale()
	seam.close(false)
	sunlit.release(game)
	crossing.stop(game)
	if not active():return
	if aboard():
		game.player.position=safe_origin
		game.player.rotation.y=safe_heading
		_restore_player(game)
	shutdown(game)

func shutdown(game):
	if crossing.started:crossing.stop(game)
	var w=game.keep
	var lift:Landing=w.grasp.lift
	if space.deck:_expose(game,false)
	if lift.reserved or escort:
		lift.reserved=false
		lift.recall=false
		lift.turn=0.
		lift.progress=0.
		lift.hide_car()
		if lift.built:lift.passenger.show()
	w.hull.works.shutter(0.)
	if active():w.cruise=1.
	escort=false
	quiet=false
	cruise=false
	landing_requested=false
	opening=0.
	amount=0.
	keys.clear()
	enter_state(State.FREE)

func recall(game):
	if stage==State.DOCK and not at_gate(game):enter_state(State.RETRACT)

func ride_down(game):
	if not inside() or crossing.hero.busy() or crossing.hero.landed:return
	var w=game.keep
	if w.stage!=Flight.Stage.GROUND and not _station(w):
		game.note("飞行中 · 降落后才能下梯")
		return
	var p:=local_player(game)
	if p.z<1.76 and p.z>=.5 and p.y<1. and absf(p.x)<.73 and space.panels.Entry.open<.85:
		space.panels.Entry.request=true
		space.panels.Entry.latched=false
		game.note("等绿门打开再登梯")
		return
	if absf(p.x)>.73 or p.z<.5 or p.y>1.:
		game.note("请回到一楼的绿门前")
		return
	var dock:Landing=w.grasp.lift
	crossing.stop(game)
	dock.prepare(w.origin,w.yaw)
	dock.reserved=true
	escort=_station(w)
	dock.passenger.visible=escort
	game.player.set_view(false)
	game.player.first_hand.hide()
	keys.clear()
	game.player.velocity=Vector3.ZERO
	approach=dock.car.to_local(game.player.position)
	ride_yaw=game.player.rotation.y
	quiet=false
	walk_time=maxf(.36,approach.length()/2.28)
	enter_state(State.STEP_IN)

func local_player(game) -> Vector3:
	return deck_frame.affine_inverse()*game.player.global_position

func attic_player(game) -> Vector3:
	return Rooms.ATTIC.affine_inverse()*local_player(game)

func action(game):
	if not inside() or crossing.hero.busy() or crossing.hero.landed:return
	var p:=local_player(game)
	space.see(game)
	if space.use(game,p):return
	if p.y<1. and absf(p.x)<.93 and p.z>1.33:ride_down(game)
	elif space.prompt(p)=="舵轮":toggle_flight(game)
	else:
		if game.xr_active() and not game.xr.platform.controller_aim():toggle_flight(game)
		else:game.note(guide(game))

func toggle_flight(game):
	if not inside() or crossing.hero.busy() or crossing.hero.landed:return
	var w=game.keep
	if _station(w):
		w.grasp.request(game,w.grasp.index)
		cruise=true
		game.note("已回舱 · 松爪离站")
	elif w.stage==Flight.Stage.GROUND:
		w.toggle(game)
		cruise=true
		game.note("展翼 · 进入环游")
	elif w.stage==Flight.Stage.FLY:
		landing_requested=not landing_requested
		game.note("寻找适合降落的空地" if landing_requested else "继续环游")
	else:game.note("正在起降")

func drive(w) -> Vector3:
	if not cruise or w.stage!=Flight.Stage.FLY:return Vector3.ZERO
	if landing_requested and w.open_ground(w.origin+Basis(UP,w.yaw).x*w.flight.velocity*.25):
		landing_requested=false
		cruise=false
		w.flight.toggle()
		return Vector3.ZERO
	# Large gentle arc. Move the centre inward as we approach the map edge.
	var heading:=Basis(UP,w.yaw)
	var v:=Vector3(-w.origin.x,0.,-w.origin.z)
	var steer:=.30
	if v.length()>29.:
		steer=clampf(angle_difference(w.yaw,atan2(-v.z,v.x))*1.52,-.66,.66)
	var power:=.574 if v.length()<39. else .26
	return Vector3(steer,power,1. if w.flight.height<11.8 else 0.)

func walk(game,dt:float):
	var p=game.player
	var input:=Vector2(float(keys.has(KEY_D))-float(keys.has(KEY_A)),float(keys.has(KEY_S))-float(keys.has(KEY_W)))
	if game.xr_active():
		var xr=game.xr
		if xr.platform.controller_aim() and xr.support_hand.get_has_tracking_data():
			var stick:Vector2=xr.support_hand.get_vector2(&"primary")
			if stick.length()>.19:input=Vector2(stick.x,-stick.y)
	var forward:Vector3=p.facing()
	var desired:Vector3=(forward*(-input.y)+forward.cross(UP)*input.x).limit_length(1.)*(3.62 if keys.has(KEY_SHIFT) else 2.16)
	desired=deck_frame.basis*space.doors.clearance(local_player(game),deck_frame.basis.inverse()*desired,dt,game.xr_active())
	var planar:=Vector3(p.velocity.x,0,p.velocity.z).move_toward(desired,dt*14.)
	p.velocity=planar+UP*maxf(-6.,p.velocity.y-17.6*dt)
	if p.is_on_floor() and p.velocity.y<0.:p.velocity.y=0.
	p.move_and_slide()
	p.update_camera(dt)
	var local:=local_player(game)
	if local.y<-.53 or local.y>6.58 or local.x< -8.86-space.terrace.travel or (local.x>5.36 or local.z< -7.114) and not space.north.on_deck(local,.063) or local.z>5.34:
		p.global_position=deck_frame*Vector3(.48,.04,.9)
		p.velocity=Vector3.ZERO
	if p.third_person:
		p.avatar.animate(dt,planar.length(),0.)
	crossing.walk_done(game,dt)
	# Contact with the rail cancels velocity, not the player's intent.
	crossing.check_side(game,desired,dt)
	if planar.length()>.28 and p.is_on_floor():
		walked+=dt*planar.length()
		if walked>.78:
			walked=0.
			game.sound.field.hit(&"joint",p.position,-27.,1.81,1.37)

func advance(game,dt:float):
	seam.track()
	sunlit.advance(game,dt)
	if not passage:seam.outer.follow(sunlit.dusk if sunlit.active else game.flight.evening)
	if not active():
		seam.field_scale(dt)
		crossing.field(game,dt)
		return
	var w=game.keep
	var dock:Landing=w.grasp.lift
	seconds+=dt
	_set_frame(game)
	match stage:
		State.STOP:
			if absf(w.speed)>.027 or absf(w.turn)>.024:return
			for foot in w.feet:
				if foot.swing:return
			dock.prepare(w.origin,w.yaw)
			dock.passenger.hide()
			dock.reserved=true
			game.sound.field.hit(&"joint",w.hull.position,-7.,.69,11.)
			amount=0.
			enter_state(State.CALL)
		State.CALL,State.DOCK,State.RETRACT:
			if stage==State.CALL:
				dock.waiting=amount<Landing.TRAVEL and dock.blocked(game.player.global_position)
				if not dock.waiting:amount=move_toward(amount,OPEN,dt)
				if amount>=OPEN:
					enter_state(State.DOCK)
					game.sound.field.hit(&"glass",dock.landing,-10.,1.05,9.)
			elif stage==State.RETRACT:
				amount=move_toward(amount,0.,dt)
				if amount<=0.:
					shutdown(game)
					return
			elif not _near(game):recall(game)
			dock.progress=amount
			dock.platform(w.hull,_top(w).origin,dock.axes,amount,0.)
		State.BOARD,State.STEP_IN,State.EXIT:
			_travel(game,dt)
		State.CREW:
			game.player.global_position=dock.car.global_transform*Vector3(-.16,.024,.415)
			game.player.update_camera(dt)
			if dock.progress<=OPEN:
				dock.reserved=true
				dock.recall=false
				amount=dock.progress
				enter_state(State.UPWARD)
		State.UPWARD,State.DOWNWARD:
			var going_up:=stage==State.UPWARD
			if not escort or w.grasp.rest>.55:
				if not going_up and opening>0.:
					opening=move_toward(opening,0.,dt*1.36)
				else:amount=move_toward(amount,0. if going_up else OPEN,dt)
			dock.progress=amount
			var enclosed:=_top(w).origin.distance_to(dock.landing)*Landing.fraction(amount)<2.54
			if enclosed!=passage:_expose(game,enclosed)
			if going_up and amount<=0.:opening=move_toward(opening,1.,dt*1.42)
			_travel(game,dt)
			if going_up and opening>=1.:
				dock.passenger.hide()
				game.player.floor_constant_speed=true
				game.player.floor_snap_length=.43
				game.player.velocity=Vector3.ZERO
				game.sound.field.hit(&"glass",dock.car.position,-15.,.98,3.)
				enter_state(State.INSIDE)
				game.note("欢迎回家")
			elif not going_up and amount>=OPEN:
				if not escort:dock.passenger.hide()
				enter_state(State.EXIT)
		State.INSIDE:
			dock.platform(w.hull,_top(w).origin,_top(w).basis,0.,1.)
			if not crossing.advance(game,dt):walk(game,dt)
			seam.travel_scale(dt)
	if passage:
		w.effects.lights.hide()
		w.effects.aura.hide()
		space.step(game,dt,local_player(game),smoothstep(0.,1.,opening))
		seam.outer.follow(sunlit.dusk if sunlit.active else game.flight.evening)
		seam.outer.synchronize(seam.links)

func input(game,event:InputEvent) -> bool:
	if event is InputEventKey:
		var code:int=event.physical_keycode if event.physical_keycode else event.keycode
		if inside() and code==KEY_H:
			space.hearth.hand_held=event.pressed
			return true
		if not event.pressed:
			keys.erase(code)
			return aboard()
		if event.echo:return aboard()
		if code==KEY_L:
			if inside():ride_down(game)
			elif not aboard():call_lift(game)
			return true
		if not aboard():return false
		match code:
			KEY_P,KEY_ESCAPE:game.menu()
			KEY_M:game.sound.muted=not game.sound.muted
			KEY_R:game.ask_reset()
			KEY_W,KEY_A,KEY_S,KEY_D,KEY_SHIFT:
				if inside():keys[code]=true
			KEY_E:action(game)
			KEY_SPACE:crossing.request(game)
			KEY_Y:crossing.invite(game)
			KEY_F:toggle_flight(game)
			KEY_B:
				if inside():game.keep.grasp.gust(game)
			KEY_V:
				if inside() and not game.xr_active():
					game.player.set_view(not game.player.third_person)
					game.player.first_hand.hide()
		return true
	if not aboard():return false
	if inside() and not game.xr_active() and not crossing.hero.busy() and not crossing.hero.landed:
		var curtain=space.linen.curtains
		if event is InputEventMouseButton and event.button_index==MOUSE_BUTTON_LEFT:
			if event.pressed:
				space.see(game)
				var panel:int=curtain.pick(space,local_player(game))
				if panel>=0:
					curtain.start_drag(panel)
					return true
			elif curtain.drag>=0:
				curtain.release(game)
				return true
		if event is InputEventMouseMotion and curtain.drag>=0:
			curtain.draw_by(event.relative.x*.0043)
			return true
	if event is InputEventMouseMotion and not game.xr_active():
		if event.relative.length_squared()>1.:
			quiet=true
			game.player.turn(event.relative)
	if event is InputEventMouseButton and event.pressed and not game.xr_active():
		if event.button_index==MOUSE_BUTTON_LEFT:action(game)
		if event.button_index==MOUSE_BUTTON_RIGHT:game.menu()
	return true

func walk_surface(p:Vector3) -> bool:
	if p.z< -5.19:
		return space.north.surface(p)
	if p.x< -8.684 and (p.z< -2.29 or p.z>.148 or p.x< -8.684-space.terrace.travel or not space.terrace.supported):return false
	if p.x>3.1 and p.z<2.64 and p.z> -2.24 and absf(p.y-(2.64-p.z)*3.45/4.88)<.24:return true
	return absf(p.y)<.12 or absf(p.y-3.45)<.12

func title(p:Vector3) -> String:
	if not inside():return "升降台"
	if space.north.on_deck(p) and p.y>2.96:return "楼梯口观景台"
	if p.x>3.1 and p.z> -2.22 and p.z<2.67 and p.y<3.39:return "楼梯转角"
	if p.y<.44:
		if p.x< -1.5 and p.z<-.704:return "窗边早餐"
		if p.x< -1.32 and p.z>1.35:return "舵台与门厅"
		if p.x>1.3 and p.z>1.35:return "楼梯转角"
		return "炉火起居室" if p.z<1.39 else "升降台"
	var upper:=Rooms.ATTIC.affine_inverse()*p
	if upper.z>4.36:return "篷下阳台"
	if upper.x>-.07:return "哈尔的卧室" if upper.z<.44 else "苏菲的房间"
	if upper.x< -1.95 and upper.z>1.16:return "魔法浴室"
	return "二楼走廊"

func guide(game) -> String:
	var w=game.keep
	var use:="捏合" if game.xr_active() else "E"
	match stage:
		State.BOARD:return "登上升降台"
		State.CREW:return "等候旅人回舱"
		State.UPWARD:return "升降台上行" if amount>0. else "舱门开启"
		State.DOWNWARD,State.EXIT,State.STEP_IN:return "返回原野"
		State.RETRACT:return "正在收梯"
		State.INSIDE:
			var p:=local_player(game)
			if crossing.hero.busy():return "越过栏杆" if crossing.hero.last_kind!="Window" else "翻窗"
			var vault:=crossing.candidate(game,false)
			if not vault.is_empty():
				var label:="翻窗" if vault.kind=="Window" else "翻越"
				return ("握把  " if game.xr_active() else "空格  ")+label+"    "+use+"  互动"
			var near:=space.prompt(p)
			if near=="和卡西法打招呼" and not game.xr_active():return "E  喂蛋壳    按住 H  伸手"
			if not near.is_empty() and near!="舵轮":return use+"   "+near
			if p.y<1. and absf(p.x)<.93 and p.z>1.33 and (w.stage==Flight.Stage.GROUND or _station(w)):
				return use+"   下梯回到原野" if seconds>4. else "直行进屋 · 右侧上楼"
			if landing_requested:return "正在寻找可降落的草地"
			var hint:="F"
			if game.xr_active():hint="主手确认" if game.xr.platform.controller_aim() else "捏合"
			if near=="舵轮":hint=use+"  舵轮"
			if w.stage==Flight.Stage.GROUND or _station(w):return hint+"   升空环游"
			if w.stage==Flight.Stage.FLY:return hint+"   寻找落点"
			return w.LABELS[w.stage]
	return ground_prompt(game)
