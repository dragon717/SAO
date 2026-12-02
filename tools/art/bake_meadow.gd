extends SceneTree

# Run after changing the static terrain or vegetation generator.
func _initialize() -> void:
	call_deferred("bake")

func bake() -> void:
	var land:=preload("res://scripts/world/landscape.gd").new()
	root.add_child(land)
	land.generate_source()
	var scenery:=Node3D.new()
	scenery.name="WindwardScenery"
	root.add_child(scenery)
	for child in land.get_children():
		child.reparent(scenery,false)
	for node in scenery.find_children("*","",true,false):
		node.owner=scenery
		if node is GeometryInstance3D and node.material_override is ShaderMaterial:
			node.material_override.resource_local_to_scene=true
	scenery.set_meta("rng_state",land.rng.state)
	var packed:=PackedScene.new()
	var err:=packed.pack(scenery)
	if err==OK: err=ResourceSaver.save(packed,"res://art/world/windward-scenery.scn",ResourceSaver.FLAG_COMPRESS)
	scenery.free()
	land.free()
	print("Meadow bake result ",err)
	quit(0 if err==OK else 1)
