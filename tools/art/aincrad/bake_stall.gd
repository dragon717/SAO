extends SceneTree
## RGB = square root of diffuse transport, A = visible sky. No sRGB conversion.
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
const SIZE:=Vector3i(48,24,36)

func _initialize() -> void:
	var folder:=OS.get_environment("AINCRAD_BAKE")
	if folder.is_empty():folder="res://build/sky100/game"
	var file:=FileAccess.open(folder.path_join("stall.rgba"),FileAccess.READ)
	var stride:=SIZE.x*SIZE.y*4
	if not file or file.get_length()!=stride*SIZE.z or DisplayServer.get_name()=="headless":
		push_error("Run stall_transport.py first and bake with a graphical renderer")
		quit(1)
		return
	var layers:Array[Image]=[]
	for z in SIZE.z:
		layers.append(Image.create_from_data(SIZE.x,SIZE.y,false,Image.FORMAT_RGBA8,file.get_buffer(stride)))
	var volume:=ImageTexture3D.new()
	var err:=volume.create(Image.FORMAT_RGBA8,SIZE.x,SIZE.y,SIZE.z,false,layers)
	if err==OK:err=WriteAsset.compressed(volume,"res://art/world/aincrad/stall_transport.res")
	print("Stall transport ",err)
	quit(int(err!=OK))
