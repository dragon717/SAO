extends Node3D

const Forms=preload("res://scripts/gameplay/small_magic_forms.gd")
const Emission=preload("res://scripts/gameplay/spell_emission.gd")
const Arts=preload("res://scripts/gameplay/arts.gd")
var particles:=Emission.new()
var stream:MeshInstance3D
var target_mark:MeshInstance3D
var blast_models:Dictionary={}
var glare:Array[MeshInstance3D]=[]
const MAX_IMPACTS:=6
const MAX_PARTICLES:=320
const DURATION:=10.
var impacts:Array[Dictionary]=[]
var meteors:Dictionary={}
var sprouts:Dictionary={}
var sprout_models:Dictionary={}
const Form=preload("res://scripts/gameplay/spell_form.gd")
var samples:Array[Vector3]=[]
var sprites:=MultiMesh.new()
var count:=0
var plume:Node3D
var heat:=0.
var heat_goal:=0.
var hand_light:=OmniLight3D.new()
var hand_seal:MeshInstance3D
var focus_light:=OmniLight3D.new()
var contact_lights:Array[OmniLight3D]=[]
func _ready() -> void:
	var rng:=RandomNumberGenerator.new()
	rng.seed=912481
	for i in 64: samples.append(Vector3(rng.randf(),rng.randf(),rng.randf()))
	var quad:=QuadMesh.new()
	sprites.transform_format=MultiMesh.TRANSFORM_3D
	sprites.use_custom_data=true
	sprites.mesh=quad
	sprites.instance_count=MAX_PARTICLES
	sprites.visible_instance_count=0
	var batch:=MultiMeshInstance3D.new()
	var trail_material:=ShaderMaterial.new()
	trail_material.shader=preload("res://shaders/sorcery_dust.gdshader")
	batch.custom_aabb=AABB(Vector3(-66,-12,-66),Vector3(132,62,132))
	batch.multimesh=sprites
	batch.material_override=trail_material
	batch.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(batch)
	add_child(particles)
	stream=Forms.beam(self)
	for shader in [preload("res://shaders/small_magic/blaze_filter.gdshader"),preload("res://shaders/small_magic/blaze_glare.gdshader")]:
		var overlay:=Forms.piece(self,QuadMesh.new(),Forms.material(shader),"Afterimage")
		overlay.material_override.render_priority=94+glare.size()
		overlay.custom_aabb=AABB(Vector3.ONE*-150.,Vector3.ONE*300.)
		overlay.visible=false
		glare.append(overlay)
	add_child(hand_light)
	hand_light.visible=false
	add_child(focus_light)
	focus_light.visible=false
	for i in 2:
		var light:=OmniLight3D.new()
		light.shadow_enabled=i==0 and RenderingServer.get_current_rendering_method()=="forward_plus"
		light.visible=false
		contact_lights.append(light)
		add_child(light)

func seal(parent:Node3D,radius:float,slot:int) -> MeshInstance3D:
	return Forms.seal(parent,radius,slot)

func meteor(parent:Node3D) -> Node3D:
	var root:=Node3D.new()
	parent.add_child(root)
	var glow:=QuadMesh.new()
	glow.size=Vector2.ONE*2.
	var core:=Forms.piece(root,glow,Forms.material(preload("res://shaders/small_magic/staff_glow.gdshader")),"Star")
	core.set_instance_shader_parameter("tint",Color(1.,.85,.58))
	core.set_instance_shader_parameter("radius",1.5)
	core.set_instance_shader_parameter("uPower",3.)
	Forms.beam(root)
	return root

func flight(body:Node3D,source:Vector3,end:Vector3,t:float) -> void:
	body.position=source.lerp(end,t*t)
	var from:Vector3=body.get_parent_node_3d().to_global(source)
	var beam:=body.get_node("Beam") as MeshInstance3D
	Forms.pour_beam(beam,Arts.EXPLOSION,from,body.global_position,maxf(t,.1))
	beam.material_override.set_shader_parameter("uWide",Vector2(.26,.13))
	beam.material_override.set_shader_parameter("uCol",Vector3(3.,2.4,1.6))
	beam.material_override.set_shader_parameter("uCol2",Vector3(3.,3.,2.6))
	beam.material_override.set_shader_parameter("uPower",3.)

