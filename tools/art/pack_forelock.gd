extends SceneTree
## Store four linear visibility coefficients in one uncompressed texture.
## No sRGB conversion and no BC compression of the latent channels.
func _initialize() -> void:
	var path:=OS.get_environment("SAO_TRANSFER")
	if path.is_empty():
		printerr("Set SAO_TRANSFER to the training output folder")
		quit(1)
		return
	var record=JSON.parse_string(FileAccess.get_file_as_string(path.path_join("visibility.json")))
	if not record is Dictionary:
		quit(1)
		return
	var field:=FileAccess.get_file_as_bytes(path.path_join("visibility.u8"))
	var size:=int(record.atlas_width)
	if size*size*4!=field.size() or FileAccess.get_sha256(path.path_join("visibility.u8"))!=record.field_sha256:
		printerr("Wrong coefficient dimensions or hash")
		quit(1)
		return
	var img:=Image.create_from_data(size,size,false,Image.FORMAT_RGBA8,field)
	img.generate_mipmaps()
	var texture:=ImageTexture.create_from_image(img)
	var dest:="res://art/characters/forelock.res"
	var ok:=ResourceSaver.save(texture,dest)==OK
	var reloaded:=ResourceLoader.load(dest,"ImageTexture",ResourceLoader.CACHE_MODE_IGNORE) as ImageTexture
	ok=ok and reloaded!=null and reloaded.get_size()==Vector2(size,size)
	print("Visibility map ",size," pixels per edge and ",img.get_mipmap_count()," mips. Reload ",ok)
	quit(0 if ok else 1)
