extends Node3D
## HowlsCastle walker, in the meadow's native coordinate system (+X forward).
const Terrain=preload("res://scripts/world/landscape.gd")
const Flight=preload("res://scripts/world/howl/flight.gd")
const Rig=preload("res://scripts/world/howl/rig.gd")
const Grasp=preload("res://scripts/world/howl/grasp.gd")
const Holds=Grasp.Holds
const STRIDE=3.25
const TURN=.87*STRIDE/5.9
const UP=Vector3.UP
const LABELS=["行走","展翼","起飞","飞行","减速","降落","收翼"]
var grasp:=Grasp.new()
var flight:=Flight.new()
var spell:=preload("res://scripts/world/howl/star_call.gd").new()
var cabin:=preload("res://scripts/world/howl/cabin.gd").new()
var hull:=Rig.new()
var lens:=Camera3D.new()
var effects:=preload("res://scripts/world/howl/atmosphere.gd").new()
var feet:Array[Dictionary]=[]
var obstacles:Array[Vector2]=[]
var canopy:Array[Vector3]=[]
var buildings:Dictionary={}
var clock:=0.
var origin:=Vector3(-9.,0.,11.6)
var yaw:=-.42
var speed:=0.
var turn:=0.
var phase:=.97
var lift:=0.
var cruise:=1.
var pilot:=false
var observing:=false
var keys:Dictionary={}
var field_take:=preload("res://scripts/world/howl/field_take.gd").new()
var orbit:=0.
var tilt:=.06
var distance:=36.5
var focus:=8.7
var follow:=false
var hand_down:=false
var floor_cut:=Vector4.ZERO
var grass:Array[ShaderMaterial]=[]
var see_claw:=true
var framing:=0.
var cut_eye:=Vector3.ZERO
var cut_aim:=Vector3.ZERO
var blocked_step:=false
var last_warning:=-5.
var contacts:=0
var landing_contacts:=0
var stage:int:
	get:return flight.stage

func _exit_tree():
	field_take.stop(self)
	cabin.space.finish_loading()
	hull.finish_loading()

func setup(game):
	name="HowlsCastle"
	add_child(hull)
	add_child(lens)
	add_child(effects)
	hull.build()
	spell.setup(self)
	effects.build(hull,game.sound.field.bus)
	lens.fov=40.
	lens.far=260.
	for i in 4:
		feet.append({"offset":(.75 if i<2 else 0.)+(.5 if i%2==0 else 0.),"home":hull.joints[i].ankle,
			"extension":12.*smoothstep(0.,3.,Rig.Talons.DELAYS[i]),"at":Vector3.ZERO,"yaw":yaw,"start":Vector3.ZERO,"goal":Vector3.ZERO,
			"start_yaw":yaw,"goal_yaw":yaw,"swing":false})
	origin.y=Terrain.height_at(origin.x,origin.z)
	plant()
	for body in game.land.find_children("*","StaticBody3D",true,false):
		if body.get_child_count() and body.get_child(0) is CollisionShape3D and body.get_child(0).shape is CylinderShape3D:
			obstacles.append(Vector2(body.position.x,body.position.z))
			canopy.append(body.position+UP*body.get_child(0).shape.height*.56)
	for i in game.ruins.homes.size():
		var group:String=game.ruins.groups[i]
		var p:Vector3=game.ruins.homes[i].origin
		var size:Vector3=game.ruins.dimensions[i]
		var r:=Rect2(p.x-size.x*.5,p.z-size.z*.5,size.x,size.z)
		buildings[group]=r if not buildings.has(group) else buildings[group].merge(r)
	add_child(field_take)
	field_take.plant(game,self)
	grasp.setup(self)
	cabin.seam.mount(game)
	for mat in game.land.animated:
		if mat.shader==preload("res://shaders/grass.gdshader"):grass.append(mat)
	pose(game,0.)

func open_ground(p:Vector3) -> bool:
	if maxf(absf(p.x),absf(p.z))>46. or Terrain.shore(p.x,p.z)<5.15:return false
	var pt:=Vector2(p.x,p.z)
	for rect:Rect2 in buildings.values():
		if rect.grow(4.6).has_point(pt):return false
	for tree in obstacles:
		if pt.distance_squared_to(tree)<24.:return false
	var height:=Terrain.height_at(p.x,p.z)
	for j in 8:
		var q:=p+Basis(UP,j*PI/4.)*Vector3.BACK*4.26
		if Terrain.shore(q.x,q.z)<.45 or absf(Terrain.height_at(q.x,q.z)-height)>2.26:return false
	return true