func light_at(light:OmniLight3D,where:Vector3,color:Color,energy:float,radius:float) -> void:
	light.visible=energy>.015
	light.position=where
	light.light_color=color
	light.light_energy=energy
	light.omni_range=radius
	light.omni_attenuation=.86

func wind(field:Node3D,age:float,burning:bool) -> void:
	plume=field
	heat_goal=1. if burning else 0.
	Forms.tornado_step(field,age,heat)
	var color:=Color("#8cd8d9").lerp(Color("#ff7a27"),heat)
	light_at(focus_light,field.position+Vector3.UP*(1.7+sin(age*4.)*.3),color,1.9+heat*4.,6.5)

func charge(field:Node3D,age:float,anchor:Vector3,source:Vector3) -> void:
	var t:=clampf(age/1.65,0,1)
	var rings:=field.get_node("Rings")
	for i in rings.get_child_count():
		var ring:=rings.get_child(i) as MeshInstance3D
		var on:=clampf((t*6.7-i)/1.4,0,1)
		ring.visible=on>.001
		ring.set_instance_shader_parameter("written",on)
		ring.set_instance_shader_parameter("turn",age*(.4+i*.1)*(-1. if i%2 else 1.))
		ring.set_instance_shader_parameter("strength",minf(1.,on*4.)*(.85+.15*sin(age*9.+i*2.)))
		ring.set_instance_shader_parameter("white",maxf(0.,(t-.75)/.25)*.5)
	Forms.pour_beam(stream,Arts.EXPLOSION,field.position+Vector3.UP*27.*Emission.FIELD_SCALE,field.position,age)
	if not is_instance_valid(target_mark): target_mark=seal(self,1.,Arts.EXPLOSION)
	target_mark.position=field.position+Vector3.UP*.09
	target_mark.scale=Vector3.ONE*(4.+8.*t)*Emission.FIELD_SCALE
	target_mark.set_instance_shader_parameter("turn",age*.5)
	target_mark.set_instance_shader_parameter("written",t)
	var wall:=field.get_node("RuneWall") as MeshInstance3D
	var s:float=Emission.FIELD_SCALE
	wall.scale=Vector3(4.+8.*t,5.+3.*t,4.+8.*t)*s
	wall.position.y=wall.scale.y*.5
	wall.set_instance_shader_parameter("uOn",t)
	wall.set_instance_shader_parameter("uNow",age)
	var body:=field.get_node("Omen") as Node3D
	body.visible=age>=1.03
	var p:=clampf((age-1.40)/.25,0,1)
	if body.visible: flight(body,field.to_local(source),field.to_local(anchor),p)
	var where:=body.global_position if body.visible else field.position+Vector3.UP*1.1
	light_at(focus_light,where,Color("#ffaf55"),1.+4.*t,6.8)

