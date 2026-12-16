extends Node3D
## The bird and its seed belong only to the meadow. Tracking samples are live
## input and never go into the rewind buffer. A released flight does.
enum Phase { HOVER, PALM, FLIGHT, ROOST }
const HOME:=Vector3(10.2,1.2,3.05)
var bird:=Node3D.new()
var day_roost:Node3D
var arrival_roost:=HOME
var swift:=preload("res://scripts/world/swift.gd").new()
var in_hearth:=false
var ember:Node3D=preload("res://art/characters/ember_guest.glb").instantiate()
var flame:=ShaderMaterial.new()
var motes:=ShaderMaterial.new()
var mouth:MeshInstance3D
var eyes:Array[MeshInstance3D]=[]
var companion_name:="卡西法"
var fire_first:=true
var phase:=Phase.HOVER
var carrier:StringName
var follow_palm:=false
var lift_amount:=.0
var invited_from:=Vector3.ZERO
var ember_light:=OmniLight3D.new()
var anchor:=Vector3.ZERO
var perch:=Vector3.ZERO
var contact:=0.
var lost:=0.
var groomed:=false
var pet:=0.
var t:=0.
var from:=Vector3.ZERO
var to:=Vector3.ZERO
var elapsed:=0.
var duration:=1.
var flying:=1.
var evening:=0.
var gifted:=false
var estuary:=Vector3.ZERO
var returned:=false
var approach:=0.
var activated:=false
var beat:=0.
var opening:=0.
var cooldown:=0.

func _ready() -> void:
	add_child(bird)
	bird.add_child(swift)
	bird.add_child(ember)
	bird.add_child(ember_light)
	ember_light.visible=false
	ember_light.light_color=Color("#ffb769")
	ember_light.omni_range=.886
	ember_light.omni_attenuation=1.52
	ember_light.position=Vector3.UP*.041
	ember_light.shadow_enabled=false
	var features:=ShaderMaterial.new()
	features.shader=preload("res://shaders/guests.gdshader")
	preload("res://scripts/world/visitors.gd").paint(ember,features)
	flame.shader=preload("res://shaders/palm_ember.gdshader")
	motes.shader=flame.shader
	motes.set_shader_parameter("ash",true)
	ember.find_child("Cinders",true,false).material_override=motes
	ember.find_child("Flame",true,false).material_override=flame
	mouth=ember.find_child("Laugh",true,false)
	for side in ["BlinkL","BlinkR"]: eyes.append(ember.find_child(side,true,false))
	companion(true)
	bird.position=Vector3(.42,1.48,10.59)

func companion(fire:bool) -> void:
	fire_first=fire
	if not fire:ember_light.visible=false
	companion_name="卡西法" if fire else "灯翎"
	if is_instance_valid(day_roost):
		var branch:Node3D=day_roost if fire else bird
		if swift.get_parent()!=branch:
			swift.reparent(branch,false)
			swift.transform=Transform3D.IDENTITY
		swift.visible=true
	else:swift.visible=not fire
	ember.visible=fire or in_hearth

func visit_hearth(socket:Node3D):
	if in_hearth:return
	let_go()
	in_hearth=true
	ember.reparent(socket,false)
	ember.transform=Transform3D.IDENTITY
	ember.visible=true
	for m in ember.find_children("*","MeshInstance3D",true,false):m.layers=32

func leave_hearth():
	if not in_hearth:return
	in_hearth=false
	ember.reparent(bird,false)
	ember.transform=Transform3D.IDENTITY
	flame.set_shader_parameter("stove",0.)
	for m in ember.find_children("*","MeshInstance3D",true,false):m.layers=1
	companion(fire_first)
	pose()

func pose() -> void:
	if in_hearth:return
	if not fire_first:
		swift.pose(t,flying,pet)
		return
	if is_instance_valid(day_roost):swift.pose(t,.0,.0)
	flame.set_shader_parameter("tick",t)
	motes.set_shader_parameter("tick",t)
	ember.scale=Vector3.ONE*(.91+.026*sin(7.*t)+.095*pet)
	ember.rotation.z=.038*sin(t*4.)+.07*pet
	mouth.set_blend_shape_value(0,clampf(.37-pet*.31-.21*sin(6.*t)-.113*lift_amount,0.,.92))
	var blink:=1.-smoothstep(.016,.107,absf(fposmod(t,3.24)-.94))
	for eye in eyes:eye.set_blend_shape_value(0,maxf(blink,pet*.85))

