extends Node3D

const Art=preload("res://scripts/world/art.gd")
const ATLAS=preload("res://art/effects/sorcery-seals.png")
const SEAL=preload("res://shaders/sorcery_seal.gdshader")
const MAX_IMPACTS:=6
const MAX_PARTICLES:=320
const DURATION:=1.45
var impacts:Array[Dictionary]=[]
var meteors:Dictionary={}
var sprouts:Dictionary={}
var sprout_models:Dictionary={}
const Form=preload("res://scripts/gameplay/spell_form.gd")
var samples:Array[Vector3]=[]
var sprites:=MultiMesh.new()
var count:=0
var plume:Node3D
var wind_age:=0.
var heat:=0.
var heat_goal:=0.
var hand_light:=OmniLight3D.new()
var hand_seal:MeshInstance3D
var focus_light:=OmniLight3D.new()
var contact_lights:Array[OmniLight3D]=[]
var rock:=SphereMesh.new()
var rock_mat:=ShaderMaterial.new()
var streak:=CylinderMesh.new()
var streak_mat:=ShaderMaterial.new()
var seal_materials:Array[ShaderMaterial]=[]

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
	var particles:=ShaderMaterial.new()
	particles.shader=preload("res://shaders/sorcery_dust.gdshader")
	batch.custom_aabb=AABB(Vector3(-66,-12,-66),Vector3(132,62,132))
	batch.multimesh=sprites
	batch.material_override=particles
	batch.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(batch)
	rock.radial_segments=13
	rock.rings=6
	rock_mat.shader=preload("res://shaders/meteor_rock.gdshader")
	rock_mat.set_shader_parameter("strata",preload("res://art/world/meadow-surfaces.png"))
	streak.top_radius=0
	streak.bottom_radius=.40
	streak.height=1.
	streak.radial_segments=9
	streak.rings=0
	streak.cap_top=false
	streak.cap_bottom=false
	streak_mat.shader=preload("res://shaders/comet_tail.gdshader")
	for i in 4:
		var mat:=ShaderMaterial.new()
		mat.shader=SEAL
		mat.set_shader_parameter("atlas",ATLAS)
		mat.set_shader_parameter("tile",Vector2(i%2,i/2))
		seal_materials.append(mat)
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

func seal(parent:Node3D,radius:float,tile:int) -> MeshInstance3D:
	var plane:=PlaneMesh.new()
	plane.size=Vector2.ONE*radius*2.
	var mark:=Art.model(parent,plane,Vector3.ZERO,seal_materials[tile])
	mark.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return mark

func meteor(parent:Node3D,tail_scale:=1.) -> Node3D:
	var root:=Node3D.new()
	parent.add_child(root)
	var core:=Art.model(root,rock,Vector3.ZERO,rock_mat)
	core.scale=Vector3(1.29,1.48,1.22)
	for i in 4:
		var length_:=(4.5 if i==0 else 2.1+.63*i)*tail_scale
		var a:=i*2.399
		var tail:=Art.model(root,streak,Vector3(cos(a)*.16 if i else 0.,length_*.5,sin(a)*.16 if i else 0.),streak_mat)
		tail.scale=Vector3(.66 if i else 1.,length_,.66 if i else 1.)
		tail.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return root

func flight(body:Node3D,source:Vector3,end:Vector3,t:float) -> void:
	body.position=source.lerp(end,t*t)
	body.quaternion=Quaternion(Vector3.UP,end.direction_to(source))
	body.rotate_object_local(Vector3.UP,t*2.1)

func light_at(light:OmniLight3D,where:Vector3,color:Color,energy:float,radius:float) -> void:
	light.visible=energy>.015
	light.position=where
	light.light_color=color
	light.light_energy=energy
	light.omni_range=radius
	light.omni_attenuation=.86

func wind(field:Node3D,age:float,burning:bool) -> void:
	plume=field
	wind_age=age
	heat_goal=1. if burning else 0.
	var mist:=field.get_node("WindSkin") as MeshInstance3D
	mist.material_override.set_shader_parameter("phase",age)
	mist.material_override.set_shader_parameter("heat",heat)
	var color:=Color("#8cd8d9").lerp(Color("#ff7a27"),heat)
	light_at(focus_light,field.position+Vector3.UP*(1.7+sin(age*4.)*.3),color,1.9+heat*4.,6.5)

