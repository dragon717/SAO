extends Node3D
## Local encounters from the supplied VR reference. Touch targets live on the
## animated parts. No cameras, screen-space sprites or forced player turns.
const MODELS:=[
	preload("res://art/characters/forest_guest.glb"),
	preload("res://art/characters/masked_guest.glb"),
	preload("res://art/characters/turnip_guest.glb"),
	preload("res://art/characters/broom_guest.glb"),
	preload("res://art/characters/grove_guest.glb"),
	preload("res://art/characters/dust_guest.glb")]
const NAMES:=["龙猫","无脸男","稻草人","琪琪"]
const PROMPTS:=["摸摸肚子","接住金粒","打个招呼","向她挥手"]
const CENTERS:=[Vector3(-3.75,0,6.3),Vector3(6.4,0,5.7),Vector3(8.1,0,-2.27),Vector3(-2.79,0,-.7)]
const YAWS:=[.47,-.72,.48,.17]
var actors:Array[Node3D]=[]
var sprites:Array[Node3D]=[]
var downs:Array[MeshInstance3D]=[]
var landing:Array[Transform3D]=[]
var released_at:=PackedFloat32Array()
var blocks:Array[StaticBody3D]=[]
var body:Node3D
var smile:Node3D
var quiet:Node3D
var mask:Node3D
var arm:Node3D
var gold:Node3D
var coat:Node3D
var hat:Node3D
var rider:Node3D
var ribbon:Node3D
var skirt:MeshInstance3D
var left_fold:int
var right_fold:int
var spread:=Vector2.ZERO
var spread_speed:=Vector2.ZERO
var eyes:Array[Node3D]=[]
var clock:=0.
var local_time:=[0.,0.,0.,0.]
var sprite_time:=PackedFloat32Array()
var response:=[0.,0.,0.,0.]
var received:=false
var touching:={}
var ink:=ShaderMaterial.new()

static func paint(model:Node3D,mat:ShaderMaterial) -> void:
	for part:MeshInstance3D in model.find_children("*","MeshInstance3D",true,false):
		part.material_override=mat

func _ready() -> void:
	ink.shader=preload("res://shaders/guests.gdshader")
	for i in 4:
		var actor:Node3D=MODELS[i].instantiate()
		add_child(actor)
		actors.append(actor)
		paint(actor,ink)
		actor.position=CENTERS[i]
		actor.rotation.y=YAWS[i]
		var block:=StaticBody3D.new()
		blocks.append(block)
		block.collision_layer=8 if i==3 else 1
		block.position=Vector3.UP*[1.06,.81,.77,1.05][i]
		var shape:=CollisionShape3D.new()
		shape.shape=CylinderShape3D.new()
		shape.shape.radius=[.61,.237,.09,.29][i]
		shape.shape.height=[2.10,1.60,1.53,1.49][i]
		block.add_child(shape)
		actor.add_child(block)
	body=actors[0].find_child("Breath",true,false)
	smile=body.find_child("Grin",true,false)
	quiet=body.find_child("Quiet",true,false)
	mask=actors[1].find_child("Mask",true,false)
	arm=actors[1].find_child("Offering",true,false)
	gold=arm.find_child("Gold",true,false)
	coat=actors[2].find_child("Jacket",true,false)
	hat=coat.find_child("Hat",true,false)
	rider=actors[3].find_child("Face",true,false)
	ribbon=rider.find_child("Ribbon",true,false)
	skirt=actors[3].find_child("Skirt",true,false)
	left_fold=skirt.find_blend_shape_by_name("LiftL")
	right_fold=skirt.find_blend_shape_by_name("LiftR")
	for a in [body,rider]:
		for side in ["BlinkL","BlinkR"]: eyes.append(a.find_child(side,true,false))
	sprite_time.resize(9)
	for i in 9:
		var sprite:Node3D=MODELS[4 if i<3 else 5].instantiate()
		add_child(sprite)
		paint(sprite,ink)
		sprites.append(sprite)
		sprite.scale=Vector3.ONE*(1.25 if i<3 else .94)
		if i>=3:
			var down:=sprite.find_child("Down",true,false) as MeshInstance3D
			down.visibility_range_end=4.5
			down.visibility_range_end_margin=.15
			down.extra_cull_margin=.01
			down.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			down.set_instance_shader_parameter("coat_kind",4)
			downs.append(down)
	pose()

