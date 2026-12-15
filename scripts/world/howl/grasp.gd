extends RefCounted
## A clamp is always solved in the target's frame. The load test decides
## which end can move: the held body, or the hull around a fixed foothold.
const Holds=preload("res://scripts/world/howl/holds.gd")
const Landing=preload("res://scripts/world/howl/landing.gd")
const Flight=preload("res://scripts/world/howl/flight.gd")
const Terrain=preload("res://scripts/world/landscape.gd")
const UP=Vector3.UP
const CAPACITY=170.
const REACH=4.04
enum Step {FREE, WAIT, APPROACH, REACHING, GRIPPING, CARRY, TIED, RETURN, OPENING, UNFOLD, CLEAR}
var state:=Step.FREE
var stock:=Holds.new()
var lift:=Landing.new()
var index:=-1
var foot:=-1
var stops:=PackedVector2Array()
var flex:=0.
var time:=0.
var anchor:=Transform3D.IDENTITY
var socket:=Transform3D.IDENTITY
var grasp_pose:=Transform3D.IDENTITY
var held_start:=Transform3D.IDENTITY
var hand_pose:=Transform3D.IDENTITY
var aligning:=false
var velocity:=Vector3.ZERO
var spin:=Vector3.ZERO
var moor_at:=Vector3.ZERO
var entry:=Vector3.ZERO
var entry_yaw:=0.
var duration:=0.
var offset:=Vector3.ZERO
var sway:=Vector3.ZERO
var blast:=0.
var pressure:=Vector3.ZERO
var rest:=0.
var return_to_rack:=false
var call_back:=false
var clamped:=false

func setup(parent):
	parent.add_child(stock)
	parent.add_child(lift)
	stock.build()

func enter(s:Step):
	state=s
	time=0.

func active() -> bool:return state!=Step.FREE
func uses(i:int) -> bool:return i==foot and state in [Step.REACHING,Step.GRIPPING,Step.CARRY,Step.TIED,Step.RETURN,Step.OPENING,Step.UNFOLD]
func free_open() -> bool:return state in [Step.REACHING,Step.UNFOLD]
func recovery() -> float:
	if state==Step.REACHING:return 1.-smoothstep(0.,.54,time)
	return smoothstep(.27,.93,time)

func hand(natural:Transform3D) -> Transform3D:
	if state==Step.UNFOLD:
		var t:=smoothstep(0.,1.,time)
		return translated_arc(held_start,natural,t,.54)
	return hand_pose

func translated_arc(a:Transform3D,b:Transform3D,u:float,arch:float) -> Transform3D:
	var m:=a.interpolate_with(b,u)
	m.origin.y+=sin(PI*u)*arch
	return m

func fixed() -> bool:return index>=0 and stock.fixed(index)
func block_movement() -> bool:return active() and state!=Step.CARRY
func block_flight() -> bool:return active() and (state!=Step.CARRY or time<1.)
func allows_helm() -> bool:return state==Step.TIED or state==Step.CARRY

func message() -> String:
	if state==Step.TIED:
		if lift.recall:return "召回旅人 · 等待升降台回舱"
		if lift.waiting or rest<.55:return "锁爪抗风 · 等待机身稳定"
		if lift.occupied():return "临时站 · 旅人已下地"
		return "临时站 · 升降台下放"
	if state==Step.CARRY:return "携带"+Holds.TITLES[index]
	if state==Step.WAIT:return "移步对准" if aligning else "等待四足站稳"
	if state==Step.APPROACH:return "靠近"+Holds.TITLES[index]
	if state==Step.REACHING:return "探爪"
	if state==Step.GRIPPING:return "对握试力"
	if state==Step.CLEAR:return "脱离支点"
	return "松爪" if active() else ""

