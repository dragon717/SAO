extends Resource
## Runtime show settings. Direction vectors point *towards* the sun in Godot Y-up coordinates.
## Lighting energy is calibrated for the real-time renderer, not copied numerically from Blender watts.
@export_group("起始之城镇")
@export var town_ray:=Vector3(93.32,32.8,14.62)
@export var town_sun:=Color("#ffe0bc")
@export var town_energy:=1.24
@export var town_fill:=Color("#c2d9fc")
@export var town_ambient:=.48
@export var town_fog:=Color("#bdd0e4")
@export var town_density:=.00156
@export var town_exposure:=.95

@export_group("东街市集")
@export var market_position:=Vector3(65.9,2.48,337.94)
@export var market_color:=Color("#ffc379")
@export var market_luminance:=2.41
@export var lime_position:=Vector3(66.9,2.54,334.9)
@export var lime_color:=Color("#ffdda6")
@export var lime_bounce:=1.43
@export var aperture_position:=Vector3(63.24,3.7,334.384)
@export var aperture_color:=Color("#bad5ff")
@export var aperture_light:=.776
@export var awning_range:=4.41

@export_group("第一层旷野")
@export var field_ray:=Vector3(91.8,32.5,20.8)
@export var field_sun:=Color("#ffe4bd")
@export var field_energy:=1.34
@export var field_fill:=Color("#c4daef")
@export var field_ambient:=.473
@export var field_fog:=Color("#c0d4df")
@export var field_density:=.00121
@export var field_exposure:=.991

@export_group("云海外景")
@export var exterior_ray:=Vector3(74.05,32.8,-58.494)
@export var exterior_sun:=Color("#ffdaa9")
@export var exterior_energy:=2.67
@export var exterior_fill:=Color("#ccd7e8")
@export var exterior_ambient:=.78
@export var exterior_fog:=Color("#c8d5e6")
@export var exterior_density:=.00072
@export var exterior_exposure:=.95
@export var cloud_extinction:=.234
@export var cloud_radius:=.723
@export var cloud_erosion:=.312
@export var cloud_light:=.817

@export_group("地表和构件")
@export_range(.0,1.4,.01) var plaster_weathering:=.91
@export_range(.25,1.65,.01) var stone_normal:=.86
@export_range(.25,1.65,.01) var paving_normal:=.792
@export_range(.0,1.,.01) var rain_patches:=.884
@export_range(.25,1.8,.01) var roughness_factor:=1.023
@export_range(.0,1.,.01) var wet_roughness:=.221
@export_range(.0,1.,.01) var canopy_light:=.21
@export_range(.0,1.,.01) var grass_light:=.174
@export_range(.0,2.,.01) var grass_breeze:=.84
@export_range(.0,3.,.01) var crystal_glow:=.942
@export_range(1.,2.5,.001) var crystal_ior:=1.576
@export var crystal_absorption:=Vector3(1.056,.271,.123)
@export var court_radiance:=2.36
@export_range(.0,2.,.01) var water_chop:=.884
@export var lake_reflection_steps:=96
@export var lake_depth_tolerance:=.422
@export var lake_screen_reflections:=true
@export var lake_mirror:=true
@export_range(.25,1.,.01) var lake_mirror_scale:=.58
@export var water_deep:=Color("#17383b")
@export var water_shoal:=Color("#786e50")

@export_group("节气和镜头")
@export var evening_ray:=Vector3(-62.,19.,42.)
@export var evening_sun:=Color("#ffb278")
@export var evening_fill:=Color("#d2c7f0")
@export var evening_fog:=Color("#e6b28b")
@export var evening_energy:=1.08
@export var white_level:=11.62
@export var print_contrast:=1.48
@export var mobile_contrast:=1.39
@export var ao_radius:=1.6
@export var ao_strength:=1.79
@export var shadows_pc:=102.
@export var shadows_mobile:=76.
@export var clip_pc:=1650.
@export var clip_xr:=1240.
@export var lod_pc:=1.28
@export var lod_mobile:=2.1
@export var cull_masonry:=true
@export_group("屋顶以上与墙面风化")
@export var aerial_range:=924.
@export var aerial_range_mobile:=735.
@export var aerial_shadow:=389.
@export var aerial_shadow_mobile:=254.
@export_range(.0,1.,.01) var firing_variance:=.81
@export_range(.0,1.,.01) var iron_runoff:=.73
@export_range(.0,1.,.01) var wall_damp:=.77