func view(game) -> Transform3D:
	if game.xr_active(): return game.xr.head.global_transform
	return game.vista.global_transform if game.mode=="title" else game.player.eye.global_transform

# A press on the roost is itself the current selection. Keep the pinch lock
# for passive palm detection so picking up another object never summons the bird.
func free_hand(game,selecting_roost:=false) -> bool:
	return not in_hearth and game.place=="meadow" and not game.rite.running() and game.mode in ["play","title"] and not (game.held or game.cleave_mode or game.time_stopped or game.trial.active() or (game.xr_active() and (game.xr.travel or game.xr.blocked or (game.xr.pinching and not selecting_roost))))

func let_go() -> void:
	follow_palm=false
	lift_amount=.0
	ember_light.visible=false
	carrier=&""
	contact=0.
	lost=0.
	if phase==Phase.PALM: phase=Phase.HOVER
	beat=0.

func offer(game,hand:StringName,point:Vector3) -> void:
	if not free_hand(game) or phase==Phase.FLIGHT: return
	phase=Phase.PALM
	invited_from=bird.position
	anchor=point
	perch=point
	carrier=hand
	groomed=false
	contact=0.
	beat=0.
	lost=0.
	game.sound.cue(game.sound.CALL,point,true)
	if game.mode=="play" and game.xr_active():
		game.note("轻抚"+companion_name+"，再抬手送它去河面")

# Called once per tracked frame, with a null point on loss. A stable palm under
# the hovering bird attracts it. A poke or a wrist swipe alone cannot launch it.
func sample(game,dt:float,hand:StringName,point:Variant,other_tip:Variant) -> void:
	if carrier not in [&"",hand]: return
	if not free_hand(game):
		let_go()
		return
	if point==null or view(game).origin.distance_to(point)<.23:
		contact=0.
		lost+=dt
		if lost>.18: let_go()
		return
	lost=0.
	if phase==Phase.PALM:
		if perch.distance_to(point)>.26:
			let_go()
			return
		perch=point
		if other_tip!=null and other_tip.distance_to(bird.global_position+Vector3.UP*.082)<.065 and beat>.22:
			if not groomed: game.sound.cue(game.sound.ANSWER,bird.global_position,true)
			groomed=true
			pet=1.
		if beat>.26 and point.y-anchor.y>.115:
			if game.mode=="title": game.begin(true)
			else: send(game)
		return
	if phase==Phase.FLIGHT or cooldown>0.: return
	var delta:Vector3=bird.global_position-point
	if delta.y>-.045 and delta.y<.24 and Vector2(delta.x,delta.z).length()<.145:
		contact+=dt
		carrier=hand
		if contact>=.13: offer(game,hand,point)
	else:
		contact=0.
		carrier=&""

func invite(game,selecting_roost:=false) -> void:
	if phase==Phase.FLIGHT or not free_hand(game,selecting_roost): return
	let_go()
	phase=Phase.HOVER
	bird.position=view(game)*Vector3(-.23,-.13,-.65)
	game.note("掌心接住"+companion_name+"，望向河面抬手")

func call_bird(game) -> void:
	if not free_hand(game) or phase==Phase.FLIGHT: return
	var eye:=view(game)
	var palm:=eye*Vector3(-.19,-.21,-.56)
	if game.xr_active():
		var p:Variant=game.xr.hands.hand_point(game.xr.support_hand)
		if p!=null and eye.origin.distance_to(p)>.23: palm=p
	offer(game,&"call",palm)