func channel(at:Vector3,aim:Vector3,age:float,slot:int,dt:float) -> void:
	if not is_instance_valid(hand_seal): hand_seal=seal(self,1.,slot)
	hand_seal.scale=Vector3.ONE*(.045+.09*minf(1.,age/.8))
	hand_seal.position=at
	var dir:=at.direction_to(aim)
	if dir.length_squared()>.01:
		hand_seal.quaternion=Quaternion(Vector3.UP,dir)
	hand_seal.set_instance_shader_parameter("turn",age)
	hand_seal.set_instance_shader_parameter("written",minf(1.,age*4.))
	light_at(hand_light,at,Arts.tint(slot),(.60+.22*sin(age*8.))*(.3+minf(age,1.)),2.3)
	if slot in [Arts.FIRE,Arts.WIND]:
		particles.gather(slot,at,clampf((age-.25)/1.1,0,1),dt)
	if slot in [Arts.FROST,Arts.GROWTH]:
		particles.pour(slot,at,aim,age,dt)
	if slot in [Arts.FROST,Arts.GROWTH,Arts.SINGULARITY] or (slot==Arts.TORNADO and age>=1.45):
		Forms.pour_beam(stream,slot,at,aim,age)
	if slot in [Arts.FIRE,Arts.FROST,Arts.GROWTH]:
		if not is_instance_valid(target_mark): target_mark=seal(self,1.,slot)
		target_mark.position=aim+Vector3.UP*.08
		var radius:=1.5+3.4*clampf((age-.25)/1.1,0,1)
		if slot==Arts.FROST: radius=1.2+4.3*(1.-exp(-age*.55))
		if slot==Arts.GROWTH: radius=1.4+4.4*(1.-exp(-age*.5))
		target_mark.scale=Vector3.ONE*radius
		target_mark.set_instance_shader_parameter("turn",age*.5)
		target_mark.set_instance_shader_parameter("written",minf(1.,age*3.))

func finish_field() -> void:
	particles.field_kind=-1
	stream.visible=false
	if is_instance_valid(target_mark): target_mark.queue_free()
	target_mark=null
	if is_instance_valid(hand_seal): hand_seal.queue_free()
	hand_seal=null
	hand_light.visible=false
	plume=null
	heat=0
	heat_goal=0
	focus_light.visible=false

func sprout(point:Vector3,kind:int) -> bool:
	var cell:=Vector3i(roundi(point.x*1.5),kind,roundi(point.z*1.5))
	if sprouts.has(cell):
		sprouts[cell].hold=2.0
		return false
	if sprouts.size()>=12: sprouts.erase(sprouts.keys()[0])
	sprouts[cell]={"point":point,"age":0.,"hold":2.0,"kind":kind}
	return true

func melt(at:Vector3,radius:float) -> void:
	for key in sprouts.keys():
		if at.distance_squared_to(sprouts[key].point)<radius*radius: sprouts[key].hold=minf(0.,sprouts[key].hold)

func present_sprouts() -> void:
	for key in sprout_models.keys():
		if not sprouts.has(key):
			sprout_models[key].queue_free()
			sprout_models.erase(key)
	for key in sprouts:
		var state:Dictionary=sprouts[key]
		if not sprout_models.has(key):
			var model:=Form.new()
			add_child(model)
			model.build(state.kind)
			sprout_models[key]=model
		var form:Form=sprout_models[key]
		form.position=state.point+Vector3.UP*.67
		form.scale=Vector3.ONE*(1.6 if state.kind==1 else .90)
		# Hold the fully grown pose while a brush keeps feeding it, then thaw.
		var phase:=minf(state.age,1.38)+maxf(0.,-float(state.hold))*1.75
		form.animate(phase)
		if state.kind==3: form.scale*=maxf(.008,minf(state.age*2.,1.)*clampf(1.+state.hold,0,1))

func impact(point:Vector3,power:float,seed_:int,secondary:=false) -> void:
	var visual_scale:=Emission.FIELD_SCALE*power*(.45 if secondary else 1.)
	particles.blast_burst(point,visual_scale)
	impacts.append({"point":point,"power":power,"age":0.,"seed":seed_,"scale":visual_scale,"secondary":secondary})
	if impacts.size()>MAX_IMPACTS: impacts.pop_front()

func particle(pos:Vector3,size:Vector2,u:float,kind:float,seed_:float,hot:float) -> void:
	if count>=MAX_PARTICLES or u>=1.: return
	sprites.set_instance_transform(count,Transform3D(Basis.from_scale(Vector3(size.x,size.y,1)),pos))
	sprites.set_instance_custom_data(count,Color(u,kind,seed_,hot))
	count+=1