func map_weather(surface:ShaderMaterial,layers:Dictionary) -> void:
	surface.set_shader_parameter("roof_maps",Vector2i(layers.get("roof_slates_02",-1),layers.get("clay_roof_tiles_02",-1)))
	surface.set_shader_parameter("iron_map",layers.get("rusty_metal_02",-1))
	surface.set_shader_parameter("lime_maps",Vector4i(layers.get("rough_plaster_brick_04",-1),layers.get("medieval_blocks_02",-1),layers.get("medieval_blocks_03",-1),layers.get("old_stone_wall_02",-1)))
	surface.set_shader_parameter("aging",Vector3(firing_variance,iron_runoff,wall_damp))

func apply_material(surface:ShaderMaterial) -> void:
	match surface.shader.resource_path.get_file():
		"aincrad_surface.gdshader","aincrad_masonry.gdshader","aincrad_woven.gdshader":
			surface.set_shader_parameter("normal_scale",stone_normal)
			surface.set_shader_parameter("erosion",plaster_weathering)
			surface.set_shader_parameter("roughness_gain",roughness_factor)
			surface.set_shader_parameter("transmission",canopy_light)
			surface.set_shader_parameter("portal_gain",crystal_glow)
		"aincrad_prism.gdshader":
			surface.set_shader_parameter("portal_gain",crystal_glow)
			surface.set_shader_parameter("absorption",crystal_absorption)
			surface.set_shader_parameter("radiance_gain",court_radiance)
			surface.set_shader_parameter("index_of_refraction",crystal_ior)
		"aincrad_floor.gdshader":
			surface.set_shader_parameter("normal_scale",paving_normal)
			surface.set_shader_parameter("rain_patches",rain_patches)
			surface.set_shader_parameter("wet_roughness",wet_roughness)
		"aincrad_grass.gdshader":
			surface.set_shader_parameter("wind_gain",grass_breeze)
			surface.set_shader_parameter("backlight_gain",grass_light)
		"aincrad_water.gdshader":
			surface.set_shader_parameter("wind_chop",water_chop)
			surface.set_shader_parameter("deep",water_deep)
			surface.set_shader_parameter("shoal",water_shoal)
		"aincrad_air.gdshader":
			surface.set_shader_parameter("sunlight",exterior_ray.normalized())
			surface.set_shader_parameter("extinction",cloud_extinction)
			surface.set_shader_parameter("silver",cloud_radius)
			surface.set_shader_parameter("erosion",cloud_erosion)
			surface.set_shader_parameter("scatter_gain",cloud_light)

func north_gate(game,grounds:ShaderMaterial) -> void:
	for mat:ShaderMaterial in game.land.animated:
		match mat.shader.resource_path.get_file():
			"grass.gdshader","canopy.gdshader":
				mat.set_shader_parameter("first_floor_light",true)
			"meadow.gdshader":
				mat.set_shader_parameter("first_floor_light",true)
				mat.set_shader_parameter("soil_skin",grounds.get_shader_parameter("stone"))
				mat.set_shader_parameter("soil_bump",grounds.get_shader_parameter("relief"))
				mat.set_shader_parameter("pasture_layer",grounds.get_shader_parameter("grass"))
				mat.set_shader_parameter("trail_layer",grounds.get_shader_parameter("track"))
				mat.set_shader_parameter("relief_strength",paving_normal)

func stall(parent:Node3D,low:bool) -> void:
	# Match the three area-light targets in market.py, converted to Godot coordinates.
	var targets:=[Vector3(64.27,.99,337.296),Vector3(64.48,1.036,337.31),Vector3(64.25,1.24,337.3)]
	var index:=0
	for point in [market_position,lime_position,aperture_position]:
		var lamp:=SpotLight3D.new()
		lamp.name=["Canvas gap","Lime bounce","North fill"][index]
		lamp.position=point
		lamp.light_color=[market_color,lime_color,aperture_color][index]
		lamp.light_energy=[market_luminance,lime_bounce,aperture_light][index]
		lamp.light_size=.185 if index==0 else .49
		lamp.spot_range=awning_range*(1.42 if index==1 else 1.)
		lamp.spot_angle=[79.,79.,54.][index]
		lamp.spot_angle_attenuation=[.91,.72,1.7][index]
		lamp.basis=Basis.looking_at(targets[index]-point,Vector3.UP)
		lamp.spot_attenuation=1.13
		lamp.light_specular=[.67,.28,.183][index]
		lamp.shadow_enabled=index==0
		lamp.distance_fade_enabled=true
		lamp.distance_fade_begin=8.37 if low else 13.8
		lamp.distance_fade_length=6.1
		lamp.distance_fade_shadow=6.5
		parent.add_child(lamp)
		index+=1