func nearby(game) -> bool:
	if engaged() or cabin.active() or game.place!="meadow" or game.link.active or game.trial.active() or game.dance.playing() or game.held or game.cleave_mode or game.time_stopped or game.rite.running():return false
	var d:Vector3=game.player.position-origin
	return d.x*d.x+d.z*d.z<225. and (stage==Flight.Stage.GROUND or grasp.allows_helm()) and d.normalized().dot(game.player.facing())<-.48 and not game.near_crystal()

func engaged() -> bool:return pilot or observing

func engage(game,drive:bool):
	game.cancel_cast()
	game.flight.let_go()
	game.player.velocity=Vector3.ZERO
	game.player.jump_requested=false
	game.player.dash=0.
	keys.clear()
	pilot=drive
	observing=not drive
	cruise=0.
	hand_down=false
	framing=0.
	see_claw=true
	if not game.xr_active():
		var delta:Vector3=game.player.position-origin
		orbit=atan2(delta.x,delta.z)
		tilt=.035
		distance=36.5
		focus=8.4
		follow=false
		camera_pose()
		lens.current=true
	game.status_time=0.

func release(game):
	field_take.stop(self)
	if spell.cast>=0. and spell.cast<.4:spell.cancel()
	if not engaged():return
	if grasp.state in [Grasp.Step.WAIT,Grasp.Step.APPROACH]:grasp.abort()
	keys.clear()
	hand_down=false
	if not game.xr_active():
		game.player.camera.current=true
		game.player.update_camera(0.)
	cruise=1.
	pilot=false
	observing=false

func camera_pose(dt:=0.):
	var target:=Vector3(origin.x,hull.position.y-9.88+focus,origin.z)
	var eye:=target+Vector3(sin(orbit)*cos(tilt),sin(tilt),cos(orbit)*cos(tilt))*distance
	# Raise the sight line continuously as the orbit crosses a crown or ridge.
	var ray:=eye-target
	var planar:=Vector2(ray.x,ray.z)
	var floor_y:=eye.y
	for j in range(4,13):
		var t:=j/12.
		var point:=target+ray*t
		var ground:=Terrain.height_at(point.x,point.z)
		for summit:Vector4 in Terrain.Highlands.RIDGES:
			ground+=5.*(1.-smoothstep(3.,8.,Vector2(summit.x-point.x,summit.y-point.z).length()))
		floor_y=maxf(floor_y,target.y+(ground+1.45-target.y)/t)
	for tree in canopy:
		var diff:=Vector2(tree.x-origin.x,tree.z-origin.z)
		var t:=clampf(planar.dot(diff)/maxf(.01,planar.length_squared()),.25,1.)
		var radius:=diff.distance_to(planar*t)
		if radius<5.:
			var top:=tree.y+3.6-7.*smoothstep(1.,5.,radius)
			floor_y=maxf(floor_y,target.y+(top-target.y)/t)
	eye.y=floor_y
	# A user turn always overrides the desktop close-up. XR never uses this lens.
	var frame_target:=false
	if see_claw and grasp.active() and grasp.state!=Grasp.Step.CLEAR:
		frame_target=grasp.state!=Grasp.Step.APPROACH or grasp.duration>0. and grasp.time>grasp.duration-.58
		if frame_target:
			var pole:=grasp.stock.at(grasp.index)
			var side:float=-1. if grasp.index in [Holds.BRANCH,Holds.BOUGH] else 1.
			var close_eye:=pole.origin+Vector3(4.53,1.43,side*5.36)
			var close_aim:=pole.origin+UP*.68
			if grasp.state==Grasp.Step.CARRY and flight.height>.2:
				var flight_view:=smoothstep(.2,4.,flight.height)
				close_eye=close_eye.lerp(eye,flight_view)
				close_aim=close_aim.lerp(target,flight_view)
			if grasp.state==Grasp.Step.TIED:
				var board:=smoothstep(1.0,3.4,grasp.time)
				var arriving:=smoothstep(1.,grasp.lift.TRAVEL,grasp.lift.progress)
				var bottom:=grasp.lift.landing
				var deck_view:=bottom+(Vector3(8.6,2.46,-3.7) if side>0 else Vector3(3.5,2.16,-5.15))
				close_eye=close_eye.lerp(deck_view,board)
				close_aim=close_aim.lerp(bottom+UP*lerpf(4.23,1.74,arriving)+grasp.lift.axes.x*smoothstep(3.6,6.7,grasp.lift.progress)*1.67,board)
			if framing<=0.:
				cut_eye=close_eye
				cut_aim=close_aim
			else:
				cut_eye=cut_eye.lerp(close_eye,1.-exp(-dt*10.))
				cut_aim=cut_aim.lerp(close_aim,1.-exp(-dt*10.))
	framing=move_toward(framing,float(frame_target),dt*1.78)
	if framing>0.:
		var blend:=smoothstep(0.,1.,framing)
		eye=eye.lerp(cut_eye,blend)
		target=target.lerp(cut_aim,blend)
		eye.y=maxf(eye.y,Terrain.height_at(eye.x,eye.z)+1.21)
	lens.position=eye
	lens.look_at(target,UP)

