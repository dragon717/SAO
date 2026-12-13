extends SceneTree
func _initialize() -> void:
	call_deferred("bake")

func bake() -> void:
	if DisplayServer.get_name()=="headless":
		printerr("A graphics driver is required to store MultiMesh data")
		quit(1)
		return
	var forest:=preload("res://art/characters/forest_guest.glb").instantiate()
	var sphere:=SphereMesh.new()
	sphere.radial_segments=24
	sphere.rings=12
	for boar:bool in [false,true]:
		var source:Mesh=sphere if boar else forest.find_child("Breath",true,false).mesh
		var layers:=preload("res://scripts/world/fur_geometry.gd").make(source,boar)
		var bundle:=Node3D.new()
		bundle.name="Pelage"
		for i in layers.size():
			var n:=MultiMeshInstance3D.new()
			n.name=["Underfur","Guard","Rime","Embers"][i]
			n.multimesh=layers[i]
			n.visibility_range_end=[4.65,13.,8.,11.][i]
			n.visibility_range_end_margin=.22
			n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_DOUBLE_SIDED if i in [1,2] else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			n.extra_cull_margin=.32
			bundle.add_child(n)
			n.owner=bundle
			print(n.name," ",layers[i].instance_count)
		var scene:=PackedScene.new()
		var dest:="res://art/characters/"+("boar" if boar else "forest")+"-coat.scn"
		if scene.pack(bundle)!=OK or ResourceSaver.save(scene,dest,ResourceSaver.FLAG_COMPRESS)!=OK:
			quit(1)
			return
		bundle.free()
	forest.free()
	print("Coats baked")
	quit()
