extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
## Copy an already shaded density field, not a fixed backdrop, into the native volume texture.
func _initialize() -> void:
	var path:=OS.get_environment("AINCRAD_BAKE")
	if path.is_empty():path="res://build/sky100/game"
	var file:=FileAccess.open(path.path_join("sky.rgba"),FileAccess.READ)
	if file==null or file.get_length()!=256*256*100*4:
		push_error("No 3D light transport cache")
		quit(1)
		return
	var data:Array[Image]=[]
	for j in 100:
		data.append(Image.create_from_data(256,256,false,Image.FORMAT_RGBA8,file.get_buffer(256*256*4)))
	var vol:=ImageTexture3D.new()
	var error:=vol.create(Image.FORMAT_RGBA8,256,256,100,false,data)
	if error==OK:error=WriteAsset.compressed(vol,"res://art/world/aincrad/clouds.res")
	if error==OK:
		var source:=FileAccess.open(path.path_join("curl.rgba"),FileAccess.READ)
		if not source or source.get_length()!=64*64*64*4:
			push_error("Missing wind variation volume")
			quit(1)
			return
		var detail:=ImageTexture3D.new()
		data.clear()
		for j in 64:
			data.append(Image.create_from_data(64,64,false,Image.FORMAT_RGBA8,source.get_buffer(64*64*4)))
		error=detail.create(Image.FORMAT_RGBA8,64,64,64,false,data)
		if error==OK:error=WriteAsset.compressed(detail,"res://art/world/aincrad/vapour.res")
	print("Cloud volume ",error)
	quit(int(error!=OK))
