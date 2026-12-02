extends Node3D

const Model=preload("res://art/characters/field_swordsman.glb")
var skeleton: Skeleton3D
var armor: MeshInstance3D
var face: MeshInstance3D
var tree:=AnimationTree.new()
var clock:=0.
var idle_offset:=0.
var expressions: Dictionary={}

func build(guard:=false) -> void:
	var model:=Model.instantiate() as Node3D
	add_child(model)
	model.rotation.y=PI
	skeleton=model.get_node("AincradHumanoid/Skeleton3D")
	face=skeleton.get_node("Face")
	for i in face.mesh.get_surface_count():
		var original:=face.get_active_material(i) as StandardMaterial3D
		if original.resource_name=="Skin":
			var skin:=ShaderMaterial.new()
			skin.shader=preload("res://shaders/face.gdshader")
			skin.set_shader_parameter("skin",original.albedo_color)
			skin.set_shader_parameter("shadow_field",preload("res://art/characters/face_shadow.png"))
			face.set_surface_override_material(i,skin)
	armor=skeleton.get_node("Plate") as MeshInstance3D
	for i in armor.mesh.get_surface_count():
		var original:=armor.get_active_material(i) as StandardMaterial3D
		var metal:=ShaderMaterial.new()
		metal.shader=preload("res://shaders/plate.gdshader")
		metal.set_shader_parameter("alloy",original.albedo_color)
		armor.set_surface_override_material(i,metal)
	armor.set_instance_shader_parameter("heraldry",Color("#bf8445") if guard else Color("#507590"))
	armor.set_instance_shader_parameter("wear",.42 if guard else .12)
	var player:=model.get_node("AnimationPlayer") as AnimationPlayer
	player.get_animation("Idle").loop_mode=Animation.LOOP_LINEAR
	player.get_animation("Walk").loop_mode=Animation.LOOP_LINEAR
	var graph:=AnimationNodeBlendTree.new()
	player.get_animation("Invoke").loop_mode=Animation.LOOP_LINEAR
	for clip: String in ["Idle","Walk","Sword","Invoke"]:
		var node:=AnimationNodeAnimation.new()
		node.animation=clip
		graph.add_node(clip,node)
	graph.add_node("Locomotion",AnimationNodeBlend2.new())
	graph.connect_node("Locomotion",0,"Idle")
	graph.connect_node("Locomotion",1,"Walk")
	var upper:=AnimationNodeOneShot.new()
	upper.filter_enabled=true
	upper.fadein_time=.07
	upper.fadeout_time=.12
	var swing:=player.get_animation("Sword")
	for i in swing.get_track_count():
		var path:=swing.track_get_path(i)
		if not str(path).contains("Leg"): upper.set_filter_path(path,true)
	graph.add_node("SwordAction",upper)
	var casting:=AnimationNodeBlend2.new()
	casting.filter_enabled=true
	for i in swing.get_track_count():
		var path:=swing.track_get_path(i)
		if not str(path).contains("Leg"): casting.set_filter_path(path,true)
	graph.add_node("Invocation",casting)
	graph.connect_node("Invocation",0,"Locomotion")
	graph.connect_node("Invocation",1,"Invoke")
	graph.connect_node("SwordAction",0,"Invocation")
	graph.connect_node("SwordAction",1,"Sword")
	graph.connect_node("output",0,"SwordAction")
	model.add_child(tree)
	tree.anim_player=tree.get_path_to(player)
	tree.tree_root=graph
	tree.callback_mode_process=AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
	tree.active=true
	tree.advance(.01)
	if guard:
		idle_offset=1.8
		var hand:=socket("LeftLowerArm")
		var shield:=preload("res://scripts/world/art.gd").gem(hand,Vector3(0,.08,-.02),Vector3(.18,.27,.054),preload("res://scripts/world/art.gd").material(Color("#49697b"),.87),8)
		shield.rotation.z=.12

func socket(bone:String) -> BoneAttachment3D:
	var point:=BoneAttachment3D.new()
	skeleton.add_child(point)
	point.bone_name=bone
	return point

func swing() -> void:
	tree.set("parameters/SwordAction/request",AnimationNodeOneShot.ONE_SHOT_REQUEST_FIRE)

func set_expression(weights:Dictionary) -> void:
	for key in expressions:
		if not weights.has(key): face.set_blend_shape_value(face.find_blend_shape_by_name(key),0)
	expressions.clear()
	for name_ in weights:
		var index:=face.find_blend_shape_by_name(name_)
		if index<0: continue
		var weight:=clampf(float(weights[name_]),0,1)
		if str(name_).begins_with("cheek") or str(name_).begins_with("nose"): weight*=.4
		expressions[name_]=weight
		face.set_blend_shape_value(index,weight)

func animate(dt:float,speed:float,charge:=0.) -> void:
	clock+=dt
	tree.set("parameters/Locomotion/blend_amount",clampf(speed/4.,0,1))
	var current:float=tree.get("parameters/Invocation/blend_amount")
	tree.set("parameters/Invocation/blend_amount",move_toward(current,smoothstep(0.,.48,charge),dt*4.))
	tree.advance(dt)
	var blink:=maxf(0.,1.-absf(fmod(clock+idle_offset,3.67)-.09)/.09)
	for eye:String in ["eyeBlinkLeft","eyeBlinkRight"]:
		face.set_blend_shape_value(face.find_blend_shape_by_name(eye),maxf(blink,expressions.get(eye,0.)))