func input(game,event:InputEvent) -> bool:
	if cabin.input(game,event):return true
	if not engaged():
		if not game.xr_active() and event is InputEventKey and event.pressed and not event.echo and KEY_C in [event.keycode,event.physical_keycode] and nearby(game):
			engage(game,false)
			return true
		return false
	if event is InputEventMouseMotion:
		if event.relative.length()>1.:
			field_take.stop(self)
			see_claw=false
		follow=false
		orbit-=event.relative.x*.004
		tilt=clampf(tilt+event.relative.y*.003,-.5,1.36)
	elif event is InputEventMouseButton and event.pressed:
		field_take.stop(self)
		if event.button_index==MOUSE_BUTTON_LEFT and pilot:spell.request(game)
		elif event.button_index==MOUSE_BUTTON_RIGHT:spell.salute(game)
		elif event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			see_claw=false
			distance=clampf(distance*(.9 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1./.9),7.3,39.)
	elif event is InputEventKey and not event.echo:
		var key:int=event.physical_keycode if event.physical_keycode else event.keycode
		if not event.pressed:
			keys.erase(key)
			return true
		keys[key]=true
		if key!=KEY_I and key not in [KEY_W,KEY_A,KEY_S,KEY_D,KEY_Q,KEY_Z,KEY_B,KEY_SHIFT,KEY_SPACE]:field_take.stop(self)
		match key:
			KEY_I:
				if not game.xr_active():
					if field_take.active:field_take.stop(self)
					else:field_take.begin(self)
			KEY_ESCAPE,KEY_C:release(game)
			KEY_P:game.menu()
			KEY_M:game.sound.muted=not game.sound.muted
			KEY_R:game.ask_reset()
			KEY_E:
				if observing:
					pilot=true
					observing=false
					keys.clear()
				else:release(game)
			KEY_G,KEY_J,KEY_F,KEY_T:
				if pilot:grasp.request(game,{KEY_G:Holds.BRANCH,KEY_J:Holds.PIPE,KEY_F:Holds.BOUGH,KEY_T:Holds.RAIL}[key])
			KEY_N:spell.salute(game)
			KEY_K:spell.request(game)
			KEY_B:
				if pilot:grasp.gust(game)
			KEY_SPACE:
				if pilot:toggle(game)
			KEY_X:see_claw=not see_claw
			KEY_V:
				see_claw=false
				follow=not follow
	return true

func controls(game) -> Vector2:
	if not pilot:return Vector2.ZERO
	if game.xr_active():
		var xr=game.xr
		if xr.platform.controller_aim():
			if not xr.support_hand.get_has_tracking_data():return Vector2.ZERO
			var axes:Vector2=xr.support_hand.get_vector2(&"primary")
			return axes.limit_length() if axes.length()>.18 else Vector2.ZERO
		if hand_down:
			var hand:Variant=xr.hands.hand_point(xr.action_hand)
			if hand==null:
				hand_down=false
				return Vector2.ZERO
			var arm:Vector3=xr.head.to_local(hand)
			return Vector2(clampf(arm.x*3.,-1.,1.),clampf((-arm.z-.17)*3.5,0.,1.))
		return Vector2.ZERO
	return Vector2(float(keys.has(KEY_D))-float(keys.has(KEY_A)),float(keys.has(KEY_W))-float(keys.has(KEY_S)))

