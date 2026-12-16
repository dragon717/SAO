extends "res://scripts/meadow.gd"
## Keep combat, save history, controller/hand input and the other regions in the shared controller.
const FirstFloor=preload("res://scripts/world/aincrad/first_floor.gd")
const Picture=preload("res://scripts/world/aincrad/picture.gd")
var aincrad:=FirstFloor.new()
var orchestra:=preload("res://scripts/world/aincrad/orchestra.gd").new()
var picture:=Picture.new("" if "--review" in OS.get_cmdline_user_args() else "user://picture.cfg")

func apply_picture() -> void:
	if place=="meadow" and aincrad.is_inside_tree():
		aincrad.apply_picture(self)
		_meadow_light()

func _init() -> void:
	home_region="艾恩葛朗特"
	home_title="起始之城镇"
	trial_hint="到北门原野寻找青色水晶"
	trial_tour="先从广场转移到北门原野，再到青色水晶旁打开 Quest。"
	home_caption="Town of Beginnings"
	connect_label="连接世界"
	paint_style=2

func spawn_point() -> Vector3:
	if place=="meadow":return FirstFloor.PLAZA
	return super()

func _setup_elements() -> void:
	if place=="meadow" and not aincrad.is_inside_tree():
		land.add_child(aincrad)
		aincrad.populate(self)
		orchestra.install(sound.score)
	super()

func begin(present:=false) -> void:
	var first:=not was_started
	super(present)
	if first and place=="meadow" and mode=="play" and not present:
		note("中央水晶通往北门原野，西侧小石碑通往湖区与云海")

func local_prompt() -> String:
	if is_instance_valid(aincrad):
		if aincrad.near_swift(self):return "伸手接灯翎"
		var index:=aincrad.near_station(self)
		if index>=0:return "转移 · "+str(aincrad.posts[index].label)
	return super()

func local_action() -> bool:
	if is_instance_valid(aincrad) and aincrad.near_swift(self):
		flight.companion(false)
		flight.invite(self,true)
		return true
	if is_instance_valid(aincrad) and aincrad.transit(self,aincrad.near_station(self)):return true
	return super()

func travel_to(destination:String) -> bool:
	var departing:=place=="meadow"
	var result:=super(destination)
	if not result:return false
	if place=="meadow":
		player.max_extent=9800.
		FirstFloor.LOOK.install(self,aincrad.mobile)
		aincrad.apply_picture(self)
		aincrad.set_region(self)
	else:
		if place!="coast":player.max_extent=52.
		player.camera.far=245.
		if xr_active():xr.head.far=245.
		if departing:
			get_viewport().use_occlusion_culling=aincrad.saved_occlusion
			get_viewport().mesh_lod_threshold=aincrad.saved_lod
			environment.ssr_enabled=aincrad.saved_ssr
			environment.ssr_max_steps=aincrad.saved_steps
			environment.ssr_depth_tolerance=aincrad.saved_tolerance
			environment.tonemap_agx_white=aincrad.saved_agx.x
			environment.tonemap_agx_contrast=aincrad.saved_agx.y
			sun.directional_shadow_max_distance=aincrad.saved_shadows
			sun.rotation=aincrad.saved_orientation
		environment.tonemap_white=1.
		sky_material.set_shader_parameter("morning_light",false)
		sky_material.set_shader_parameter("floor_one",false)
		sky_material.set_shader_parameter("outer_shell",false)
	return true

func reset_meadow() -> void:
	super()
	if place=="meadow":
		aincrad.cooldown=.0
		aincrad.set_region(self)
		player.pitch=.071
		player.update_camera(0.)
		note("已回到转移门广场")

func _meadow_light() -> void:
	super()
	if place!="meadow" or not is_instance_valid(aincrad) or not aincrad.is_inside_tree():return
	aincrad.weather(self)
	FirstFloor.LOOK.reflections(self,aincrad)
	if keep.cabin.aboard():return
	if paint_style==2:FirstFloor.LOOK.daylight(self,aincrad)
	aincrad.update_fill(self)

func next_style() -> void:
	super()
	if place=="meadow":
		if paint_style==2:FirstFloor.LOOK.install(self,aincrad.mobile)
		apply_picture()

func _physics_process(dt:float) -> void:
	super(dt)
	if is_instance_valid(aincrad) and aincrad.is_inside_tree():
		aincrad.step(self,dt)
		orchestra.step(self,dt)