func request(game,i:int):
	var w=game.keep
	if active():
		if state==Step.TIED:
			lift.recall=true
			call_back=true
		elif state==Step.CARRY:
			start_release(w)
		elif state in [Step.WAIT,Step.APPROACH]:
			abort()
		else:game.note("等待爪子完成当前动作")
		return
	if w.stage not in [Flight.Stage.GROUND,Flight.Stage.FLY]:
		game.note("待起降完成再抓取")
		return
	var point:=stock.at(i).origin
	var distance:=Vector2(w.origin.x-point.x,w.origin.z-point.z).length()
	var limit:=23. if stock.fixed(i) else 10.
	if distance>limit or not stock.fixed(i) and w.stage!=Flight.Stage.GROUND:
		game.note("先靠近"+Holds.TITLES[i]+("，落地后抓取" if not stock.fixed(i) else ""))
		return
	w.keys.clear()
	w.hand_down=false
	w.follow=false
	w.see_claw=true
	index=i
	foot=[2,1,0,1][i]
	anchor=stock.at(i)
	var radius:=stock.radius(i)
	socket=w.hull.talons.socket(foot,radius)
	# A cylinder has no forward end. Use the smaller ankle turn.
	var grip_yaw:=Holds.INITIAL if fixed() else float(w.yaw)
	if (anchor.basis*socket.basis.inverse()).x.dot(Basis(UP,grip_yaw).x)<0.:
		socket.basis=socket.basis*Basis(UP,PI)
	grasp_pose=anchor*socket.affine_inverse()
	stops=w.hull.talons.limits(foot,radius)
	call_back=false
	flex=0.
	rest=0.
	velocity=Vector3.ZERO
	spin=Vector3.ZERO
	if fixed():
		var pad:Vector3=w.feet[foot].home
		moor_at=anchor.origin-Basis(UP,Holds.INITIAL)*Vector3(pad.x,0,pad.z)
		moor_at.y=anchor.origin.y+.41
		if w.stage==Flight.Stage.GROUND:w.toggle(game)
		enter(Step.APPROACH)
		duration=0.
	else:
		var stop_point:Vector3=w.hull.to_global(w.hull.joints[foot].hip)+Basis(UP,w.yaw).x*w.speed*.45
		aligning=stop_point.distance_to(grasp_pose.origin)>REACH-.025
		enter(Step.WAIT)

func approach_speed(w) -> float:
	# Correct longitudinal reach with actual short steps. Do not scale a limb
	# to span a remote load, or move the object into the open hand.
	if state!=Step.WAIT or not aligning:return 0.
	var hip:Vector3=w.hull.to_global(w.hull.joints[foot].hip)
	var gap:=grasp_pose.origin-hip
	var projection:=gap.dot(Basis(UP,w.yaw).x)
	var brake:Vector3=gap-Basis(UP,w.yaw).x*w.speed*.45
	if brake.length()<REACH-.24 or absf(projection)<.28 or time>3.5 or w.blocked_step:
		aligning=false
		return 0.
	return clampf(projection*1.1,-.85,.85)

func abort():
	state=Step.FREE
	foot=-1
	index=-1
	clamped=false
	flex=0.
	time=0.
	rest=0.
	stops=PackedVector2Array()
	offset=Vector3.ZERO
	sway=Vector3.ZERO
	lift.hide_car()

func start_release(w):
	held_start=hand_pose
	return_to_rack=not fixed() and w.stage==Flight.Stage.GROUND and hand_pose.origin.distance_to(grasp_pose.origin)<3.15 and anchor.origin.distance_to(stock.berths[index].origin)<.02
	if return_to_rack:enter(Step.RETURN)
	else:enter(Step.OPENING)

func start_reach(game):
	var w=game.keep
	var bone:=foot*3+3
	var hip:Vector3=w.hull.to_global(w.hull.joints[foot].hip)
	if not fixed() and hip.distance_to(grasp_pose.origin)>REACH and time<3.45 and not w.blocked_step:
		var gap:=grasp_pose.origin-hip
		if absf(gap.dot(Basis(UP,w.yaw).x))>.3:
			aligning=true
			return
	if hip.distance_to(grasp_pose.origin)>REACH or anchor.origin.distance_to(stock.at(index).origin)>.075:
		game.note("目标已移开 · 靠近并对准爪子")
		abort()
		return
	held_start=w.hull.global_transform*w.hull.legs.get_bone_global_pose(bone)
	hand_pose=held_start
	enter(Step.REACHING)

