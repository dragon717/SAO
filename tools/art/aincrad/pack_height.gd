extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")

func _initialize() -> void:
	var source:=OS.get_environment("AINCRAD_BAKE")
	if source.is_empty():source="res://build/sky100/game"
	var raw:=FileAccess.get_file_as_bytes(source.path_join("floor.f32"))
	if raw.size()!=641*641*4:
		push_error("Unexpected size for the first floor")
		quit(1)
		return
	var surface:=Image.create_from_data(641,641,false,Image.FORMAT_RF,raw)
	var error:=WriteAsset.compressed(surface,"res://art/world/aincrad/contours.res")
	print("First floor elevation ",error)
	quit(int(error!=OK))