func charge(field:Node3D,age:float,anchor:Vector3,source:Vector3) -> void:
	var t:=clampf(age/1.65,0,1)
	var rings:=field.get_node("Rings")
	for i in rings.get_child_count():
		var ring:=rings.get_child(i) as MeshInstance3D
		ring.rotation.y=t*(1.4+i*.45)*(-1. if i%2 else 1.)
		ring.scale=Vector3.ONE*maxf(.01,smoothstep(i*.12,i*.12+.43,t))
	var body:=field.get_node("Omen") as Node3D
	body.visible=age>=1.03
	var p:=clampf((age-1.03)/.62,0,1)
	if body.visible: flight(body,field.to_local(source),field.to_local(anchor),p)
	var where:=body.global_position if body.visible else field.position+Vector3.UP*1.1
	light_at(focus_light,where,Color("#ffaf55"),1.+4.*t,6.8)

func channel(at:Vector3,color:Color,t:float,tile:int) -> void:
	if not is_instance_valid(hand_seal): hand_seal=seal(self,.36,tile)
	hand_seal.position=at
	hand_seal.rotation=Vector3(.91,t*2.1,-.23)
	hand_seal.scale=Vector3.ONE*(.24+.76*smoothstep(0.,.6,t))
	light_at(hand_light,at,color,(.60+.22*sin(t*8.))*(.3+minf(t,1.)),2.3)

func finish_field() -> void:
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
			model.build(state.kind,self)
			sprout_models[key]=model
		var form:Form=sprout_models[key]
		form.position=state.point+Vector3.UP*.67
		form.scale=Vector3.ONE*(1.6 if state.kind==1 else .90)
		# Hold the fully grown pose while a brush keeps feeding it, then thaw.
		var phase:=minf(state.age,1.38)+maxf(0.,-float(state.hold))*1.75
		form.animate(phase)
		if state.kind==3: form.scale*=maxf(.008,minf(state.age*2.,1.)*clampf(1.+state.hold,0,1))

func impact(point:Vector3,power:float,seed_:int,timber:bool) -> void:
	impacts.append({"point":point,"power":power,"age":0.,"seed":seed_,"wood":timber})
	if impacts.size()>MAX_IMPACTS: impacts.pop_front()

func particle(pos:Vector3,size:Vector2,u:float,kind:float,seed_:float,hot:float) -> void:
	if count>=MAX_PARTICLES or u>=1.: return
	sprites.set_instance_transform(count,Transform3D(Basis.from_scale(Vector3(size.x,size.y,1)),pos))
	sprites.set_instance_custom_data(count,Color(u,kind,seed_,hot))
	count+=1

func draw_impact(event:Dictionary) -> void:
	var age:float=event.age
	var power:float=event.power
	if age<.28:
		particle(event.point+Vector3.UP*.33,Vector2(2.4,2.)*power*(.6+age*3.),age/.28,1.,.44,1.)
	for i in 38:
		var rand_:Vector3=samples[(i+posmod(event.seed,64))%64]
		var angle:=TAU*rand_.x
		var radial:=Vector3(cos(angle),0,sin(angle))
		var pos:Vector3=event.point
		if i<16:
			var u:=age/(.87+.55*rand_.y)
			pos+=radial*(.22+u*(2.3+power*2.7)) + Vector3.UP*(.12+u*rand_.z*1.8)
			particle(pos,Vector2(1.15,.83)*(.35+u*2.5)*power,u,0.,rand_.z,.85 if event.wood else .4)
		else:
			var u:=age/(.48+rand_.y*.64)
			pos+=radial*age*(1.2+rand_.z*5.1)*power+Vector3.UP*(.12+(4.8+rand_.y*4.3)*age-6.8*age*age)
			particle(pos,Vector2(.12,.25)*(1.1-u*.48)*power,u,1.,rand_.z,1.)

func draw_wind() -> void:
	var strength:=smoothstep(.0,.7,wind_age)
	for i in 56:
		var r:=samples[i]
		var u:=fposmod(wind_age*(.39+r.y*.24)+r.x,1.)
		var a:=TAU*r.z+wind_age*(2.7+r.y)+u*3.
		var radius:float=lerpf(1.65,.49,smoothstep(0.,.30,u))+2.25*u
		var at:=plume.position+Vector3(cos(a)*radius,.12+u*7.4,sin(a)*radius)
		var ember:=heat>.18 and i%3==0
		var size:=Vector2(.19,.38) if ember else Vector2(1.8,1.3)*(.64+u*.92)
		particle(at,size*strength,u,1. if ember else 0.,r.y,heat)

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
			var warning:=seal(root,1.55,0)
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
	for event in impacts: draw_impact(event)
	if is_instance_valid(plume): draw_wind()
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
