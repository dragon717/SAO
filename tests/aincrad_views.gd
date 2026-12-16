extends SceneTree
## Capture the actual camera output after imports, not a stand-in view of the Blender scene.
var game
var output:String
var shots:=0
var camera:=Camera3D.new()

func _initialize() -> void:
	call_deferred("take")

func write_frame(tag:String) -> void:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	var im:=root.get_texture().get_image()
	assert(im.save_png(output.path_join(tag+".png"))==OK)
	shots+=1
	print("FLOOR_VIEW ",tag," ",im.get_size()," objects ",RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_OBJECTS_IN_FRAME)," triangles ",RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME)," draws ",RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME))

func view(tag:String,eye:Vector3,aim:Vector3,angle:=62.) -> void:
	camera.position=eye
	camera.look_at(aim)
	camera.fov=angle
	await write_frame(tag)

func take() -> void:
	output=OS.get_environment("SAO_SHOTS")
	assert(not output.is_empty())
	var scene:String=ProjectSettings.get_setting("application/run/main_scene")
	assert(scene=="res://scenes/Aincrad.tscn")
	assert(change_scene_to_file(scene)==OK)
	await scene_changed
	game=current_scene
	game.sound.muted=true
	await physics_frame
	print("FIRST FLOOR ",game.name," entries ",game.aincrad.town.get_meta("placements")," physics ",game.aincrad.town.get_meta("shapes"))
	# Freeze the title on a reproducible seed.
	game.flight.opening=1.
	game.land.advance_weather(0.,1.)
	game._meadow_light()
	await write_frame("00-title")
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	await write_frame("01-arrival")
	game.add_child(camera)
	camera.current=true
	camera.near=.055
	camera.far=1450.
	game.hud.visible=false
	await view("02-plaza",Vector3(5.3,2.3,350.5),Vector3(1.7,3.62,334.),47.)
	await view("03-palace",Vector3(-.97,1.89,283.),Vector3(0,23.99,214.),58.)
	await view("04-market",Vector3(69.8,1.68,333.7),Vector3(93.,4.2,334.),56.)
	await view("05-aerial",Vector3(-136.,74.,462.),Vector3(.0,6.,282.),61.)
	# The valley is already 1.11 m above the plaza datum here. Always start
	# from the sampled ground before adding the character's actual eye offset.
	var corner:=Vector2(1.74,19.7)
	var height:float=game.land.height_at(corner.x,corner.y)+game.player.eye.position.y
	await view("06-return",Vector3(corner.x,height,corner.y),Vector3(-4.5,3.6,10.5))
	await view("07-north",Vector3(-.11,1.61,49.6),Vector3(.59,2.5,21.7))
	await view("08-guest",Vector3(-2.29,1.47,346.23),Vector3(-3.75,1.1,343.06),47.)
	await view("08b-bird",Vector3(1.813,1.57,345.31),Vector3(2.151,1.411,344.56),39.)
	await view("09-waystones",Vector3(-6.12,1.9,348.6),Vector3(-12.,1.72,338.),58.)
	var w=game.aincrad
	camera.far=1640.
	camera.near=.051
	var index:=10
	for title in ["浅草坡","林间遗迹","东北湖畔","托尔巴纳","迷宫入口","云海仰望","百层俯瞰"]:
		for j in w.posts.size():
			var post:Dictionary=w.posts[j]
			if post.label!=title or post.base.z>400.:continue
			game.player.position=post.base+Vector3(1.,.08,0.)
			w.cooldown=0.
			assert(w.transit(game,j))
			await physics_frame
			camera.global_transform=game.player.camera.global_transform
			camera.fov=game.player.camera.fov
			await write_frame("%02d-station"%index)
			if title=="东北湖畔":
				await view("20-islets",Vector3(889.,18.,-1479.),Vector3(950.,4.,-1544.),52.)
			if title=="云海仰望":
				await view("21-below",Vector3(-48.,2.,3475.),Vector3(-5.,47.,3300.),57.)
			if title=="百层俯瞰":
				await view("22-above",Vector3(123.,169.79,3405.),Vector3(0.,63.,3300.),60.)
			index+=1
			break
	game.reset_meadow()
	camera.global_transform=game.player.camera.global_transform
	await write_frame("23-reset")
	# Outside the four movie clearings. The player and the observer use the same terrain.
	var stand:=Vector2(-1652.,-1685.)
	var base_y:float=game.aincrad.Geo.at(stand.x,stand.y)
	game.player.position=Vector3(stand.x+.4,base_y+1.41,stand.y+3.31)
	game.player.update_camera(.0)
	w.set_region(game)
	game.link.stop()
	game.hud.visible=false
	camera.current=true
	await view("24-forest",Vector3(stand.x+1.7,base_y+2.05,stand.y+6.4),Vector3(stand.x-1.8,base_y+3.82,stand.y-8.),61.)
	await view("25-western-ridge",Vector3(stand.x+14.3,base_y+39.,stand.y+83.4),Vector3(stand.x-19.,base_y+9.,stand.y-63.),47.)
	assert(camera.is_current())
	game.queue_free()
	for i in 7:await process_frame
	print("Aincrad views complete ",shots)
	quit()