func lock(game):
	var w=game.keep
	var grip:Transform3D=w.hull.global_transform*w.hull.legs.get_bone_global_pose(foot*3+3)*socket
	var target:=stock.at(index)
	var closed:bool=w.hull.talons.counterhold(foot,stock.radius(index),stops,flex)
	if not closed or grip.origin.distance_to(target.origin)>.035 or absf(grip.basis.z.dot(target.basis.z))<.998:
		game.note("趾爪没有扣住 · 已松开")
		held_start=hand_pose
		enter(Step.OPENING)
		return
	if not fixed() and stock.mass_of(index)>CAPACITY:
		game.note("负荷超限 · 松爪")
		held_start=hand_pose
		enter(Step.OPENING)
		return
	clamped=true
	game.sound.field.hit(&"joint",grip.origin,-5.,.74,10.)
	if fixed():
		if w.cabin.crossing.ashore:w.cabin.crossing.stop(game)
		lift.prepare(moor_at,Holds.INITIAL)
		rest=0.
		blast=3.2
		enter(Step.TIED)
	else:
		stock.take(index)
		held_start=hand_pose
		enter(Step.CARRY)

func gust(game):
	blast=3.2
	game.sound.field.hit(&"sweep",game.keep.hull.position,-5.,.39,20.)

func wind(game,dt:float):
	blast=maxf(0.,blast-dt)
	var t:float=game.land.weather_time
	var push:=smoothstep(0.,.52,3.2-blast)*smoothstep(0.,1.35,blast)
	var weather:=Vector3(.56,0,.34)*(.44+.28*sin(.91*t)+.11*cos(t*3.))
	if game.slot==game.Arts.TORNADO and game.held and is_instance_valid(game.field):
		var delta:Vector3=game.keep.hull.position-game.field.position
		delta.y=0.
		weather+=UP.cross(delta.normalized())*(1.-smoothstep(0.,15.,delta.length()))*9.*minf(1.,game.charge)
	# An onboard gust follows the slow turn of the weather front in
	# world coordinates. Each cabin opening reads this same wind vector.
	var front:=Vector3(.84,.0,.43)
	if game.keep.cabin.inside():
		var bearing:=.46+.037*t
		front=Vector3(cos(bearing),0.,sin(bearing))
	pressure=weather+front*push*(7.+1.2*sin(5.*t))
	# Before the clamp takes load the pilot counters the gust. After contact
	# tension in the leg opposes displacement of the hull from the fixed point.
	var tied:=fixed() and clamped
	var stiffness:=34. if tied else 5.6
	var damping:=6.2 if tied else 2.5
	sway+=(pressure-offset*stiffness-sway*damping)*dt
	offset+=sway*dt
	var radius:=.49 if tied else 2.35
	if offset.length()>radius:
		offset=offset.limit_length(radius)
		sway=sway.slide(offset.normalized())

func set_position(w,p:Vector3):
	w.origin=w.ground(p)
	w.flight.height=maxf(0.,p.y-w.origin.y)

func carried_pose(w) -> Transform3D:
	var hip:Vector3=w.hull.joints[foot].hip
	var arm:Vector3=w.feet[foot].home
	var rest_point:=Vector3(arm.x*.94,hip.y-.40-stock.mass_of(index)*.002,arm.z*1.20)
	return Transform3D(Basis(UP,w.yaw-Holds.INITIAL)*grasp_pose.basis,w.hull.to_global(rest_point))