func present_blasts() -> void:
	var live:Dictionary={}
	var blaze:=0.
	var camera:=get_viewport().get_camera_3d()
	for event in impacts:
		var id:int=event.seed
		live[id]=true
		if not blast_models.has(id): blast_models[id]=Forms.blast_cloud(self,id)
		var cloud:=blast_models[id] as MeshInstance3D
		cloud.position=event.point
		Forms.blast_step(cloud,event.age,event.get("scale",Emission.FIELD_SCALE*event.power))
		if camera and not event.get("secondary",false):
			var distance:=camera.global_position.distance_to(cloud.global_position)
			var far:=clampf(1.-distance/95.,0,1)
			blaze=maxf(blaze,(1.1*exp(-event.age*.6)+.25*exp(-event.age*.2))*minf(1.,far*1.5))
	for overlay in glare:
		# A head-locked flash hides the scenery. In XR retain the spatial
		# cloud, impact light and contact particles only.
		overlay.visible=blaze>.025 and not get_viewport().transparent_bg and not camera is XRCamera3D
		overlay.set_instance_shader_parameter("blaze",minf(.47,blaze*.47))
	for id in blast_models.keys():
		if not live.has(id):
			blast_models[id].queue_free()
			blast_models.erase(id)

func present(pending:Array[Dictionary]) -> void:
	present_sprouts()
	count=0
	var live:Dictionary={}
	for shot in pending:
		if not shot.has("meteor_id"): continue
		var id:int=shot.meteor_id
		live[id]=true
		if not meteors.has(id):
			var root:=Node3D.new()
			add_child(root)
			var warning:=seal(root,1.55,Arts.EXPLOSION)
			warning.position=shot.floor+Vector3.UP*.075
			meteors[id]={"root":root,"body":meteor(root),"mark":warning}
		var view:Dictionary=meteors[id]
		var u:=clampf(1.-float(shot.remaining)/float(shot.duration),0,1)
		view.mark.rotation.y=u*.9
		view.body.visible=u>0.
		if u>0.:
			flight(view.body,shot.source,shot.end,u)
			var trail:Vector3=Vector3(shot.end).direction_to(shot.source)
			for k in 9:
				var noise_:Vector3=samples[(id+k)%64]
				var t:=fposmod(u*4.8+k/9.,1.)
				var at:Vector3=view.body.position+trail*(.45+t*(1.+u*4.3))
				at+=Vector3(noise_.x-.5,0,noise_.z-.5)*t*1.3
				particle(at,Vector2.ONE*(.3+t*.48),t,0. if k%3==0 else 1.,noise_.z,1.)
	for id in meteors.keys():
		if not live.has(id):
			meteors[id].root.queue_free()
			meteors.erase(id)
	present_blasts()
	sprites.visible_instance_count=count
	for i in contact_lights.size():
		var idx:=impacts.size()-1-i
		if idx<0:
			contact_lights[i].visible=false
			continue
		var hit:=impacts[idx]
		var age:float=hit.age
		var decay:=exp(-4.5*age)
		light_at(contact_lights[i],hit.point+Vector3.UP*(.72+age*.25),Color("#ff9445").lerp(Color("#ffdf9c"),decay),decay*hit.power*12.,8.2)

func advance(dt:float,pending:Array[Dictionary]) -> void:
	particles.step(dt)
	if impacts.is_empty() and meteors.is_empty() and pending.is_empty() and not is_instance_valid(plume) and sprouts.is_empty() and sprout_models.is_empty() and count==0: return
	heat=move_toward(heat,heat_goal,dt*4.8)
	for key in sprouts.keys():
		sprouts[key].age+=dt
		sprouts[key].hold-=dt
		if sprouts[key].hold<=-1.: sprouts.erase(key)
	for i in range(impacts.size()-1,-1,-1):
		impacts[i].age+=dt
		if impacts[i].age>=DURATION: impacts.remove_at(i)
	present(pending)

func restore(saved:Array,pending:Array[Dictionary],patches:Dictionary={}) -> void:
	sprouts=patches.duplicate(true)
	impacts.assign(saved.duplicate(true))
	present(pending)
