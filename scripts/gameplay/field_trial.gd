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
	_coat()
	_present(false)

# The collision capsule and trial AI are unchanged. Ellipsoids support the
# shoulders and haunches. The guard hairs follow the comb from neck to rump.
func _coat() -> void:
	var m:=SphereMesh.new()
	m.radius=1.
	m.height=2.
	m.radial_segments=24
	m.rings=12
	var hide_color:=Art.material(Color("#644438"))
	var mane:=Art.material(Color("#342a2c"))
	var tusk:=Art.material(Color("#eee5cc"))
	var eye:=Art.material(Color("#ff8f47"),.1,.68)
	var body:=Art.model(model,m,Vector3(0,.703,.059),hide_color)
	body.name="Pelt"
	body.scale=Vector3(.47,.44,.807)
	Art.model(model,m,Vector3(0,.79,-.26),hide_color).scale=Vector3(.486,.478,.483)
	Art.model(model,m,Vector3(0,.72,-.586),hide_color).scale=Vector3(.365,.366,.432)
	Art.model(model,m,Vector3(0,.618,-.864),mane).scale=Vector3(.24,.205,.259)
	Art.model(model,m,Vector3(0,.64,-1.08),hide_color).scale=Vector3(.187,.111,.07)
	for side:float in [-1.,1.]:
		Art.model(model,m,Vector3(side*.073,.644,-1.141),mane).scale=Vector3(.042,.043,.018)
		var ear:=Art.model(model,m,Vector3(side*.252,1.042,-.524),mane)
		ear.scale=Vector3(.098,.169,.053)
		ear.rotation.z=-side*.56
		Art.model(model,m,Vector3(side*.226,.816,-.91),eye).scale=Vector3(.04,.021,.031)
		Art.rod(model,Vector3(side*.17,.49,-.90),Vector3(side*.31,.53,-1.04),.075,.052,tusk)
		Art.rod(model,Vector3(side*.31,.53,-1.04),Vector3(side*.34,.69,-1.07),.052,.006,tusk)
		for z:float in [-.36,.48]:
			var leg:=Node3D.new()
			model.add_child(leg)
			leg.position=Vector3(side*.258,.49,z)
			Art.model(leg,m,Vector3(0,.065,0),hide_color).scale=Vector3(.163,.29,.192)
			Art.spindle(leg,Vector3(0,-.22,0),.093,.067,.416,mane)
			Art.model(leg,m,Vector3(0,-.424,-.008),mane).scale=Vector3(.095,.069,.121)
			legs.append(leg)
	var bristles:=SurfaceTool.new()
	bristles.begin(Mesh.PRIMITIVE_TRIANGLES)
	var random:=RandomNumberGenerator.new()
	random.seed=3729
	for i in 880:
		var u:=random.randf_range(-1.,1.)
		var v:=random.randf_range(-1.15,1.15)
		var normal:=Vector3(sin(v)*cos(u),cos(v)*cos(u),sin(u))
		var center:=Vector3(0,.706,.06)
		var root:=center+normal*Vector3(.47,.44,.81)
		var ridge:=1.-smoothstep(.09,.66,absf(v))
		var crest:=ridge*smoothstep(.0,.51,.66-u)
		if u<0.: root.y+=crest*.093
		var length:=random.randf_range(.063,.122)+crest*.109
		var side_axis:=Vector3(cos(v),-sin(v),0)*random.randf_range(.011,.036)
		var tip:=root+length*(normal*.69+Vector3.BACK*.8)
		for pos in [root-side_axis-normal*.022,root+side_axis-normal*.022,tip]:
			bristles.set_color(Color(.41,.32,.31).lerp(Color(1.,.81,.69),.48 if pos==tip else .02))
			bristles.set_normal(normal)
			bristles.add_vertex(pos)
	var brush:=Art.model(model,bristles.commit(),Vector3.ZERO,hide_color)
	brush.name="Bristles"
	brush.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED
	Art.gem(model,Vector3(0,1.69,0),Vector3(.10,.17,.10),eye,4)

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
	model.scale=Vector3.ONE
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
		legs[i].rotation.x=sin(clock*10.+(PI if i in [1,2] else 0.))*minf(move.length()*.10,.55)
	model.position.y=sin(clock*12.)*.026 if move.length()>0 else 0.
	model.scale.y=1.+sin(clock*4.1)*.012-(.054 if phase=="windup" else .0)

func capture() -> Dictionary:
	return {"model":model.transform,"legs":legs.map(func(leg):return leg.rotation.x),"potion_full":potion_full,"phase":phase,"hp":health,"player_hp":player_hp,"timer":timer,"frozen":frozen,"clock":clock,"heading":heading,"struck":struck,"rounds":rounds,"pose":actor.transform,"velocity":actor.velocity,"melee_cd":melee_cd}

func restore(s:Dictionary) -> void:
	model.transform=s.model
	for i in legs.size(): legs[i].rotation.x=s.legs[i]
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
