extends Node3D
## This detached stage has two small physical walkways. 1 unit of the exterior model
## represents 100 m, exactly as in the Blender exterior scene. It is never seen from floor one.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const Art=preload("res://scripts/world/art.gd")
const TOWER:="res://art/world/aincrad/tower.scn"
const CLOUDS:="res://art/world/aincrad/clouds.res"
var castle:Node3D
var air:ShaderMaterial

static func structure(parent:Node3D,at:Vector3,factor:float)->Node3D:
	var model:Node3D=(load(TOWER) as PackedScene).instantiate()
	parent.add_child(model)
	model.position=at
	model.scale=Vector3.ONE*factor
	return model

func setup() -> void:
	name="Observation"
	visible=false
	for station in [Geo.BELOW,Geo.ABOVE]:_deck(station)

func open(mobile:bool) -> void:
	if castle==null:
		castle=structure(self,Geo.OUTSIDE,1.)
		air=ShaderMaterial.new()
		air.shader=preload("res://shaders/aincrad_air.gdshader")
		air.set_shader_parameter("origin",Geo.OUTSIDE)
		air.set_shader_parameter("mobile",mobile)
		air.set_shader_parameter("water",load(CLOUDS))
		air.set_shader_parameter("vapour",load("res://art/world/aincrad/vapour.res"))
		air.render_priority=-51
		var cover:=QuadMesh.new()
		cover.size=Vector2(2.,2.)
		var film:=Art.model(self,cover,Geo.OUTSIDE,air)
		film.name="Cloud sea"
		film.extra_cull_margin=1400.
		film.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		film.ignore_occlusion_culling=true
	visible=true

func _deck(at:Vector3) -> void:
	var pier:=StaticBody3D.new()
	pier.name="Upper" if at.y>0. else "Lower"
	add_child(pier)
	pier.position=Geo.deck_center(at)
	var stone:=Art.material(Color("#615f54"),.09)
	var bronze:=Art.material(Color("#9a6a43"),.74)
	var metal:=Art.material(Color("#404349"),.61)
	var face:=Geo.OUTSIDE-at
	var axis:=atan2(face.z,face.x)
	var r:=Geo.DECK_RADIUS
	pier.collision_mask=0
	var base:=CylinderShape3D.new()
	base.radius=r
	base.height=.84
	var edge:=CollisionShape3D.new()
	edge.shape=base
	edge.position.y=-.42
	pier.add_child(edge)
	Art.spindle(pier,Vector3.DOWN*.422,r,r-.53,.84,stone,64)
	Art.spindle(pier,Vector3.DOWN*.45,r+.03,r+.03,.053,bronze,64)
	Art.spindle(pier,Vector3.DOWN*1.71,r-.61,r*.57,1.85,metal,48)
	Art.spindle(pier,Vector3.DOWN*4.89,r*.56,.21,4.91,bronze,16)
	for i in 32:
		var a:=TAU*i/32.+axis
		var d:=Vector3(cos(a),0,sin(a))
		var p:=d*(r-.17)
		var q:=Vector3(cos(a+TAU/32.),0,sin(a+TAU/32.))*(r-.17)
		Art.rod(pier,d*1.62+Vector3.DOWN*.006,p+Vector3.DOWN*.006,.015,.025,bronze)
		Art.rod(pier,p+Vector3.UP*.119,q+Vector3.UP*.119,.12,.12,metal)
		if cos(a-axis)>.38:continue
		Art.spindle(pier,p+Vector3.UP*.539,.041,.096,1.07,metal)
		Art.rod(pier,p+Vector3.UP*1.06,q+Vector3.UP*1.06,.052,.052,bronze)
		Art.gem(pier,p+Vector3.UP*1.15,Vector3(.074,.128,.074),bronze)

func clock(t:float) -> void:
	if visible and air:air.set_shader_parameter("world_time",t)
