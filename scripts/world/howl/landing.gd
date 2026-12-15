extends Node3D
## A temporary stop. Progress can reverse at any time. Once the car is on
## the ground its floor is fixed to the bank while the upper pulleys move.
const Art=preload("res://scripts/world/art.gd")
const Terrain=preload("res://scripts/world/landscape.gd")
const Passenger=preload("res://scripts/gameplay/humanoid.gd")
const UP=Vector3.UP
const X=Vector3.RIGHT
const Z=Vector3.BACK
const TRAVEL=3.15
const END=6.7
var car:Node3D
var gates:Array[Node3D]=[]
var ramp:MeshInstance3D
var step_down:=0.
var turn:=0.
var passenger:Passenger
var ropes:Array[MeshInstance3D]=[]
var marks:Array[Vector3]=[]
var landing:=Vector3.ZERO
var axes:=Basis.IDENTITY
var progress:=0.
var recall:=false
var floor_body:AnimatableBody3D
var finish:=ShaderMaterial.new()
var drums:Array[Node3D]=[]
var berth
var built:=false
var waiting:=false
# The passenger service and the player share one car. The game never creates
# a second platform, nor moves the platform out from under the player.
var reserved:=false
var ramp_body:AnimatableBody3D
var ramp_shape:CollisionShape3D
var light:OmniLight3D

func _init():visible=false

func build():
	if built:return
	built=true
	var source:PackedScene=load("res://art/world/howl/basket.scn")
	car=source.instantiate()
	floor_body=AnimatableBody3D.new()
	add_child(car)
	var common:Array[Image]=[]
	common.assign(car.get_meta("surfaces"))
	var surface:=Texture2DArray.new()
	var err:=surface.create_from_images(common)
	assert(err==OK)
	finish.shader=preload("res://shaders/howl_home.gdshader")
	finish.set_shader_parameter("carriage",true)
	finish.set_shader_parameter("surfaces",surface)
	for part in car.get_children():
		part.material_override=finish
		part.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED
	ramp=car.get_node("CarRamp")
	# Older cabin exports contain a narrow dummy tunnel. The actual shaft
	# lives on the chassis and remains visible between journeys.
	if car.has_node("CarShaft"):car.get_node("CarShaft").free()
	for j in 2:gates.append(car.get_node("CarGate"+str(j)))
	var cable:=ShaderMaterial.new()
	cable.shader=preload("res://shaders/howl_cable.gdshader")
	for i in 4:
		var drum:Node3D=car.get_node("CarDrum"+str(i))
		drums.append(drum)
		marks.append(drum.position+Z*signf(drum.position.z)*.103)
		ropes.append(Art.spindle(self,Vector3.ZERO,.023,.023,1.,cable,10))
	var glow:=OmniLight3D.new()
	light=glow
	glow.light_color=Color("#ffcb76")
	glow.light_energy=.51
	glow.light_cull_mask=32
	glow.omni_range=2.74
	glow.position=Vector3(.02,1.91,.0)
	car.add_child(glow)
	floor_body.sync_to_physics=false
	floor_body.collision_layer=2
	var floor_shape:=CollisionShape3D.new()
	floor_shape.shape=BoxShape3D.new()
	floor_shape.shape.size=Vector3(2.19,.17,2.38)
	floor_shape.position.y=-.085
	floor_body.add_child(floor_shape)
	car.add_child(floor_body)
	ramp_body=AnimatableBody3D.new()
	ramp_body.sync_to_physics=false
	ramp_body.collision_layer=0
	ramp_shape=CollisionShape3D.new()
	ramp_shape.shape=BoxShape3D.new()
	ramp_body.add_child(ramp_shape)
	car.add_child(ramp_body)
	passenger=Passenger.new()
	add_child(passenger)
	passenger.build(true)
	# Keep the existing traveller and rig, but distinguish the wool mantle
	# from the player's midnight coat when both cross the same railing.
	passenger.drape.material.set_shader_parameter("dye",Color("#793a36"))
	for label in ["FieldCoat","Flexors"]:
		var clothing:MeshInstance3D=passenger.skeleton.get_node(label)
		for i in clothing.mesh.get_surface_count():
			var shade=clothing.get_active_material(i)
			var family=clothing.mesh.surface_get_material(i).resource_name
			if shade is ShaderMaterial and family in ["Midnight wool","Facing","Leather","Piping"]:
				var dye:Color={"Midnight wool":Color("#7f493c"),"Facing":Color("#a66346"),"Leather":Color("#4b302b"),"Piping":Color("#c18f56")}[family]
				shade.set_shader_parameter("dye",dye)

func prepare(at:Vector3,yaw:float):
	build()
	axes=Basis(UP,yaw)
	landing=at
	landing.y=Terrain.height_at(at.x,at.z)+.13
	for side:float in [-1.,1.]:
		for end:float in [-1.,1.]:
			var p:=at+axes*Vector3(1.1*side,0.,1.20*end)
			landing.y=maxf(landing.y,Terrain.height_at(p.x,p.z)+.085)
	var exit:=at+axes.x*2.12
	step_down=landing.y-Terrain.height_at(exit.x,exit.z)-.035
	turn=0.
	progress=0.
	recall=false
	waiting=false
	passenger.reset_fabric()

func occupied() -> bool:return progress>=END-.001
func stowed() -> bool:return progress<=0.

func hide_car():
	if reserved:return
	if berth:berth.shutter(0.)
	hide()
	if built:
		floor_body.collision_layer=0
		ramp_body.collision_layer=0
		passenger.reset_fabric()

func blocked(p:Vector3) -> bool:
	var q:=axes.inverse()*(p-landing)
	return absf(q.x)<1.54 and absf(q.z)<1.53 and q.y> -1.4 and q.y<2.28

