extends SceneTree
## Export measured gameplay anchors and the inner 128 x 96 m of hand-authored terrain.
## The rest of the disc uses contours.res and the same NW / SE split as the game.
const Geo=preload("res://scripts/world/aincrad/geography.gd")
const Land=preload("res://scripts/world/landscape.gd")

func numbers(point:Vector3) -> Array:
	return [point.x,point.y,point.z]

func _initialize() -> void:
	call_deferred("measure")

func measure() -> void:
	var path:=OS.get_environment("AINCRAD_MEASURE")
	assert(not path.is_empty())
	var scene:String=ProjectSettings.get_setting("application/run/main_scene")
	assert(scene=="res://scenes/Aincrad.tscn")
	assert(change_scene_to_file(scene)==OK)
	await scene_changed
	var game=current_scene
	game.sound.muted=true
	await physics_frame
	var floor_set=game.aincrad
	var entries:Array=[]
	for post:Dictionary in floor_set.posts:
		entries.append({"title":post.label,"base":numbers(post.base),"destination":numbers(post.target),
			"yaw":post.yaw,"pitch":post.pitch,"node":str(post.marker.name)})
	var center_values:=[]
	for z in range(-64,33):
		for x in range(-64,65):
			center_values.append(roundi(Land.height_at(x,z)*1000.))
	var structures:={}
	for stage:Node in [floor_set.town,floor_set.country,floor_set.disc]:
		var totals:Dictionary={}
		for attr in stage.get_meta_list():
			if attr=="layers":continue
			totals[str(attr)]=stage.get_meta(attr)
		structures[stage.name]=totals
	var reference:={
		"version":Engine.get_version_info().string,
		"main_scene":scene,"posts":entries,"day_roost":numbers(floor_set.PERCH),
		"city_origin":numbers(Geo.START),"tower_origin":numbers(Geo.OUTSIDE),
		"first_load":numbers(floor_set.PLAZA),"travellers":game.guests.actors.size(),
		"gate_height_mm":center_values,"structure":structures,
		"landmarks":{"转移门广场":numbers(Geo.START),"黑铁宫":numbers(Geo.PALACE),
			"林间遗迹":numbers(Geo.ground(Geo.PASS)),"东北湖区":[Geo.LAKE.x,Geo.WATER,Geo.LAKE.y],
			"托尔巴纳":numbers(Geo.ground(Geo.MILL)),"迷宫区":numbers(Geo.MAZE)}}
	var f:=FileAccess.open(path,FileAccess.WRITE)
	assert(f!=null)
	f.store_string(JSON.stringify(reference,"",true,true))
	f.close()
	assert(len(entries)>=20 and Geo.RASTER.get_size()==Vector2i(641,641))
	print("SURVEY ",entries.size()," relief ",len(center_values)," visitors ",game.guests.actors.size())
	game.queue_free()
	for i in 6:await process_frame
	quit()