func ground(p:Vector3) -> Vector3:
	p.y=Terrain.height_at(p.x,p.z)
	return p

func plant():
	for foot in feet:
		foot.yaw=yaw
		foot.at=ground(origin+Basis(UP,yaw)*foot.home)

func touchdown(game,p:Vector3):
	contacts+=1
	effects.land(game,p)

func toggle(game):
	if grasp.block_flight():
		game.note("请先松开支点并收回升降台")
		return
	if stage==Flight.Stage.FLY:
		var coast:=Basis(UP,yaw).x*flight.velocity*.25
		if not open_ground(origin+coast):
			game.note("请在空旷平缓的草地上降落")
			return
	if stage==Flight.Stage.GROUND:game.sound.field.hit(&"lift",hull.position,-7.,.75,14.)
	flight.toggle()

func advance(game,dt:float):
	if game.sound.muted:effects.silence()
	clock+=dt
	var axes:=controls(game)
	var steer:=-axes.x
	var drive:=axes.y
	var boost:=keys.has(KEY_SHIFT)
	var vertical:=float(keys.has(KEY_Q))-float(keys.has(KEY_Z))
	var f:=flight
	if grasp.block_movement():
		drive=grasp.approach_speed(self)
		steer=0.
		vertical=0.
	elif cabin.active():
		var guidance:=cabin.drive(self)
		steer=guidance.x
		drive=guidance.y
		vertical=guidance.z
	elif not engaged():
		if stage==Flight.Stage.GROUND:
			var ahead:=origin+Basis(UP,yaw).x*cruise*1.1
			if not open_ground(ahead):cruise=-cruise
			drive=cruise
			var delta:Vector3=game.player.position-origin
			delta.y=0.
			# Stop outside the forward toe sweep and leave room for a viewer
			# at the spawn to see the hull before choosing the orbit camera.
			if delta.length()<9.05 and delta.dot(Basis(UP,yaw).x)*drive>0.:drive=0.
		elif stage==Flight.Stage.FLY and open_ground(origin+Basis(UP,yaw).x*f.velocity*.25):
			f.toggle()
		elif stage==Flight.Stage.FLY:
			# An abandoned helm over water first returns to the open meadow.
			var target:=Vector3(-4,0,14)-origin
			var diff:=angle_difference(yaw,atan2(-target.z,target.x))
			steer=clampf(2.*diff,-1.,1.)
			drive=maxf(0.,cos(diff))*.65
	var planted:=true
	for foot in feet:
		if foot.swing:planted=false
	var prior:=f.height
	var beat:=f.beat
	f.step(dt,drive,turn,vertical,boost,planted)
	if floori(f.beat/TAU)>floori(beat/TAU):game.sound.field.hit(&"sweep",hull.position,-7.,.57,18.)
	if f.airborne():
		speed=0.
		lift=0.
		phase=minf(floorf(phase)+.9999,phase+dt*.5)
		turn=lerpf(turn,steer if stage==Flight.Stage.FLY else 0.,1.-exp(-4.*dt))
		yaw+=dt*turn*.88
		origin+=Basis(UP,yaw).x*f.velocity*dt
		origin.x=clampf(origin.x,-45.,45.)
		origin.z=clampf(origin.z,-45.,45.)
		origin=ground(origin)
		if f.clearance()>=1.:plant()
		for i in 4:
			var foot:=feet[i]
			if not grasp.uses(i) and prior>foot.extension and f.height<=foot.extension:
				landing_contacts+=1
				touchdown(game,foot.at)
	else:
		walk(game,dt,drive,steer,boost)
	grasp.move(game,dt)
	if observing:
		focus=clampf(focus+dt*4.*(float(keys.has(KEY_W))-float(keys.has(KEY_S))),.62,18.)
		distance=clampf(distance+dt*6.*(float(keys.has(KEY_D))-float(keys.has(KEY_A))),8.,48.)
	pose(game,dt)
	grasp.post_pose(game,dt)
	spell.step(game,dt)
	cabin.advance(game,dt)