func advance(game,dt:float,stable:bool,wind:Vector3):
	if reserved:return
	var old:=progress
	if progress<TRAVEL and not recall and blocked(game.player.global_position):stable=false
	waiting=not stable
	# Leave the platform where it is until the guy lines settle. Never roll it
	# up while someone is disembarking or the player is standing in the door.
	if stable:
		if recall and progress>TRAVEL+.67 and turn<1.:
			turn=move_toward(turn,1.,dt*2.3)
			pose(game.keep.hull,dt,wind,old)
			return
		var next:=move_toward(progress,0. if recall else END,dt)
		if recall and next<TRAVEL and progress>=TRAVEL and landing.distance_to(game.player.position)<1.95:
			waiting=true
			next=TRAVEL
			if game.status_time<=0.:game.note("请先离开升降台")
		progress=next
	if old<=0. and progress>0.:game.sound.field.hit(&"joint",landing+UP*4.,-9.,.7,10.)
	if old<TRAVEL and progress>=TRAVEL:game.sound.field.hit(&"glass",landing,-12.,1.16,9.)
	if old<END and occupied():game.note("临时站 · 旅人已安全下地")
	pose(game.keep.hull,dt,wind,old)

func pose(hull,dt:float,wind:Vector3,previous:float):
	if stowed():
		if visible:hide_car()
		return
	build()
	passenger.show()
	var top:Vector3=hull.to_global(Vector3(0,-3.18,0))
	platform(hull,top,axes,progress,0.)
	crew(dt,wind,previous)

static func fraction(amount:float) -> float:
	return smoothstep(.611,TRAVEL,amount)

func platform(hull,top:Vector3,orientation:Basis,amount:float,at_deck:float):
	show()
	berth=hull.works
	berth.align(hull,top+UP*3.18,orientation)
	berth.shutter(amount)
	var lowered:=fraction(amount)
	car.transform=Transform3D(orientation,top.lerp(landing,lowered))
	floor_body.collision_layer=2 if lowered>=1. else 0
	var gate_open:=smoothstep(TRAVEL,TRAVEL+.64,amount)
	var open:=maxf(smoothstep(TRAVEL+.08,TRAVEL+.64,amount),smoothstep(0.,.91,at_deck))
	# Gates fold towards the handrails to clear the green doors and the ramp.
	for i in 2:gates[i].rotation.y=(2.*i-1.)*open*1.575
	var inset:=1.-smoothstep(2.47,5.14,car.position.distance_to(top))
	finish.set_shader_parameter("in_shaft",inset)
	light.light_energy=.49+.94*inset
	light.light_color=Color("#ffcf96").lerp(Color("#ffb568"),inset)
	# A fixed-length board slides out of the underfloor cassette. Only
	# the last part of the stroke pitches its nose down to the bank.
	var pitch:=atan2(-step_down,1.13)*smoothstep(.56,1.,gate_open)
	var length0:=sqrt(1.13*1.13+step_down*step_down)
	var plank:=Basis(Z,pitch)*X*length0
	var pivot:=X*(.998-length0*(1.-gate_open))-UP*lerpf(.114,.045,smoothstep(.79,1.,gate_open))
	ramp.position=pivot+plank*.5
	ramp.basis=Basis(Z,pitch).scaled_local(Vector3(length0,1.,1.))
	ramp_body.collision_layer=2 if gate_open>.99 else 0
	if gate_open>.99:
		ramp_body.transform=ramp.transform.orthonormalized()
		ramp_shape.shape.size=Vector3(plank.length(),.086,1.73)
	for i in ropes.size():
		var a:=car.to_global(marks[i])
		var b:Vector3=top+orientation*(marks[i]+UP*.37)
		var span:=b-a
		drums[i].rotation.x=signf(marks[i].z)*span.length()/.103
		ropes[i].visible=span.length()>.01
		if ropes[i].visible:
			ropes[i].transform=Transform3D(Basis(Quaternion(UP,span.normalized())).scaled_local(Vector3(1,span.length(),1)),(a+b)*.5)

func crew(dt:float,wind:Vector3,previous:float):
	var distance:=smoothstep(TRAVEL+.67,END-.26,progress)*3.91
	var before:=smoothstep(TRAVEL+.67,END-.26,previous)*3.91
	var heading:=axes.x
	var p:=car.position+heading*(distance-.19)
	if distance>1.18:
		p.y-=step_down*clampf((distance-1.18)/1.13,0.,1.)
		p.y=lerpf(p.y,Terrain.height_at(p.x,p.z),smoothstep(2.20,2.52,distance))
	var v:=heading*((distance-before)/dt if dt>0 else 0.)
	passenger.position=p
	passenger.rotation.y=atan2(-heading.x,-heading.z)+PI*smoothstep(0.,1.,turn)
	passenger.animate(dt,v.length(),0.)
	if v.length()>.03:passenger.gait.advance(passenger,dt,v)
	else:passenger.gait.release()
	passenger.finish_pose(dt,wind,p.y)

func capture() -> Array:
	# Footage of a player-only ride must never resurrect an unattended crew
	# or its collision after the player has returned and rewinds the meadow.
	if reserved:return [0.,false,landing,axes,false,step_down,0.]
	return [progress,recall,landing,axes,waiting,step_down,turn]
func restore(data:Array,hull,wind:Vector3):
	reserved=false
	progress=data[0]
	recall=data[1]
	landing=data[2]
	axes=data[3]
	waiting=data[4]
	step_down=data[5]
	turn=data[6]
	if built:passenger.reset_fabric()
	pose(hull,0.,wind,progress)
