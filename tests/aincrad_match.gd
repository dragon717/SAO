extends SceneTree
## Same sensor and centre-of-shutter pose as Blender. No camera shake, viewport art
## substitution or photo filters. Keep live scenery, characters and environmental lighting.
const SETUP:="res://tools/art/aincrad/views.json"
var folder:String
var game
var sensor:=Camera3D.new()
var report:Array=[]

func _initialize() -> void:
	call_deferred("capture")

func triple(values:Array) -> Vector3:
	return Vector3(values[0],values[1],values[2])

func numbers(value:Variant) -> Variant:
	if value is Vector2i:return [value.x,value.y]
	if value is Vector4i:return [value.x,value.y,value.z,value.w]
	if value is Vector3:return [value.x,value.y,value.z]
	if value is Color:return [value.r,value.g,value.b,value.a]
	return value

func record() -> Dictionary:
	var env:Environment=game.environment
	var sun:DirectionalLight3D=game.sun
	return {"position":numbers(sensor.global_position),"right":numbers(sensor.global_basis.x),
		"up":numbers(sensor.global_basis.y),"back":numbers(sensor.global_basis.z),"vfov_deg":sensor.fov,
		"near":sensor.near,"far":sensor.far,"ray":numbers(sun.global_basis.z),
		"key":numbers(sun.light_color),"key_energy":sun.light_energy,
		"shadows":sun.shadow_enabled,"shadow_max_m":sun.directional_shadow_max_distance,
		"fill":numbers(env.ambient_light_color),"ambient":env.ambient_light_energy,
		"fog":numbers(env.fog_light_color),"density":env.fog_density,"fog_enabled":env.fog_enabled,
		"ssao":env.ssao_enabled,"ao_radius":env.ssao_radius,"ao_strength":env.ssao_intensity,
		"exposure":env.tonemap_exposure,"tonemapper":env.tonemap_mode,"agx_white":env.tonemap_agx_white,
		"agx_contrast":env.tonemap_agx_contrast,"hdr_2d":root.use_hdr_2d,
		"lod_pixels":root.mesh_lod_threshold,"clock":game.land.weather_time,
		"planar_reflection":game.aincrad.reflection.enabled,"ssr":env.ssr_enabled,"ssr_steps":env.ssr_max_steps,"ssr_depth_tolerance":env.ssr_depth_tolerance,
		"occlusion_culling":root.use_occlusion_culling,"shadow_blur":sun.shadow_blur,
		"practical_lights":local_lamps()}

func local_lamps() -> Array:
	var active:Array=[]
	for fixture:Node in game.aincrad.town.get_children():
		if fixture is SpotLight3D:
			active.append({"name":fixture.name,"position":numbers(fixture.global_position),
				"color":numbers(fixture.light_color),"energy":fixture.light_energy,"specular":fixture.light_specular,
				"size":fixture.light_size,"attenuation":fixture.spot_attenuation,"range":fixture.spot_range,
				"direction":numbers(-fixture.global_basis.z),"half_angle":fixture.spot_angle,
				"shadow":fixture.shadow_enabled,"fade_from":fixture.distance_fade_begin})
	return active

func look_snapshot() -> Dictionary:
	var found:Dictionary={}
	var res:Resource=game.aincrad.LOOK
	for property in res.get_property_list():
		if int(property.usage)&PROPERTY_USAGE_SCRIPT_VARIABLE and int(property.usage)&PROPERTY_USAGE_STORAGE:
			found[str(property.name)]=numbers(res.get(property.name))
	return found

func materials() -> Array:
	var active:Array=[]
	var set_pieces=game.aincrad
	var mats:Array=set_pieces.environment_parts.duplicate()
	mats.append_array(set_pieces.pasture.grass)
	if set_pieces.observation.air:mats.append(set_pieces.observation.air)
	for surface:ShaderMaterial in mats:
		var entry:={"shader":surface.shader.resource_path,"uniforms":{}}
		for uniform:Dictionary in surface.shader.get_shader_uniform_list():
			var key:String=uniform.name
			var value:Variant=surface.get_shader_parameter(key)
			if value is Resource or value is PackedVector4Array or value==null:continue
			if value is Vector4:value=[value.x,value.y,value.z,value.w]
			entry.uniforms[key]=numbers(value)
		active.append(entry)
	return active

func write_json(filename:String,data:Variant) -> void:
	var f:=FileAccess.open(folder.path_join(filename),FileAccess.WRITE)
	assert(f!=null)
	f.store_string(JSON.stringify(data,"\t",true,true))
	f.close()

