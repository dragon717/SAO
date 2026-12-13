extends SubViewport

const Form=preload("res://scripts/gameplay/spell_form.gd")
const CELL:=128
var models:Array[Node3D]=[]
var elapsed:=0.

func build() -> void:
	size=Vector2i(3,4)*CELL
	transparent_bg=true
	world_3d=World3D.new()
	render_target_update_mode=SubViewport.UPDATE_DISABLED
	var camera:=Camera3D.new()
	add_child(camera)
	camera.projection=Camera3D.PROJECTION_ORTHOGONAL
	camera.size=7.2
	camera.position.z=6.
	camera.current=true
	var light:=DirectionalLight3D.new()
	light.rotation_degrees=Vector3(-35,14,0)
	add_child(light)
	var env:=Environment.new()
	env.background_mode=Environment.BG_COLOR
	env.tonemap_mode=Environment.TONE_MAPPER_FILMIC
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("#d8e8f3")
	env.ambient_light_energy=.76
	world_3d.environment=env
	for i in Form.Arts.LIST.size():
		var model:=Form.new()
		add_child(model)
		model.build(i)
		model.position=Vector3((i%3-1)*1.8,(1.5-i/3)*1.8,0.)
		model.rotation.x=.14
		models.append(model)

func step(dt:float,needed:bool) -> void:
	render_target_update_mode=SubViewport.UPDATE_ALWAYS if needed else SubViewport.UPDATE_DISABLED
	if not needed: return
	elapsed+=dt
	for model in models: model.animate(elapsed)
