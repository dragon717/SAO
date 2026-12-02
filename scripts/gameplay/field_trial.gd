extends Node3D

const Art=preload("res://scripts/world/art.gd")
const Land=preload("res://scripts/world/landscape.gd")
var actor:=CharacterBody3D.new()
var model:=Node3D.new()
var legs:Array[Node3D]=[]
var phase:="idle"
var health:=100.
var player_hp:=100.
var potion_full:=true
var timer:=0.
var frozen:=0.
var clock:=0.
var heading:=Vector3.FORWARD
var struck:=false
var rounds:=0
var melee_cd:=0.
var fx

func build(effects) -> void:
	fx=effects
	add_child(actor)
	actor.collision_layer=8
	actor.collision_mask=3
	var col:=CollisionShape3D.new()
	var shape:=CapsuleShape3D.new()
	shape.radius=.50
	shape.height=1.10
	col.shape=shape
	col.position.y=.58
	actor.add_child(col)
	actor.add_child(model)
	var hide_color:=Art.material(Color("#624739"))
	var mane:=Art.material(Color("#3a3231"))
	var tusk:=Art.material(Color("#e1d9bc"))
	var eye:=Art.material(Color("#fc704d"),.1,.5)
	Art.gem(model,Vector3(0,.72,.10),Vector3(.52,.48,.82),hide_color,9)
	Art.gem(model,Vector3(0,.70,-.58),Vector3(.37,.38,.43),hide_color,7)
	Art.gem(model,Vector3(0,.57,-.92),Vector3(.22,.17,.18),mane)
	for k in 6:
		Art.gem(model,Vector3(0,1.06,-.36+k*.17),Vector3(.17,.20+.06*sin(k),.19),mane,5)
	for side in [-1,1]:
		Art.gem(model,Vector3(side*.25,1.02,-.48),Vector3(.10,.15,.085),mane)
		Art.gem(model,Vector3(side*.26,.76,-.78),Vector3(.047,.058,.044),eye)
		Art.rod(model,Vector3(side*.17,.49,-.90),Vector3(side*.31,.53,-1.04),.075,.052,tusk)
		Art.rod(model,Vector3(side*.31,.53,-1.04),Vector3(side*.34,.69,-1.07),.052,.006,tusk)
		for z in [-.36,.48]:
			var leg:=Node3D.new()
			model.add_child(leg)
			leg.position=Vector3(side*.29,.49,z)
			Art.spindle(leg,Vector3(0,-.22,0),.096,.065,.46,mane)
			legs.append(leg)
	Art.gem(model,Vector3(0,1.69,0),Vector3(.10,.17,.10),eye,4)
	_present(false)

func _present(on:bool) -> void:
	actor.visible=on
	actor.collision_layer=8 if on else 0

func active() -> bool:
	return phase in ["stalk","windup","rush","recover"]

func start(origin:Vector3) -> void:
	health=100.
	player_hp=100.
	potion_full=true
	phase="stalk"
	timer=.8
	frozen=0
	melee_cd=0
	actor.position=origin+Vector3(-3,0,-5)
	actor.rotation.y=0.
	model.position.y=0.
	struck=false
	actor.position.y=Land.height_at(actor.position.x,actor.position.z)+.1
	actor.velocity=Vector3.ZERO
	_present(true)
	fx.pulse(actor.position,Color("#e3ba78"),1.6)

func strike(at:Vector3,radius:float,damage:float,ice:=false) -> bool:
	if not active() or actor.position.distance_to(at)>radius+.7:
		return false
	health=maxf(0,health-damage)
	if ice: frozen=1.0
	fx.burst(actor.position+Vector3.UP*.65,Color("#a8e4e0") if ice else Color("#e9b57c"),.54)
	if health<=0:
		phase="won"
		rounds+=1
		_present(false)
	return true

func melee(player) -> bool:
	if melee_cd>0: return false
	melee_cd=.42
	var ahead:Vector3=player.facing()
	var offset:Vector3=actor.position-player.position
	var flat:=Vector3(offset.x,0,offset.z)
	if flat.normalized().dot(ahead)<.30: return false
	return strike(player.position,2.1,27.)

func step(dt:float,player) -> void:
	melee_cd=maxf(0,melee_cd-dt)
	if not active(): return
	if frozen>0:
		frozen-=dt
		return
	timer-=dt
	clock+=dt
	var offset:Vector3=player.position-actor.position
	var flat:=Vector3(offset.x,0,offset.z)
	var move:=Vector3.ZERO
	match phase:
		"stalk":
			heading=flat.normalized()
			move=heading*2.85
			if flat.length()<4. and timer<=0:
				phase="windup"
				timer=.68
				struck=false
				fx.pulse(actor.position,Color("#ff895f"),1.22,.68)
		"windup":
			if timer<=0:
				phase="rush"
				timer=.61
		"rush":
			move=heading*8.5
			if flat.length()<1.33 and absf(offset.y)<1.65 and not struck:
				struck=true
				var guarding:bool=player.guards_against(heading)
				player_hp=maxf(0,player_hp-(3. if guarding else 23.))
				player.shake=.53
				if player_hp<=0:
					phase="lost"
					_present(false)
					return
			if timer<=0:
				phase="recover"
				timer=.85
		"recover":
			if timer<=0:
				phase="stalk"
				timer=.55
	if heading.length_squared()>.01:
		actor.rotation.y=atan2(-heading.x,-heading.z)
	actor.velocity.x=move.x
	actor.velocity.z=move.z
	actor.velocity.y-=dt*16.
	actor.move_and_slide()
	for i in legs.size():
		legs[i].rotation.x=sin(clock*10.+(i%3)*PI)*minf(move.length()*.10,.55)
	model.position.y=sin(clock*12.)*.026 if move.length()>0 else 0.

func capture() -> Dictionary:
	return {"potion_full":potion_full,"phase":phase,"hp":health,"player_hp":player_hp,"timer":timer,"frozen":frozen,"clock":clock,"heading":heading,"struck":struck,"rounds":rounds,"pose":actor.transform,"velocity":actor.velocity,"melee_cd":melee_cd}

func restore(s:Dictionary) -> void:
	potion_full=s.get("potion_full",true)
	phase=s.phase
	health=s.hp
	player_hp=s.player_hp
	timer=s.timer
	frozen=s.frozen
	clock=s.clock
	heading=s.heading
	struck=s.struck
	rounds=s.rounds
	melee_cd=s.melee_cd
	actor.transform=s.pose
	actor.velocity=s.velocity
	_present(active())