func mean_difference(a:Image,b:Image) -> float:
	# Subpixel motion and shadow dithering can change isolated bytes in a frozen view.
	var total:=0.
	var count:=0
	for y in range(0,a.get_height(),4):
		for x in range(0,a.get_width(),4):
			var diff:=a.get_pixel(x,y)-b.get_pixel(x,y)
			total+=absf(diff.r)+absf(diff.g)+absf(diff.b)
			count+=3
	return 255.*total/count

func check_stall(image:Image) -> void:
	# Keep the pose, direct lamps and material response fixed. Isolate diffuse bounce,
	# then remove the visibility term too. Restore before shooting the next view.
	var mats:Array=game.aincrad.stall_surfaces
	assert(not mats.is_empty())
	var fill:Vector3=mats[0].get_shader_parameter("stall_fill")
	assert(fill.x>0.)
	var previous:=image
	for trial in [Vector3.ZERO,-Vector3.ONE,fill]:
		for mat:ShaderMaterial in mats:mat.set_shader_parameter("stall_fill",trial)
		for n in 3:await process_frame
		await RenderingServer.frame_post_draw
		var shot:=root.get_texture().get_image()
		if trial==fill:
			var delta:=mean_difference(shot,image)
			print("Stall restored MAE ",delta)
			if delta>.05:push_error("The restored market view changed")
			return
		var change:=mean_difference(shot,previous)
		print("Stall change MAE ",change)
		if change<.08:push_error("No visible change in stall transport")
		var label:="no-bounce" if trial==Vector3.ZERO else "no-volume"
		assert(shot.save_png(folder.path_join("0631-"+label+".png"))==OK)
		previous=shot

func capture() -> void:
	folder=OS.get_environment("SAO_SHOTS")
	assert(not folder.is_empty())
	var data:Array=JSON.parse_string(FileAccess.get_file_as_string(SETUP))
	var mask:=OS.get_environment("SAO_SUBJECTS").split(",",false)
	var main:String=ProjectSettings.get_setting("application/run/main_scene")
	assert(main=="res://scenes/Aincrad.tscn" and change_scene_to_file(main)==OK)
	await scene_changed
	game=current_scene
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
	game.add_child(sensor)
	sensor.near=.02
	sensor.far=game.aincrad.LOOK.clip_pc
	sensor.current=true
	var set_pieces=game.aincrad
	for item:Dictionary in data:
		var f:=int(item.frame)
		if not mask.is_empty() and not str(f) in mask:continue
		var right:=triple(item.game_right)
		var up:=triple(item.game_up)
		var back:=triple(item.game_back)
		var pos:=triple(item.game_position)
		sensor.global_transform=Transform3D(Basis(right,up,back).orthonormalized(),pos)
		sensor.fov=item.vfov_deg
		game.player.position=pos-Vector3.UP*1.56
		game.land.weather_time=item.world_s
		game.land.advance_weather(0.,1.)
		set_pieces.set_region(game)
		if set_pieces.outside:
			set_pieces.observation.get_node("Upper").visible=false
			set_pieces.observation.get_node("Lower").visible=false
		set_pieces.weather(game)
		for n in 3:await process_frame
		await RenderingServer.frame_post_draw
		assert(sensor.is_current())
		var live:=record()
		live["frame"]=f
		live["outside"]=set_pieces.outside
		live["above_town"]=set_pieces.over_town
		live["calls"]=RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)
		live["primitives"]=RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME)
		assert(sensor.global_position.distance_to(pos)<.002)
		assert((sensor.global_basis.z-back).length()<.00001)
		assert(absf(sensor.fov-item.vfov_deg)<.001)
		assert((f>=1621)==set_pieces.outside)
		var image:=root.get_texture().get_image()
		var name:="%04d.png"%f
		assert(image.save_png(folder.path_join(name))==OK)
		print("MATCH ",name,"   ",pos,"  vertical ",sensor.fov,"  ",live.calls," draws")
		if f==631 and OS.get_environment("SAO_CHECK_STALL")=="1":await check_stall(image)
		report.append(live)
	assert(not report.is_empty())
	if not mask.is_empty():assert(report.size()==mask.size(),"Unknown reference frame")
	write_json("observed.json",{"method":RenderingServer.get_current_rendering_method(),
		"godot":Engine.get_version_info().string,"frames":report,"materials":materials(),
		"texture_indices":game.aincrad.town.get_meta("layers"),"resource_values":look_snapshot()})
	game.queue_free()
	for i in 6:await process_frame
	print("Aincrad calibration complete ",report.size())
	quit()

