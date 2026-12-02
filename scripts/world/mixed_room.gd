extends "res://scripts/world/sky_arena.gd"

var fallback_floor := StaticBody3D.new()
var receiver: MeshInstance3D

func generate() -> void:
	image.fill(Color.BLACK)
	texture=ImageTexture.create_from_image(image)
	var shape:=BoxShape3D.new()
	shape.size=Vector3(25,.08,25)
	var collider:=CollisionShape3D.new()
	collider.shape=shape
	collider.position.y=-.04
	fallback_floor.add_child(collider)
	add_child(fallback_floor)
	var floor_mesh:=PlaneMesh.new()
	floor_mesh.size=Vector2(25,25)
	var material:=ShaderMaterial.new()
	material.shader=preload("res://shaders/contact_shadow.gdshader")
	receiver=Art.model(self,floor_mesh,Vector3.UP*.002,material)
	receiver.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