func release_flock(seeds:Array[Node3D],moving:bool) -> void:
	if moving:
		released_at=sprite_time.duplicate()
		for seed in seeds:
			# Unseen group members will grow in at their usual positions.
			landing.append(seed.transform if seed.visible else Transform3D(Basis.IDENTITY.scaled(Vector3.ONE*.001),Vector3.ZERO))
	for seed in seeds:
		seed.show()
		seed.scale=Vector3.ONE*.94
	pose()

func target(i:int) -> Vector3:
	match i:
		0: return body.to_global(Vector3(0,1.08,.69))
		1: return gold.global_position
		2: return coat.to_global(Vector3(0,.51,.155))
	return rider.global_position

func nearby(eye:Transform3D,aimed:=false) -> int:
	var found:=-1
	var distance:=2.15
	for i in actors.size():
		if not actors[i].visible: continue
		var offset:=target(i)-eye.origin
		var dot_:=offset.normalized().dot(-eye.basis.z)
		if dot_<(.93 if aimed else .48): continue
		if offset.length()<distance:
			distance=offset.length()
			found=i
	return found

func eligible(game) -> bool:
	return game.place=="meadow" and game.mode=="play" and not (game.trial.active() or game.held or game.cleave_mode or game.time_stopped)

func interact(game,index:int) -> bool:
	if index<0 or not eligible(game) or not game.elements.interactable(index): return false
	if response[index]>1.5: return true
	response[index]=3.4
	var pos:=target(index)
	match index:
		0:
			game.elements.coats[0].ruffle(pos,.91)
			game.sound.cue(game.sound.ANSWER,pos)
			game.fx.burst(pos,Color("#fff4a7"),.12)
		1:
			if not received:
				received=true
				game.sound.cue(game.sound.SEED,pos)
				game.fx.burst(pos,Color("#ffcc51"),.16)
				game.note("接过了无脸男的金粒")
			else:
				game.sound.cue(game.sound.CALL,pos)
		2: game.sound.cue(game.sound.CALL,pos)
		3: game.sound.cue(game.sound.ANSWER,pos)
	return true

func touch(game,key:StringName,point:Variant) -> bool:
	if point==null or not eligible(game):
		touching.erase(key)
		return false
	for i in actors.size():
		if not game.elements.interactable(i): continue
		var range_m:float=[.325,.121,.204,.24][i]
		if target(i).distance_to(point)>(range_m+.038 if touching.get(key,-1)==i else range_m): continue
		if touching.get(key,-1)!=i: interact(game,i)
		touching[key]=i
		return true
	touching.erase(key)
	return false

func step(dt:float,eye:Transform3D,life=null) -> void:
	var old_yaw:=actors[3].rotation.y
	clock+=dt
	for i in sprites.size():
		if not life or life.interactable(i+4): sprite_time[i]+=dt
	for i in actors.size():
		if life and not life.interactable(i): continue
		local_time[i]+=dt
		response[i]=maxf(0.,response[i]-dt)
		var delta:=eye.origin-actors[i].global_position
		var change:=wrapf(atan2(delta.x,delta.z)-float(YAWS[i]),-PI,PI)
		if delta.length()>7.5: change=0.
		var yaw:float=YAWS[i]+clampf(change,-.98,.98)
		actors[i].rotation.y=lerp_angle(actors[i].rotation.y,yaw,1.-exp(-2.9*dt))
	var turn:=angle_difference(old_yaw,actors[3].rotation.y)
	pose(false,dt if not life or life.interactable(3) else 0.,turn)

func gesture(i:int) -> float:
	return smoothstep(0.,.35,response[i])*smoothstep(0.,.32,3.4-response[i])

func gust(at:Vector3,strength:float) -> void:
	var lateral:=clampf(actors[3].to_local(at).x*1.4,-1.,1.)
	spread_speed+=Vector2(1.-.43*lateral,1.+.43*lateral)*minf(6.,strength*4.6)
	spread_speed=spread_speed.limit_length(8.)

# Two damped drape modes on the actual dress. Both keys keep the waist
# fixed and only separate the free edges away from the support.
func _drape(dt:float,motion:Vector3,turn:float) -> void:
	if dt>0.:
		var flow:=actors[3].basis.inverse()*motion/dt
		var crosswind:=clampf(-flow.x*.13-turn/dt*.057,-.21,.21)
		var lift:=.085+.115*absf(flow.z)+.16*maxf(-flow.y,0.)
		var target:=(Vector2.ONE*lift+Vector2(crosswind,-crosswind)).clamp(Vector2.ZERO,Vector2.ONE)
		var steps:=clampi(ceili(dt*60.),1,6)
		var h:=minf(.1,dt)/steps
		for i in steps:
			spread_speed+=((target-spread)*108.-spread_speed*11.)*h
			var next:=(spread+spread_speed*h).clamp(Vector2.ZERO,Vector2.ONE)
			spread_speed=(next-spread)/h
			spread=next
	skirt.set_blend_shape_value(left_fold,spread.x)
	skirt.set_blend_shape_value(right_fold,spread.y)

