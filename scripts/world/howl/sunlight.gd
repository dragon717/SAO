extends RefCounted
## A single, world-space sun for the voyage. No quest, camera, terrain or
## saved clock is changed. Its altitude and azimuth only evolve in flight.
const UP:=Vector3.UP
const SUNLIT_MATERIALS=[
	preload("res://shaders/highlands.gdshader"),preload("res://shaders/water.gdshader"),
	preload("res://shaders/meadow.gdshader"),preload("res://shaders/grass.gdshader"),
	preload("res://shaders/canopy.gdshader")]
var outdoors:Array[ShaderMaterial]=[]
var voyage:=0.
var stay:=0.
var late:=0.
var night:=0.
var onboard:=0.
var initialized:=false
var exterior:MeshInstance3D
var flare:=ShaderMaterial.new()
var saved:Dictionary={}
var old_sun:Dictionary={}
var last_light:=Vector3.ZERO
var dusk:=0.
var strength:=0.
var cloud:=1.
var active:=false
var desktop:=false
const SUN_KEYS=[
	"directional_shadow_max_distance", "directional_shadow_mode",
	"directional_shadow_split_1", "directional_shadow_split_2", "directional_shadow_split_3",
	"directional_shadow_blend_splits", "shadow_bias", "shadow_normal_bias", "shadow_blur",
	"light_angular_distance", "light_volumetric_fog_energy"
]
const ENV_KEYS=[
	"tonemap_mode", "tonemap_exposure", "tonemap_white", "glow_enabled", "glow_strength",
	"glow_intensity", "glow_bloom", "glow_blend_mode", "glow_hdr_threshold",
	"glow_hdr_scale", "glow_hdr_luminance_cap", "adjustment_enabled",
	"adjustment_brightness", "adjustment_saturation", "adjustment_contrast",
	"adjustment_color_correction", "ssao_enabled", "ssao_radius", "ssao_intensity",
	"ssao_power", "ssao_detail", "ssao_light_affect", "fog_sun_scatter", "fog_light_energy",
	"fog_height_density", "fog_height", "fog_sky_affect", "volumetric_fog_enabled",
	"volumetric_fog_length", "volumetric_fog_density", "volumetric_fog_albedo",
	"volumetric_fog_emission", "volumetric_fog_anisotropy", "volumetric_fog_ambient_inject",
	"volumetric_fog_sky_affect", "volumetric_fog_detail_spread",
	"volumetric_fog_temporal_reprojection_enabled"
]

func advance(game,dt:float):
	var home=game.keep.cabin
	if home.aboard():
		onboard=minf(1.,onboard+dt*.56)
		if home.inside():
			stay+=dt
			if dusk>.976:late=minf(93.,late+dt)
		if home.inside() and game.keep.flight.height>3.:
			voyage=minf(65.,voyage+dt)
	else:
		onboard=maxf(0.,onboard-dt*.53)
		if onboard==0.:
			voyage=0.
			stay=0.
			late=0.

func _setup(game):
	var env:Environment=game.environment
	var sun:DirectionalLight3D=game.sun
	for material in game.land.animated:
		if material.shader in SUNLIT_MATERIALS:outdoors.append(material)
	for prop in SUN_KEYS:old_sun[prop]=sun.get(prop)
	for prop in ENV_KEYS:saved[prop]=env.get(prop)
	desktop=RenderingServer.get_current_rendering_method()=="forward_plus" and not game.xr_active()
	# Four cascades hold the nearby stile and mullion shadows as the
	# background passes by. The far plane is still the normal world lens.
	sun.directional_shadow_mode=DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS if desktop else DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	sun.directional_shadow_max_distance=61.
	sun.directional_shadow_split_1=.116 if desktop else .251
	sun.directional_shadow_split_2=.276
	sun.directional_shadow_split_3=.566
	sun.directional_shadow_blend_splits=true
	sun.shadow_bias=.037
	sun.shadow_normal_bias=.69
	sun.shadow_blur=1.29
	sun.light_angular_distance=.68 if desktop else .0
	sun.light_volumetric_fog_energy=3.4
	env.tonemap_mode=Environment.TONE_MAPPER_AGX
	env.tonemap_exposure=1.06
	env.tonemap_white=6.42
	env.glow_enabled=desktop
	env.glow_blend_mode=Environment.GLOW_BLEND_MODE_ADDITIVE
	env.glow_intensity=.289
	env.glow_strength=.956
	env.glow_bloom=.019
	env.glow_hdr_threshold=.993
	env.glow_hdr_scale=.69
	env.glow_hdr_luminance_cap=5.8
	env.adjustment_color_correction=null
	env.adjustment_enabled=not game.xr_active()
	env.adjustment_saturation=1.261
	env.adjustment_contrast=1.038
	env.adjustment_brightness=1.024
	env.ssao_enabled=desktop
	env.ssao_radius=.428
	env.ssao_intensity=2.214
	env.ssao_power=1.354
	env.ssao_detail=.61
	env.ssao_light_affect=.39
	env.volumetric_fog_density=0.
	env.volumetric_fog_anisotropy=.274
	env.volumetric_fog_length=18.4
	env.volumetric_fog_sky_affect=0.
	env.volumetric_fog_ambient_inject=.107
	env.volumetric_fog_detail_spread=1.48
	env.volumetric_fog_temporal_reprojection_enabled=false
	env.fog_sun_scatter=.014
	env.fog_light_energy=.966
	env.fog_sky_affect=.016
	initialized=true