func move(game,dt:float):
	var w=game.keep
	var f=w.flight
	time+=dt
	wind(game,dt)
	if not active() or state==Step.CARRY:
		if f.stage==Flight.Stage.FLY and (blast>0. or pressure.length()>1.):
			w.origin=w.ground((w.origin+pressure*dt*.46).clamp(Vector3.ONE*-45.,Vector3.ONE*45.))
		if not active():return
	if state==Step.WAIT:
		if not aligning and absf(w.speed)<.025 and absf(w.turn)<.025:
			for p in w.feet:
				if p.swing:return
			start_reach(game)
		return
	if state==Step.APPROACH:
		if f.stage!=Flight.Stage.FLY:return
		if duration==0.:
			entry=w.origin+UP*f.height
			entry_yaw=w.yaw
			duration=maxf(2.2,entry.distance_to(moor_at)/4.)
			time=0.
		var u:=smoothstep(0.,duration,time)
		w.yaw=lerp_angle(entry_yaw,Holds.INITIAL,u)
		set_position(w,entry.lerp(moor_at,u)+offset*u)
		f.velocity=0.
		f.climb=0.
		if time>=duration:start_reach(game)
		return
	if fixed():
		w.yaw=Holds.INITIAL
		var rise:=smoothstep(0.,1.7,time)*2.45 if state==Step.CLEAR else 0.
		set_position(w,moor_at+offset+UP*rise)
		f.velocity=0.
		f.climb=0.
		f.bank=-offset.x*.21
		f.pitch=offset.z*.21
		if state==Step.CLEAR and time>=1.7:
			abort()
			return
	match state:
		Step.REACHING:
			var u:=smoothstep(0.,1.08,time)
			hand_pose=translated_arc(held_start,grasp_pose,u,.69)
			if time>=1.08:enter(Step.GRIPPING)
		Step.GRIPPING:
			flex=smoothstep(0.,.66,time)
			hand_pose=grasp_pose
		Step.CARRY:
			hand_pose=translated_arc(held_start,carried_pose(w),smoothstep(0.,.94,time),.23)
		Step.TIED:
			hand_pose=grasp_pose
			var stable:=sway.length()<.20 and offset.length()<.36 and absf(f.bank)<.09
			rest=rest+dt if stable else 0.
			lift.advance(game,dt,rest>.55,pressure)
			if call_back and lift.stowed():start_release(w)
		Step.RETURN:
			hand_pose=translated_arc(held_start,grasp_pose,smoothstep(0.,.92,time),.27)
			if time>=.92:
				held_start=grasp_pose
				enter(Step.OPENING)
		Step.OPENING:
			flex=1.-smoothstep(0.,.56,time)
			if not fixed() and not return_to_rack and clamped:
				hand_pose=carried_pose(w)
			if clamped and flex<.45:
				if not fixed():stock.drop(index,velocity,spin,return_to_rack)
				clamped=false
				held_start=hand_pose
				game.sound.field.hit(&"joint",hand_pose.origin,-10.,1.23,9.)
			if time>=.56:
				flex=0.
				enter(Step.UNFOLD)
		Step.UNFOLD:
			if time>=1.:
				if fixed():enter(Step.CLEAR)
				else:abort()

func post_pose(game,dt:float):
	if state==Step.GRIPPING and flex>=1.:
		lock(game)
	if not clamped or fixed():return
	var body:=stock.targets[index] as RigidBody3D
	var pose:=hand_pose*socket
	if dt>0.:
		velocity=(pose.origin-body.global_position)/dt
		var q:Quaternion=(pose.basis*body.global_basis.inverse()).get_rotation_quaternion()
		spin=q.get_axis()*q.get_angle()/dt if q.get_angle()>.0001 else Vector3.ZERO
	body.global_transform=pose

const FIELDS=["aligning","state","index","foot","stops","flex","time","anchor","socket","grasp_pose","held_start","hand_pose","velocity","spin","moor_at","entry","entry_yaw","duration","offset","sway","blast","pressure","rest","return_to_rack","call_back","clamped"]
func capture() -> Dictionary:
	var out:={"stock":stock.capture(),"lift":lift.capture()}
	for field in FIELDS:out[field]=get(field)
	return out
func restore(data:Dictionary,hull):
	for field in FIELDS:set(field,data[field])
	stock.restore(data.stock)
	lift.restore(data.lift,hull,pressure)
