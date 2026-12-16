extends Node3D
## Presentation layer only. A single accepted connection owns the visual
## sweep and audio. Neither can drive the player body or the tracked eyes.
var screen:=MeshInstance3D.new()
var glass:=ShaderMaterial.new()
var sound:=AudioStreamPlayer.new()
var words:=preload("res://scripts/world/field_words.gd").new()
var motes:=MultiMeshInstance3D.new()
var clock:=0.
var active:=false
var initial:=Transform3D.IDENTITY

func _ready() -> void:
	add_child(words)
	sound.stream=preload("res://art/sound/link_start.wav")
	sound.volume_db=-12.
	add_child(sound)
	var quad:=QuadMesh.new()
	quad.size=Vector2(2,2)
	screen.mesh=quad
	screen.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	screen.gi_mode=GeometryInstance3D.GI_MODE_DISABLED
	glass.shader=preload("res://shaders/link_start.gdshader")
	glass.render_priority=68
	screen.material_override=glass
	add_child(screen)
	RenderingServer.instance_set_ignore_culling(screen.get_instance(),true)
	var batch:=MultiMesh.new()
	batch.transform_format=MultiMesh.TRANSFORM_3D
	batch.mesh=preload("res://scripts/world/art.gd").gem_mesh(4)
	batch.instance_count=37
	batch.custom_aabb=AABB(Vector3(-6,-6,-8),Vector3(12,12,12))
	motes.multimesh=batch
	var shard:=StandardMaterial3D.new()
	shard.albedo_color=Color("#83eaff")
	shard.emission_enabled=true
	shard.emission=Color("#60d6ff")
	shard.emission_energy_multiplier=1.3
	motes.material_override=shard
	motes.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(motes)
	stop()

func view(game) -> Transform3D:
	return game.xr.head.global_transform if game.xr_active() else game.player.camera.global_transform

func open(game) -> void:
	stop()
	active=true
	clock=0.
	initial=view(game)
	motes.global_transform=initial
	glass.set_shader_parameter("entry",initial.basis)
	glass.set_shader_parameter("anchor",initial.origin)
	glass.set_shader_parameter("age",0.)
	screen.show()
	if not game.sound.muted:sound.play()

func stop() -> void:
	screen.hide()
	motes.hide()
	sound.stop()
	words.clear()
	active=false

func step(game,dt:float) -> void:
	if not active and not words.active:return
	if game.mode!="play" or game.time_stopped or game.held or game.rite.running():
		stop()
		return
	words.step(game,dt)
	if not active:return
	if game.sound.muted:sound.stop()
	if view(game).origin.distance_to(initial.origin)>.84:
		stop()
		return
	var before:=clock
	clock+=dt
	glass.set_shader_parameter("age",clock)
	if clock>=4.84:screen.hide()
	if before<4.26 and clock>=4.26:words.say(game.home_title,initial,3.25)
	if clock>=5.28:
		motes.hide()
		active=false
		return
	if clock<3.15:return
	motes.show()
	for i in motes.multimesh.instance_count:
		var t:=clampf((clock-3.16-.011*i)/1.69,0.,1.)
		var angle:=i*2.399963
		var from:=Vector3(cos(angle)*2.3,sin(angle)*1.39,-4.5-.8*sin(i))
		var p:=from.lerp(Vector3(cos(angle)*3.,sin(angle)*1.88+.5,-.97),t)
		var r:=(.016+.014*sin(i*4.6)**2)*sin(t*PI)
		var basis:=Basis(Vector3(.31,1.,.14).normalized(),angle+3.72*t)
		motes.multimesh.set_instance_transform(i,Transform3D(basis.scaled_local(Vector3(r,r*1.68,r)),p))