func release(game):
	stay=0.
	late=0.
	night=0.
	voyage=0.
	onboard=0.
	restore_style(game)

# A palette switch rebinds environment settings but leaves the flight
# clock intact. Only leaving, resetting or stepping off ends a voyage.
func restore_style(game):
	if not initialized:return
	for prop in SUN_KEYS:game.sun.set(prop,old_sun[prop])
	for prop in ENV_KEYS:game.environment.set(prop,saved[prop])
	game.sky_material.set_shader_parameter("voyage",0.)
	game.keep.hull.enamel.set_shader_parameter("voyage",0.)
	for m:ShaderMaterial in [game.keep.hull.enamel,game.keep.hull.works.brass,game.keep.cabin.seam.outer.pigment]:
		m.set_shader_parameter("house_air",Vector3(game.flight.evening,.0,game.rite.rain))
		m.set_shader_parameter("house_sun",Vector4(game.sun.global_basis.z.x,game.sun.global_basis.z.y,game.sun.global_basis.z.z,1.))
	if game.paint_style!=1:game.sun.rotation_degrees=Vector3(-49,-37,0)
	if exterior:exterior.hide()
	initialized=false
	active=false
	dusk=0.
	strength=0.
	cloud=1.
	for material in outdoors:material.set_shader_parameter("voyage_light",Vector4(0.,1.,0.,-1.))
	outdoors.clear()
	saved.clear()
	old_sun.clear()

func apply(game):
	var k=game.keep
	var home=k.cabin
	var enabled:bool=game.place=="meadow" and (game.paint_style==1 or home.active() or onboard>.0 or k.engaged())
	if not enabled:
		release(game)
		return
	if not initialized:_setup(game)
	var env:Environment=game.environment
	var sun:DirectionalLight3D=game.sun
	var sky:ShaderMaterial=game.sky_material
	var rain:float=game.rite.rain
	var stall:float=game.spell_shadow
	var t:float=game.land.weather_time
	var passage:=smoothstep(.0,1.,onboard)
	dusk=maxf(smoothstep(0.,1.,game.flight.evening),maxf(smoothstep(9.,53.5,voyage),smoothstep(113.,204.,stay))*passage)
	night=smoothstep(39.,79.,late)*passage
	var altitude:=lerpf(.242,.109,dusk)
	var azimuth:=lerpf(.077,-.813,dusk)+night*.124
	altitude=lerpf(altitude,.423,night)
	var ray:=Vector3(sin(azimuth),tan(altitude),-cos(azimuth)).normalized()
	sun.basis=Basis.looking_at(-ray,UP)
	last_light=sun.global_basis.z.normalized()
	cloud=1.-.34*smoothstep(.42,.98,.48*sin(t*.34+.07*k.origin.x)+.37*sin(t*.523-.095*k.origin.z)+.15)
	strength=(1.-rain*.83)*(1.-stall*.61)*cloud*(1.-night*.81)
	active=true
	var key:=Vector4(last_light.x,last_light.y,last_light.z,strength)
	for material in outdoors:
		material.set_shader_parameter("voyage_light",key)
		material.set_shader_parameter("voyage_weather",Vector2(t,dusk))
	sun.light_color=Color("#ffe8ca").lerp(Color("#ffba88"),dusk).lerp(Color("#b1c8ed"),night)
	sun.light_energy=lerpf(2.42,2.18,dusk)*strength
	env.volumetric_fog_enabled=desktop and home.passage
	env.ambient_light_color=Color("#c8d8e6").lerp(Color("#bcb4cf"),dusk).lerp(Color("#6878a4"),night)
	env.ambient_light_energy=lerpf(.797,.601,dusk)+.16*rain-.344*night
	env.fog_density=lerpf(.022,.00193+.00098*dusk+.006*rain,smoothstep(0.,1.,game.flight.opening))
	if stall<.001:env.fog_light_color=Color("#93caff").lerp(Color("#937cc4"),dusk).lerp(Color("#a6b5d5"),rain).lerp(Color("#283267"),night)
	sky.set_shader_parameter("voyage",1.)
	sky.set_shader_parameter("day_rail",last_light)
	sky.set_shader_parameter("drift",t)
	sky.set_shader_parameter("sun_factor",strength)
	sky.set_shader_parameter("afterglow",dusk)
	sky.set_shader_parameter("midnight",night)
	sky.set_shader_parameter("rain_cover",rain)
	k.hull.enamel.set_shader_parameter("voyage",1.)
	k.hull.enamel.set_shader_parameter("sunset",dusk)
	k.hull.works.brass.set_shader_parameter("dusk",dusk)
	k.hull.enamel.set_shader_parameter("light_bearing",last_light)
	var air:=Vector3(dusk,night,rain)
	for m:ShaderMaterial in [k.hull.enamel,k.hull.works.brass,home.seam.outer.pigment]:
		m.set_shader_parameter("house_sun",key)
		m.set_shader_parameter("house_air",air)
	home.seam.outer.tone(dusk)
	if desktop and k.engaged() and not home.passage:
		if not exterior:
			exterior=preload("res://scripts/world/howl/atmosphere_room.gd").attach_optics(k,flare)
		exterior.show()
		flare.set_shader_parameter("sun_ray",last_light)
		flare.set_shader_parameter("day",strength)
		flare.set_shader_parameter("dusk",dusk)
	elif exterior:exterior.hide()
	if home.passage:home.space.illuminate(game,self)