func send(game,intro:=false) -> void:
	if phase==Phase.FLIGHT or game.place!="meadow": return
	if not intro and (phase!=Phase.PALM or not free_hand(game)): return
	approach=0.
	var released:bool=carrier==&"call" and not intro and game.player.third_person and not game.xr_active()
	var height:=lift_amount
	let_go()
	follow_palm=released
	lift_amount=height
	from=bird.position
	var aim:Vector3=game.player.target()
	if intro:
		aim=game.player.position+game.player.facing()*3.6+Vector3.LEFT*.62
		if from.distance_to(game.player.position)>3.:
			from=view(game)*Vector3(.21,-.14,-.73)
		activated=true
	if aim.distance_to(game.player.position)>24.:
		aim=game.player.position+game.player.position.direction_to(aim)*24.
	if is_instance_valid(day_roost) and game.land.FirstFloor.on_deck(game.player.position):
		var centre:Vector3=game.land.FirstFloor.deck_center(game.land.FirstFloor.deck(game.player.position))
		var travel:=Vector2(aim.x-centre.x,aim.z-centre.z).limit_length(game.land.FirstFloor.DECK_RADIUS-.63)
		aim=centre+Vector3(travel.x,0.,travel.y)
	to=Vector3(aim.x,maxf(game.land.WATER_Y,game.land.height_at(aim.x,aim.z)),aim.z)
	if game.land.river.lake and game.land.river.lake.contains(to):to.y=game.land.FirstFloor.WATER
	elapsed=0.
	duration=clampf(from.distance_to(to)/8.,1.1,3.2)
	phase=Phase.FLIGHT
	game.sound.cue(game.sound.ANSWER,from,true)

func awaken(game,point:Vector3) -> void:
	if gifted: return
	gifted=true
	estuary=point
	game.land.river.disturb(game.land,point,-1.8,.69)
	game.sound.cue(game.sound.SEED,point)
	game.note("河上亮起了第一颗星")
	for side in [-1.,1.]:
		for i in 9:
			var z:=point.z+(i-4)*.96
			var root:=Vector3(game.land.stream_x(z)+side*3.74,0,z)
			game.land.paint(root,1.28,game.land.BLOOM)

func land_seed(game) -> void:
	var river:bool=game.land.height_at(to.x,to.z)<game.land.WATER_Y
	if river:
		awaken(game,to)
	elif game.land.river.lake and game.land.river.lake.contains(to):
		game.land.river.disturb(game.land,to,-1.61,.83)
		game.sound.cue(game.sound.SEED,to)
	else:
		game.land.paint(to,1.9,game.land.BLOOM)
		game.fx.sorcery.sprout(to,game.Arts.GROWTH)
		game.sound.cue(game.sound.SEED,to)
	game.fx.burst(to+Vector3.UP*.14,Color("#ffd67e"),.33)
	phase=Phase.ROOST
	cooldown=.65
	elapsed=0.

