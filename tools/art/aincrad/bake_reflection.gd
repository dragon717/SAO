extends SceneTree
const WriteAsset=preload("res://tools/art/aincrad/write_asset.gd")
## Record the transfer square from the centre of the stone. The six faces are reused
## by the crystal only. Never substitute this resource for the player's live view.
const PATH:="res://art/world/aincrad/court_probe.res"
const DIRECTIONS:=[Vector3.RIGHT,Vector3.LEFT,Vector3.UP,Vector3.DOWN,Vector3.FORWARD,Vector3.BACK]
const UP:=[Vector3.UP,Vector3.UP,Vector3.BACK,Vector3.FORWARD,Vector3.UP,Vector3.UP]

func _initialize() -> void:
	call_deferred("paint")

func paint() -> void:
	assert(change_scene_to_file("res://scenes/Aincrad.tscn")==OK)
	await scene_changed
	var game=current_scene
	game.sound.muted=true
	await physics_frame
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	game.flight.evening=0.
	game.process_mode=Node.PROCESS_MODE_DISABLED
	game.hud.visible=false
	game.player.visible=false
	game.flight.visible=false
	game.land.weather_time=12.83
	game.land.advance_weather(0.,1.)
	game.aincrad.set_region(game)
	game.guests.visible=false
	for section in game.aincrad.posts:section.marker.visible=false
	var centre:Vector3=game.aincrad.Geo.START+Vector3.UP*3.37
	for element in game.aincrad.town.get_children():
		if element.get_meta("role","") in ["crystal","traveller"]:element.visible=false
	var camera:=Camera3D.new()
	game.add_child(camera)
	camera.current=true
	camera.fov=90.
	camera.near=.027
	camera.far=1640.
	camera.position=centre
	var faces:Array[Image]=[]
	for i in DIRECTIONS.size():
		camera.look_at(centre+DIRECTIONS[i],UP[i])
		for frame in 3:await process_frame
		await RenderingServer.frame_post_draw
		var im:=root.get_texture().get_image()
		var n:=im.get_height()
		assert(n>=512 and im.get_width()>=n)
		var face:=im.get_region(Rect2i((im.get_width()-n)/2,0,n,n))
		face.resize(512,512,Image.INTERPOLATE_LANCZOS)
		face.convert(Image.FORMAT_RGB8)
		assert(face.save_png(OS.get_environment("SAO_SHOTS").path_join("face%d.png"%i))==OK)
		assert(face.generate_mipmaps()==OK)
		faces.append(face)
	var map:=Texture2DArray.new()
	assert(map.create_from_images(faces)==OK)
	map.resource_name="广场 · 水晶反射"
	var result:=WriteAsset.compressed(map,PATH)
	assert(result==OK)
	print("Court probe ",result,"  ",map.get_width()," px • ",map.get_layers()," faces")
	game.queue_free()
	for k in 6:await process_frame
	quit()