func install(game,low:bool) -> void:
	game.player.camera.far=clip_pc
	game.vista.far=clip_pc
	if game.xr_active():game.xr.head.far=clip_xr
	game.sun.directional_shadow_max_distance=shadows_mobile if low else shadows_pc
	game.environment.reflected_light_source=Environment.REFLECTION_SOURCE_SKY
	game.environment.ssao_enabled=not low
	game.environment.ssao_radius=ao_radius
	game.environment.ssao_intensity=ao_strength
	game.environment.tonemap_mode=Environment.TONE_MAPPER_AGX
	game.environment.tonemap_agx_white=white_level
	game.environment.tonemap_agx_contrast=mobile_contrast if low else print_contrast
	game.get_viewport().mesh_lod_threshold=lod_mobile if low else lod_pc
	game.get_viewport().use_occlusion_culling=cull_masonry and not game.xr_active()

func reflections(game,area) -> void:
	var p:Vector3=game.player.position
	var at_water:=Rect2(42.,-3296.,3202.,2186.).has_point(Vector2(p.x,p.z))
	var available:bool=at_water and not area.mobile and not area.outside and game.paint_style==2 and not game.keep.cabin.aboard() and RenderingServer.get_current_rendering_method()=="forward_plus"
	var planar:bool=area.reflection.follow(game,area,lake_mirror and available,lake_mirror_scale)
	var active:bool=lake_screen_reflections and available and not planar
	if active==game.environment.ssr_enabled:return
	if active:
		game.environment.ssr_max_steps=lake_reflection_steps
		game.environment.ssr_depth_tolerance=lake_depth_tolerance
	game.environment.ssr_enabled=active

func daylight(game,area) -> void:
	var t:=smoothstep(.0,1.,game.flight.evening)
	# Blend only in the 160 m of open country beyond the north wall.
	var wild:=smoothstep(500.,660.,Vector2(game.player.position.x,game.player.position.z-534.).length())
	var outdoors:bool=area.outside
	var light:=town_sun.lerp(field_sun,wild)
	var ray:=town_ray.lerp(field_ray,wild).lerp(evening_ray,t)
	var fill:=town_fill.lerp(field_fill,wild)
	var fog:=town_fog.lerp(field_fog,wild)
	var energy:=lerpf(town_energy,field_energy,wild)
	var ambient:=lerpf(town_ambient,field_ambient,wild)
	var density:=lerpf(town_density,field_density,wild)
	var exposure:=lerpf(town_exposure,field_exposure,wild)
	if outdoors:
		ray=exterior_ray
		light=exterior_sun
		fill=exterior_fill
		fog=exterior_fog
		energy=exterior_energy
		ambient=exterior_ambient
		density=exterior_density
		exposure=exterior_exposure
	if game.picture.on("sun"):
		# Lower raking light with a cooler skylight. Preserve the evening transition.
		var dawn:=1.-t
		if not outdoors:
			ray=ray.lerp(Vector3(75.,36.,-38.),dawn*(1.-wild))
			light=light.lerp(Color("#ffd29b"),.72*dawn)
			energy*=1.+dawn*.34
			ambient*=1.-dawn*.115
			fill=fill.lerp(Color("#a3cffa"),.57*dawn)
			fog=fog.lerp(Color("#91bfee"),.53*dawn)
			density*=1.+.27*dawn
		else:
			fog=fog.lerp(Color("#8cb7e3"),.48*dawn)
			light=light.lerp(Color("#ffce8d"),.47*dawn)
			energy*=1.+.14*dawn
	if game.picture.on("grade"):exposure*=1.065
	game.sun.basis=Basis.looking_at(-ray,Vector3.UP)
	game.sun.light_color=light.lerp(evening_sun,t*.771)
	game.sun.light_energy=lerpf(energy,evening_energy if not outdoors else energy*.81,t)*(1.-.5*game.spell_shadow)
	game.sky_material.set_shader_parameter("floor_ray",ray.normalized())
	area.shallows.surface.set_shader_parameter("sunshine",ray.normalized())
	if area.beryl and not outdoors:
		area.beryl.set_shader_parameter("sunlight",ray.normalized())
		area.beryl.set_shader_parameter("daylight",Vector3.ONE.lerp(Vector3(.72,.323,.191),t)*(1.-.44*game.spell_shadow))
	game.environment.ambient_light_color=fill.lerp(evening_fill,t)
	game.environment.ambient_light_energy=ambient
	game.environment.fog_density=density
	if game.spell_shadow<=0.:game.environment.fog_light_color=fog.lerp(evening_fog,t)
	game.environment.tonemap_exposure=exposure