func walk(game,dt:float,drive:float,steer:float,boost:bool):
	var u:=dt*5.9/(STRIDE*(2.15 if boost else 3.15))
	var active:=stage==Flight.Stage.GROUND
	speed=lerpf(speed,drive*(1.-.16*turn*turn) if active else 0.,1.-exp(-4.*dt))
	turn=lerpf(turn,steer if active else 0.,1.-exp(-5.*dt))
	yaw+=u*turn*TURN
	var next:=origin+Basis(UP,yaw).x*u*STRIDE*speed
	blocked_step=not open_ground(next)
	if not blocked_step:origin=ground(next)
	else:
		speed=0.
		if pilot and clock-last_warning>3.:
			game.note("前方不宜落脚 · 转向或起飞")
			last_warning=clock
	phase+=u
	lift*=exp(-dt*7.)
	for i in 4:
		var foot:=feet[i]
		if grasp.uses(i) and not foot.swing:continue
		var p:=fposmod(phase+foot.offset,1.)
		if not foot.swing and p<u and (absf(speed)>.02 or absf(turn)>.03):
			foot.swing=true
			foot.start=foot.at
			foot.start_yaw=foot.yaw
		if not foot.swing:continue
		if p<.29:
			var lead:=.7-p
			var curve:=turn*TURN*lead
			var a:=yaw+curve
			foot.goal_yaw=a
			foot.goal=ground(origin+Basis(UP,a)*foot.home+Basis(UP,a-curve*.5).x*STRIDE*lead*speed)
		var t:=minf(1.,p/.4)
		var progress:=smoothstep(0.,1.,t)
		foot.yaw=lerpf(foot.start_yaw,foot.goal_yaw,progress)
		foot.at=foot.start.lerp(foot.goal,progress)+UP*.65*pow(maxf(0.,sin(t*PI)),1.35)
		if t>=1.:
			foot.swing=false
			lift=.065
			touchdown(game,foot.at)

func pose(game,dt:float):
	var pad:=grasp.lift
	var where:=pad.landing
	var cutoff:=Vector4(where.x,where.z,0.,smoothstep(pad.TRAVEL-.85,pad.TRAVEL,pad.progress)) if pad.visible else Vector4.ZERO
	if cutoff!=floor_cut:
		floor_cut=cutoff
		for mat in grass:mat.set_shader_parameter("lift_floor",cutoff)
	hull.animate(self,dt)
	if engaged() and not game.xr_active():
		if follow:
			orbit=lerp_angle(orbit,yaw-PI*.5,1.-exp(-dt*3.))
			tilt=lerpf(tilt,.24,1.-exp(-dt*3.))
		camera_pose(dt)
	field_take.update_field(game,self,dt)
	hull.detail(dt,get_viewport().get_camera_3d(),not game.xr_active() and not OS.has_feature("mobile"),game.flight.evening,game.rite.rain)
	effects.update(self,dt,game.flight.evening)

const STATE=["blocked_step","clock","origin","yaw","speed","turn","phase","lift","cruise"]
const FLIGHT=["stage","time","height","velocity","climb","bank","pitch","beat","spread","power","compression","approach","duration"]
func capture() -> Dictionary:
	var frame:={"star":spell.capture(),"grasp":grasp.capture(),"feet":feet.duplicate(true),"flight":{},"dust":effects.dust.duplicate(true),"steam":effects.ages.duplicate()}
	for key in STATE:frame[key]=get(key)
	for key in FLIGHT:frame.flight[key]=flight.get(key)
	return frame

func restore(game,frame:Dictionary):
	field_take.stop(self)
	if frame.is_empty():return
	if cabin.active():cabin.before_transfer(game)
	for key in STATE:set(key,frame[key])
	for key in FLIGHT:flight.set(key,frame.flight[key])
	feet.assign(frame.feet.duplicate(true))
	effects.dust.assign(frame.dust.duplicate(true))
	effects.ages=frame.steam.duplicate()
	grasp.restore(frame.grasp,hull)
	spell.restore(frame.get("star",[]))
	if not engaged() and cruise==0.:cruise=1.
	pose(game,0.)