func pose(sync_clock:=false,dt:=0.,turn:=0.) -> void:
	if sync_clock:
		dt=clock-local_time[3]
		local_time.fill(clock)
		sprite_time.fill(clock)
	var t:float=local_time[0]
	var happy:=gesture(0)
	body.scale.y=1.+.009*sin(t*2.5)+happy*.017*sin(t*15.)
	smile.visible=happy>.35
	quiet.visible=not smile.visible
	for i in eyes.size():
		var age:=fposmod((local_time[3]+1.32 if i>1 else t),4.6)
		eyes[i].scale.y=maxf(.07,smoothstep(.0,.119,absf(age-2.1)))
	t=local_time[1]
	var give:=gesture(1)
	gold.visible=not received
	mask.rotation=Vector3(.03*sin(t*2.1)+give*.24,0,.051*sin(t*1.51))
	arm.rotation.x=.075*sin(t*1.3)+give*.74
	gold.rotation.y=t*.75
	t=local_time[2]
	var nod:=gesture(2)
	coat.rotation.x=.019*sin(t*1.77)+nod*.39
	hat.rotation.z=.07*sin(t*1.92)+nod*.24
	actors[2].position.y=nod*absf(sin(t*4.1))*.18
	t=local_time[3]
	var passing:=gesture(3)
	var previous:=actors[3].position
	actors[3].position=CENTERS[3]+Vector3(.69*sin(t*.61),.26+.14*cos(t*1.1)+passing*1.16,.54*sin(t*.85))
	actors[3].rotation.z=.04*sin(t*2.22)-.19*passing
	_drape(dt,actors[3].position-previous,turn)
	rider.rotation.z=.06*cos(t*1.6)+passing*.14
	ribbon.rotation.x=.07*sin(t*3.9)-.061
	for i in sprites.size():
		t=sprite_time[i]
		var offset:=Vector3(-.49+.15*i,.004+.035*maxf(0.,sin(t*4.8+i)),.25+.07*sin(t+i))
		if i<3:
			sprites[i].position=Vector3(-2.05+i*.28,.004,7.51)+offset
			sprites[i].position.y=.007
			sprites[i].get_node("Grove/Tilt").rotation.z=.38*sin(t*2.13+i)
		else:
			sprites[i].scale=Vector3.ONE*.94
			sprites[i].position=Vector3(1.18,0,9.93)+offset
			sprites[i].rotation.x=0.
			sprites[i].position.x+=.16*sin(1.23*t+i)
			sprites[i].rotation.y=.4*sin(t*1.1+i)
			sprites[i].rotation.z=.11*sin(7.*t+i)
			sprites[i].position.z+=.39*cos(t*.78+i)
			downs[i-3].set_instance_shader_parameter("nap_time",t+i*.713)
			if not landing.is_empty() and t<released_at[i]+1.8:
				var from:=landing[i-3]
				var progress:=smoothstep(.0,1.8,t-released_at[i])
				if from.basis.x.length()<.002:from.origin=sprites[i].position
				sprites[i].transform=from.interpolate_with(sprites[i].transform,progress)
				sprites[i].position.y+=sin(progress*PI)*.16
	if not landing.is_empty() and sprite_time[3]-released_at[3]>1.8:
		for j in range(4,sprites.size()):
			if sprite_time[j]-released_at[j]<1.8:return
		landing.clear()
		released_at.clear()

func capture() -> Dictionary:
	var headings:=[]
	for a in actors: headings.append(a.rotation.y)
	return {"clock":clock,"times":local_time.duplicate(),"small":sprite_time.duplicate(),"reaction":response.duplicate(),"gold":received,"yaw":headings,
		"skirt":spread,"skirt_speed":spread_speed,"landing":landing.duplicate(),"release":released_at.duplicate()}

func restore(data:Dictionary) -> void:
	touching.clear()
	clock=data.clock
	local_time=data.times.duplicate()
	sprite_time=data.small.duplicate()
	response=data.reaction.duplicate()
	received=data.gold
	spread=data.skirt
	spread_speed=data.skirt_speed
	landing.assign(data.landing)
	released_at=data.release.duplicate()
	for i in actors.size(): actors[i].rotation.y=data.yaw[i]
	pose()