func step(game,dt:float) -> void:
	t+=dt
	cooldown=maxf(0.,cooldown-dt)
	var eye:=view(game)
	var goal:=bird.position
	var meet:=false
	var look:=eye.origin
	var tilt:=0.
	pet=move_toward(pet,0.,dt*1.4)
	if activated: opening=minf(1.,opening+dt*.37)
	evening=move_toward(evening,float(gifted),dt*.18)
	if phase==Phase.PALM and not free_hand(game): let_go()
	match phase:
		Phase.PALM:
			beat+=dt
			if carrier==&"call":
				perch=eye*Vector3(-.19,-.21,-.56)
				if game.xr_active():
					var p:Variant=game.xr.hands.hand_point(game.xr.support_hand)
					if p!=null and eye.origin.distance_to(p)>.23: perch=p
				elif game.mode=="play" and game.player.third_person:
					meet=true
					lift_amount=smoothstep(.0,.62,beat)
					var center:Vector3=game.player.avatar.rig.welcome(lift_amount,.0)
					perch=perch.lerp(center,smoothstep(.11,.61,beat))
			goal=perch+Vector3.UP*(.062+.003*sin(6.*t))
		Phase.HOVER:
			var hover:=Vector3(.14+.055*sin(t*1.34),-.115+.047*sin(t*2.9),-.62)
			if game.mode=="play": hover=Vector3(-.23,-.13,-.59)
			goal=eye*hover
			if t<.04: bird.position=goal
			tilt=.13*sin(t*1.85)
		Phase.FLIGHT:
			elapsed+=dt
			if follow_palm:
				if elapsed>.625 or not game.player.third_person or game.xr_active() or not free_hand(game):
					follow_palm=false
					lift_amount=0.
				else:
					var tail:=1.-smoothstep(.115,.625,elapsed)
					game.player.avatar.rig.welcome(lift_amount*tail,sin(PI*smoothstep(.0,.326,elapsed)))
			var u:=minf(elapsed/duration,1.)
			var bow:=(to-from).cross(Vector3.UP).normalized()*.4
			goal=from.lerp(to,u)+Vector3.UP*(.14*u+.78*sin(PI*u))+bow*sin(TAU*u)
			look=goal+(to-from).normalized()
			tilt=.42*sin(TAU*u)
			if u>=1.: land_seed(game)
		Phase.ROOST:
			elapsed+=dt
			var u:=smoothstep(.1,3.8,elapsed)
			var rest:=HOME
			var local:bool=is_instance_valid(day_roost) and not game.land.FirstFloor.FIELD.has_point(Vector2(to.x,to.z))
			if local:
				# A companion released on the far side of the floor should never fly
				# kilometres back to the stream during its four-second settling arc.
				rest=arrival_roost if to.distance_to(arrival_roost)<14. else to+Vector3.UP*1.173
			if gifted and not local:
				var side:=signf(game.player.position.x-game.land.stream_x(estuary.z))
				rest=Vector3(game.land.stream_x(estuary.z)+side*3.19,1.04,estuary.z)
			var close:bool=gifted and not local and game.trial.phase=="lost" and game.player.position.distance_to(rest)<3.3
			approach=move_toward(approach,1. if close else 0.,dt*.89)
			if close and not returned and approach>.71:
				returned=true
				game.sound.cue(game.sound.ANSWER,bird.position,true)
			var orbit:=rest+Vector3(.39*sin(t),.12*sin(t*2.),.19*cos(t))
			orbit=orbit.lerp(eye*Vector3(-.23,-.13,-.59),smoothstep(0.,1.,approach))
			goal=(to+Vector3.UP*(.16+.34*minf(elapsed,1.))).lerp(orbit,u)+Vector3.UP*1.38*sin(u*PI)
			if u<.95: look=orbit
	if phase==Phase.FLIGHT:
		bird.position=goal
	elif meet:
		# Arc over the knuckles before descending. A positional lag here
		# allowed the rising hand to pass straight through the companion.
		var u:=smoothstep(.0,.87,beat)
		var bow:=minf(.713,invited_from.distance_to(goal)*.146+.172)
		var approach_point:=invited_from.lerp(goal,u)+Vector3.UP*bow*sin(PI*u)
		if approach_point.distance_squared_to(goal)<.118:
			approach_point.y=maxf(approach_point.y,goal.y)
		bird.position=approach_point
	else:
		bird.position=bird.position.lerp(goal,1.-exp(-dt*(19. if phase==Phase.PALM else 7.)))
	bird.visible=bird.position.distance_to(eye.origin)>.20
	ember_light.visible=fire_first and (phase==Phase.PALM or follow_palm)
	if ember_light.visible:
		ember_light.light_energy=(.029+.003*sin(9.8*t))*(1.-smoothstep(.0,.56,elapsed) if follow_palm else 1.)
	var facing:=look-bird.position
	bird.rotation.y=lerp_angle(bird.rotation.y,atan2(facing.x,facing.z),1.-exp(-dt*9.))
	var pitch:=clampf(-atan2(facing.y,Vector2(facing.x,facing.z).length()),-1.28,.57) if game.mode=="title" and game.xr_active() else 0.
	bird.rotation.x=lerp_angle(bird.rotation.x,pitch,1.-exp(-dt*11.))
	bird.rotation.z=tilt
	var landed:=phase==Phase.PALM and goal.distance_to(bird.position)<.04
	flying=move_toward(flying,0. if landed else 1.,dt*5.5)
	pose()
	if game.sound.bird.playing and game.sound.follow_companion:
		game.sound.bird.global_position=bird.global_position

func capture() -> Dictionary:
	return {"phase":Phase.HOVER if phase==Phase.PALM else phase,"at":bird.position,"yaw":bird.rotation.y,
		"from":from,"to":to,"elapsed":elapsed,"duration":duration,"t":t,"evening":evening,"gifted":gifted,
		"estuary":estuary,"returned":returned,"approach":approach}

func restore(state:Dictionary) -> void:
	let_go()
	phase=state.phase
	bird.position=state.at
	bird.rotation.y=state.yaw
	from=state.from
	to=state.to
	elapsed=state.elapsed
	duration=state.duration
	if activated and phase==Phase.HOVER:
		phase=Phase.ROOST
		to=arrival_roost
		elapsed=4.
		bird.position=arrival_roost
	t=state.t
	evening=state.evening
	gifted=state.gifted
	estuary=state.estuary
	returned=state.returned
	approach=state.approach
	flying=1.
	pet=0.
	pose()
