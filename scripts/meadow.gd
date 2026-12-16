extends Node3D

const Landscape=preload("res://scripts/world/landscape.gd")
const Structures=preload("res://scripts/world/structures.gd")
const Player=preload("res://scripts/gameplay/player.gd")
const Arts=preload("res://scripts/gameplay/arts.gd")
const Effects=preload("res://scripts/gameplay/effects.gd")
const Sound=preload("res://scripts/gameplay/audio.gd")
const Interface=preload("res://scripts/ui/interface.gd")

const SkyArena=preload("res://scripts/world/sky_arena.gd")
const MixedRoom=preload("res://scripts/world/mixed_room.gd")
const Excursion=preload("res://scripts/world/excursion.gd")
const Coast=preload("res://scripts/world/coast/coast.gd")
const RAIL_SIGN:=Vector3(5.16,.0,-3.58)
var site:Excursion:
	get: return land as Excursion
var place := "meadow"
var home_title:="风见原野"
var home_region:="风见原野"
var trial_hint:="靠近青色水晶接受委托"
var trial_tour:="靠近青色水晶，打开 Quest 接受讨伐。"
var home_caption:="Windward Meadow"
var connect_label:="连接原野"
var sleeping_places := {}
var scene_root := Node3D.new()
var journal: Array[String] = []
var gear:=preload("res://scripts/gameplay/field_gear.gd").new()
var single_sword := false
var tutorial_return := "title"
var last_trial_phase := "idle"

const MeadowXR = preload("res://scripts/xr/meadow_xr.gd")
var xr: MeadowXR
var reset_return := "play"

const FieldTrial=preload("res://scripts/gameplay/field_trial.gd")
var trial:=FieldTrial.new()
var shrine_index:=0
var land:=Landscape.new()
var flight:=preload("res://scripts/gameplay/lantern_flight.gd").new()
var arrival:=preload("res://scripts/world/meadow_arrival.gd").new()
var link:=preload("res://scripts/world/world_link.gd").new()
var keep:=preload("res://scripts/world/howl/castle.gd").new()
var guests:=preload("res://scripts/world/visitors.gd").new()
const ElementLife=preload("res://scripts/gameplay/element_life.gd")
const Response=preload("res://scripts/world/material_response.gd")
var elements:ElementLife
var appearance:Response
var surface_mode:="surfels"
var paint_style:=0
const STYLES:=["手绘晴野","晴空映光","写实淡彩"]
var ruins:=Structures.new()
var player:=Player.new()
var fx:=Effects.new()
var dance:=preload("res://scripts/gameplay/blade_dance.gd").new()
var aqua:=preload("res://scripts/gameplay/water_spell.gd").new()
var cues:=preload("res://scripts/gameplay/direction.gd").new()
var rite:=preload("res://scripts/gameplay/sky_rite.gd").new()
var sound:=Sound.new()
var hud:=Interface.new()
var vista:=Camera3D.new()
var sun:=DirectionalLight3D.new()
var sky_material:=ShaderMaterial.new()
var environment:=Environment.new()
var spell_shadow:=0.
var time_motes:MultiMeshInstance3D
var time_hands:=.9
var time_glyph:Node3D
var mode:="title"
var slot:=Arts.FIRE
var held:=false
var charge:=0.
var tick:=0.
var fire_tick:=0.
var time_stopped:=false
var cleave_mode:=false
var drawing:=false
var line_start:=Vector2.ZERO
var line_end:=Vector2.ZERO
var field:Node3D
var meteor_plan:Array[Dictionary]=[]
var meteor_id:=0
var wind_burning:=false
var wind_direction:=Vector3.FORWARD
var wind_eye:=Vector3.ZERO
var wind_goal:=Vector3.ZERO
var field_anchor:=Vector3.ZERO
var pending:Array[Dictionary]=[]
var history:Array[Dictionary]=[]
var recording_clock:=0.
var rewind_clock:=0.
var rewind_did_step:=false
var initial_state: Dictionary
var status:=""
var status_time:=0.
var glass_time:=0.
var glass_vista:=Transform3D.IDENTITY
var loading_detail:="正在准备空间"
var was_started:=false
var time_before_cut:=false
var menu_drag := false
var menu_drag_y := 0.
var menu_drag_length:=0.
var menu_close_drag:=false
var menu_close_distance:=0.

var desktop_instance: TCPServer

func _ready() -> void:
	cues.load_settings()
	rite.projection=cues.profile.cloud
	dance.direction=cues.profile
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--sao-instance-port="):
			var port:=argument.trim_prefix("--sao-instance-port=").to_int()
			desktop_instance=TCPServer.new()
			if port<1024 or port>65535 or desktop_instance.listen(port,"127.0.0.1")!=OK:
				printerr("无法占用 SAO 桌面启动端口 ",port)
				set_physics_process(false)
				get_tree().quit(1)
				return
			if OS.has_feature("editor") and DisplayServer.get_name()!="headless":
				add_child(preload("res://scripts/ui/desktop_frame.gd").new(port))
			break
	_light()
	add_child(scene_root)
	add_child(fx)
	add_child(aqua)
	add_child(rite)
	add_child(player)
	player.position=spawn_point()
	player.build()
	add_child(dance)
	dance.setup(player.avatar)
	player.avatar.select(Arts.tint(slot),false)
	add_child(vista)
	vista.fov=60
	vista.far=260
	vista.position=Vector3(5.3,3.55,14.8)
	vista.look_at(Vector3(-1.2,2.9,-9.2))
	vista.current=true
	add_child(sound)
	add_child(link)
	add_child(hud)
	hud.game=self
	hud.build_previews()
	var runtime:=MeadowXR.Adapter.runtime()
	if runtime:
		xr=MeadowXR.new()
		player.add_child(xr)
		if xr.setup(self,runtime):
			player.xr=xr
			player.first_hand.visible=false
		else:
			push_error("未能初始化头显沉浸视图")
	var staged:=runtime!=null or "--staged-start" in OS.get_cmdline_user_args()
	var started:=Time.get_ticks_msec()
	if staged:
		mode="loading"
		loading_detail="正在载入"+home_title
		hud.queue_redraw()
		if DisplayServer.get_name()!="headless": await RenderingServer.frame_post_draw
		await get_tree().process_frame
		print("SAO UI ready at ",Time.get_ticks_msec()," ms since engine start")
	scene_root.add_child(land)
	land.generate()
	player.river_land=land
	if staged:
		loading_detail="正在布置建筑与试炼"
		hud.queue_redraw()
		await get_tree().process_frame
	scene_root.add_child(ruins)
	ruins.build()
	scene_root.add_child(trial)
	trial.build(fx)
	shrine_index=ruins.groups.rfind("waystone")
	sound.build()
	sound.build_soundscape()
	land.add_child(guests)
	land.add_child(flight)
	land.add_child(keep)
	keep.setup(self)
	_rail_sign()
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--surface=") and arg.get_slice("=",1) in Response.MODES:
			surface_mode=arg.get_slice("=",1)
	_setup_elements()
	flight.step(self,0.)
	mode="title"
	print("SAO world ready at ",Time.get_ticks_msec()," ms; world setup ",Time.get_ticks_msec()-started," ms")
	initial_state=_snapshot()
	history.append(initial_state)
	_set_pause(true)
	arrival.setup(self)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	if "--sword-arts" in OS.get_cmdline_user_args():
		begin()
		player.set_view(true)
		open_techniques()
	elif "--kelp" in OS.get_cmdline_user_args():
		travel_to("coast")
		land.toggle_dive(self)
	elif "--coast" in OS.get_cmdline_user_args():
		travel_to("coast")
	elif "--sky-rite" in OS.get_cmdline_user_args():
		begin()
		player.position=Vector3(11.19,land.height_at(11.19,3.92)+.04,3.92)
		player.rotation.y=.32
		player.pitch=-.106
		player.set_view(true)
		select_slot(Arts.WATER)
		note("凝水 · 到岸边按 Q 聚露")
	elif "--sorcery-lab" in OS.get_cmdline_user_args():
		begin()
		player.position=Vector3(-1.,.06,1.2)
		var aim:=player.eye.global_position.direction_to(Vector3(-3.25,2.1,-11.))
		player.rotation.y=atan2(-aim.x,-aim.z)
		player.pitch=asin(aim.y)
		player.set_view(true)
		select_slot(Arts.EXPLOSION)
		note("长按炎爆召唤陨星 · 7 龙卷 · 8 时溯")

func _rail_sign() -> void:
	var batch:=preload("res://scripts/world/palette_batch.gd").new()
	var post:=Node3D.new()
	land.add_child(post)
	post.position=RAIL_SIGN
	post.rotation.y=.08
	batch.block(Vector3.UP*.77,Vector3(.087,1.69,.104),"#785038")
	batch.block(Vector3.UP*1.36,Vector3(1.14,.425,.094),"#fff0ce")
	batch.block(Vector3.UP*1.226,Vector3(1.16,.139,.108),"#1e7281")
	for side:float in [1.,-1.]:
		batch.signboard(post,"海上列车",Vector3(.0,1.432,side*.053),0. if side>0. else PI,.149,Color("#295965"))
		batch.signboard(post,"K A Z A M I",Vector3(.0,1.226,side*.062),0. if side>0. else PI,.083,Color("#fff0ce"))
	batch.flush(post)

func local_prompt() -> String:
	if mode!="play" or held or time_stopped or cleave_mode or rite.running(): return ""
	if site: return site.prompt(self)
	if place=="meadow" and keep.cabin.at_gate(self):return "乘升降台进城堡"
	if keep.nearby(self) and keep.grasp.state==keep.Grasp.Step.TIED:return "临时站 · 接管城堡"
	if keep.nearby(self): return "接管城堡 · 副手叫梯" if xr_active() else "接管城堡   L 叫梯   C 环视"
	if place=="meadow" and player.position.distance_to(RAIL_SIGN)<2.66: return "海上列车 · 前往风见海岸"
	return ""

func local_action() -> bool:
	if local_prompt().is_empty(): return false
	if site: return site.action(self)
	if place=="meadow" and keep.cabin.at_gate(self):
		keep.cabin.board(self)
		return true
	if keep.nearby(self):
		keep.engage(self,true)
		return true
	return travel_to("coast")

func _setup_elements() -> void:
	if place=="meadow":land.clear_floorboards(ruins.foundations)
	elements=ElementLife.new()
	elements.setup(self)
	appearance=Response.new()
	appearance.setup(self,elements,surface_mode)
	appearance.style(paint_style)

func next_style() -> void:
	if place=="meadow":keep.cabin.sunlit.restore_style(self)
	paint_style=(paint_style+1)%STYLES.size()
	appearance.style(paint_style)
	if place=="meadow":
		_sky_fill(paint_style==1)
		_meadow_light()
	hud.queue_redraw()

func next_material() -> void:
	surface_mode=Response.MODES[(appearance.mode+1)%Response.MODES.size()]
	appearance.select(surface_mode,elements)
	hud.queue_redraw()

func _light() -> void:
	var env:=environment
	env.background_mode=Environment.BG_SKY
	env.sky=Sky.new()
	var sky:=sky_material
	sky.shader=preload("res://shaders/sky.gdshader")
	sky.set_shader_parameter("mural",preload("res://art/world/updraft.png"))
	sky.set_shader_parameter("linear_output",RenderingServer.get_current_rendering_method()!="gl_compatibility")
	sky.set_shader_parameter("castle_clouds",keep.Rig.CLOUD)
	env.sky.sky_material=sky
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("#d3e4f0")
	env.ambient_light_energy=.57
	env.ambient_light_sky_contribution=0.0
	env.reflected_light_source=Environment.REFLECTION_SOURCE_DISABLED
	env.fog_enabled=true
	env.fog_light_color=Color("#b7d5e1")
	env.fog_density=.0058
	env.fog_sky_affect=.12
	var world_env:=WorldEnvironment.new()
	world_env.environment=env
	add_child(world_env)
	sun.light_color=Color("#fff1d4")
	sun.light_energy=.72
	sun.rotation_degrees=Vector3(-49,-37,0)
	sun.shadow_enabled=true
	sun.directional_shadow_max_distance=76
	add_child(sun)

func xr_active() -> bool:
	return is_instance_valid(xr) and xr.active

func spawn_point() -> Vector3:
	if site: return site.player_start()
	match place:
		"arena": return Vector3(0,.05,9)
		"room": return Vector3(0,.05,0)
	return Vector3(.2,.03,11.4)

func travel_to(destination: String) -> bool:
	if destination==place or destination not in ["meadow","arena","room","coast"]: return false
	if not was_started and place=="meadow":
		if xr_active() and xr.arrival_room and not xr.set_arrival_room(false):return false
		arrival.finish(self)
	if destination=="room" and (not xr_active() or not xr.set_mixed(true)):
		note("当前设备未提供透视模式")
		return false
	if place=="room" and not xr.set_mixed(false): return false
	if place=="meadow":keep.cabin.sunlit.release(self)
	if place=="meadow" and paint_style==1:_sky_fill(false)
	link.stop()
	cancel_cast()
	if place=="meadow":
		keep.cabin.before_transfer(self)
		keep.spell.cancel()
		keep.release(self)
		keep.effects.silence()
	if site: site.depart(self)
	player.avatar.rig.reset_fabric()
	if place=="meadow": flight.let_go()
	sound.field.reset()
	fx.clear_transients()
	sleeping_places[place]={"elements":elements,"appearance":appearance,"root":scene_root,"land":land,"ruins":ruins,"trial":trial,"initial":initial_state,
		"frame":_snapshot(),"history":history,"stopped":time_stopped,"pose":player.transform,"pitch":player.pitch}
	remove_child(scene_root)
	place=destination
	rite.visible=place=="meadow"
	rite._update_sky(self)
	if sleeping_places.has(place):
		var saved:Dictionary=sleeping_places[place]
		sleeping_places.erase(place)
		scene_root=saved.root
		land=saved.land
		elements=saved.elements
		appearance=saved.appearance
		ruins=saved.ruins
		trial=saved.trial
		initial_state=saved.initial
		history=saved.history
		add_child(scene_root)
		if appearance.MODES[appearance.mode]!=surface_mode: appearance.select(surface_mode,elements)
		appearance.style(paint_style)
		time_stopped=saved.stopped
		_restore(saved.frame)
		player.transform=saved.pose
		player.pitch=saved.pitch
	else:
		scene_root=Node3D.new()
		add_child(scene_root)
		match place:
			"coast": land=Coast.new()
			"room": land=MixedRoom.new()
			_: land=SkyArena.new()
		ruins=Structures.new()
		trial=FieldTrial.new()
		scene_root.add_child(land)
		land.generate()
		scene_root.add_child(ruins)
		ruins.build(place)
		scene_root.add_child(trial)
		trial.build(fx)
		_setup_elements()
		fire_tick=0.
		pending.clear()
		aqua.present(self)
		fx.sorcery.particles.restore({})
		fx.sorcery.restore([],pending)
		time_stopped=false
		initial_state=_snapshot()
		history=[initial_state]
		player.position=spawn_point()
		player.rotation.y=-.62 if place=="coast" else 0.
		player.pitch=-.06
	player.river_land=land if place=="meadow" else null
	if place!="meadow": player.avatar.rig.wet(0.,60.)
	shrine_index=ruins.groups.rfind("waystone")
	fx.show_fire(land,player.global_position)
	player.velocity=Vector3.ZERO
	player.update_camera(0)
	# The saved region retains its own fraction of a fire tick.
	recording_clock=0
	last_trial_phase=trial.phase
	if is_instance_valid(time_glyph):
		time_glyph.queue_free()
		time_glyph=null
	sky_material.set_shader_parameter("evening",0.)
	sun.light_color=Color("#fff1d4")
	environment.fog_light_color=Color("#b7d5e1")
	environment.background_mode=Environment.BG_COLOR if place=="room" else Environment.BG_SKY
	environment.fog_enabled=place!="room"
	var cinematic:=place=="arena" and RenderingServer.get_current_rendering_method()=="forward_plus"
	environment.volumetric_fog_enabled=cinematic
	environment.volumetric_fog_density=.0028
	environment.fog_density=.0024 if place=="arena" else .0058
	environment.volumetric_fog_anisotropy=.68
	environment.ssao_enabled=cinematic
	environment.ssil_enabled=cinematic
	environment.sdfgi_enabled=cinematic
	environment.sdfgi_cascades=4
	environment.sdfgi_bounce_feedback=.7
	environment.adjustment_enabled=place=="arena"
	if place=="arena" and not environment.adjustment_color_correction:
		environment.adjustment_color_correction=_arena_grade()
	sun.light_energy=(1.12 if place=="arena" else .72)*(1.-.5*spell_shadow)
	environment.tonemap_exposure=1.14 if place=="arena" else 1.
	environment.ambient_light_energy=.45 if place=="arena" else .57
	environment.glow_enabled=place=="arena" and RenderingServer.get_current_rendering_method()!="gl_compatibility"
	environment.tonemap_mode=Environment.TONE_MAPPER_AGX if place=="arena" else Environment.TONE_MAPPER_LINEAR
	environment.ambient_light_color=Color("#c4d0eb") if place=="arena" else Color("#d3e4f0")
	environment.reflected_light_source=Environment.REFLECTION_SOURCE_SKY if place=="arena" else Environment.REFLECTION_SOURCE_DISABLED
	if place=="meadow" and paint_style==1:
		_sky_fill(true)
		_meadow_light()
	if site: site.embark(self)
	begin()
	note({"coast":"风见海岸 · "+("准备乘车" if xr_active() else "E 上车   T 夕照"),"arena":"已转移至回廊竞技场","room":"已进入现实空间试炼","meadow":"已返回"+home_region}[place])
	if place!="room":link.words.say({"meadow":home_region,"arena":"回廊竞技场","coast":"风见海岸"}[place],link.view(self))
	return true

func _arena_grade() -> Texture3D:
	var slices:Array[Image]=[]
	for b in 16:
		var image:=Image.create_empty(16,16,false,Image.FORMAT_RGB8)
		for g in 16:
			for r in 16:
				var rgb:=Vector3(r,g,b)/15.
				var luma:=rgb.dot(Vector3(.213,.715,.072))
				rgb=Vector3.ONE*luma+(rgb-Vector3.ONE*luma)*1.13
				var shade:=1.-smoothstep(.09,.56,luma)
				rgb+=(Vector3(-.022,.001,.029)*shade+Vector3(.017,.009,-.012)*(1.-shade))
				image.set_pixel(r,g,Color(rgb.x,rgb.y,rgb.z))
		slices.append(image)
	var lut:=ImageTexture3D.new()
	lut.create(Image.FORMAT_RGB8,16,16,16,false,slices)
	return lut

func _exit_tree() -> void:
	for saved: Dictionary in sleeping_places.values():
		saved.root.free()
	sleeping_places.clear()

func open_techniques() -> void:
	cancel_cast()
	mode="techniques"
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	hud.hover=""
	hud.queue_redraw()

func learn(index:int) -> void:
	if index==dance.BOOK.size():
		choose_spell(Arts.CLEAVE)
		return
	if not gear.carried("sword"):
		note("先拾回地上的单手剑")
		return
	equip_sword()
	dance.selected=index
	if index>=0:
		player.avatar.select(Color(dance.BOOK[index][2]),true)
		note("剑招 · "+str(dance.BOOK[index][0]))

func equip_sword() -> void:
	if not gear.carried("sword"):
		note("先拾回地上的单手剑")
		return
	cancel_cast()
	single_sword=true
	dance.selected=-1
	if xr_active(): xr.sword_mode=true
	player.avatar.select(Arts.tint(Arts.CLEAVE),true)
	begin()
	note("已装备单手剑")

func open_glass_lab() -> void:
	if mode!="pause" or hud.category!=4 or hud.rail_only or hud.pending_destination!="" or hud.pending_item!="":
		return
	glass_time=0
	glass_vista=vista.global_transform
	mode="glass_lab"
	_set_pause(true)
	if not xr_active():
		vista.current=true
		move_glass_view(0.)

func move_glass_view(t:float) -> void:
	var offset:=Vector3(sin(t*.72)*1.3,0,0)
	vista.global_position=Vector3(-.6,2.1,-3.8)+offset
	vista.look_at(Vector3(.3,2.5,-11.3)+offset)

func close_glass_lab() -> void:
	if mode!="glass_lab":return
	vista.global_transform=glass_vista
	if not xr_active(): player.camera.current=true
	menu()

func open_tutorial() -> void:
	tutorial_return=mode
	hud.tour_step=0
	mode="tutorial"
	_set_pause(true)

func close_tutorial() -> void:
	if tutorial_return=="title": mode="title"
	else: menu()

func ask_reset() -> void:
	keep.keys.clear()
	keep.cabin.keys.clear()
	keep.hand_down=false
	reset_return=mode
	cancel_cast()
	mode="confirm"
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func dismiss_reset() -> void:
	if reset_return=="play":
		begin()
	else:
		menu()

func swing_sword() -> void:
	if rite.running(): return
	if not gear.carried("sword"): return
	if time_stopped or cleave_mode or held or trial.melee_cd>0.: return
	if single_sword and dance.selected>=0:
		dance.play(self)
		return
	player.avatar.swing_sword()
	dance.ordinary(self)
	trial.melee(player)
	sound.field.hit(&"sweep",player.position+Vector3.UP,-9.,1.24)
	sound.play(Arts.CLEAVE)

func start_trial() -> void:
	if near_crystal() and not trial.active() and not time_stopped and not cleave_mode:
		trial.start(ruins.pieces[shrine_index].position)
		elements.state[elements.hostile]=elements.HEALTHY
		elements.coats[elements.hostile].reset()
		if place=="room": trial.actor.position=Vector3(0,.08,-2.4)
		note("试炼开始 · 讨伐狂暴山猪")

func begin(present:=false) -> void:
	if xr_active() and xr.arrival_room and not xr.set_arrival_room(false):
		flight.let_go()
		note("暂时无法退出透视，请重试")
		return
	var first_arrival:=not was_started and place=="meadow"
	if first_arrival:arrival.finish(self)
	hud.end_control()
	was_started=true
	menu_close_drag=false
	mode="play"
	if not xr_active():
		player.camera.current=true
		if keep.engaged():keep.lens.current=true
	_set_pause(time_stopped)
	if not xr_active(): Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	if first_arrival:
		flight.send(self,true)
		if present:link.open(self)
		else:note("向水面送出伙伴，或施展繁花" if xr_active() else "按住 H 呼唤伙伴，朝向河面松开")
	hud.queue_redraw()

func _set_pause(stop:bool) -> void:
	ruins.set_stopped(stop)
	if place=="meadow":
		keep.grasp.stock.stop(stop)
		if stop and keep.cabin.space.hearth:
			keep.cabin.space.hearth.hand_held=false
			keep.cabin.space.bath.last_tip.clear()
			keep.cabin.space.linen.curtains.drag=-1
		if keep.cabin.space.steam_tap:keep.cabin.space.steam_tap.stream_paused=stop
		for voice in keep.effects.steps:voice.stream_paused=stop

func menu() -> void:
	keep.keys.clear()
	keep.cabin.keys.clear()
	keep.hand_down=false
	link.stop()
	if place=="meadow":
		flight.let_go()
		land.river.last_tips.clear()
		guests.touching.clear()
	if xr_active():
		xr.pinching=false
		xr.right_down=false
		xr.travel=false
		xr.blocked=false
	cancel_cast()
	mode="pause"
	hud.on_menu_open()
	hud.refresh_portrait()
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func use_potion() -> void:
	if gear.carried("potion") and trial.potion_full and trial.player_hp<100. and trial.player_hp>0.:
		trial.player_hp=minf(100.,trial.player_hp+40.)
		trial.potion_full=false
		begin()
		note("血瓶恢复生命")
	else:
		note("血瓶已空" if not trial.potion_full else "生命已满")

func open_spell_palette() -> void:
	cancel_cast()
	mode="palette"
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	hud.hover=""
	hud.queue_redraw()

func choose_spell(index:int) -> void:
	if not gear.carried("staff"):
		note("先拾回地上的元素杖")
		return
	select_slot(index)
	begin()
	note("已装备 · "+str(Arts.LIST[slot][0]))

func book() -> void:
	cancel_cast()
	mode="book"
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func reset_meadow() -> void:
	if place=="meadow":
		keep.cabin.before_transfer(self)
		keep.cabin.space.reset()
		keep.release(self)
	link.stop()
	gear.recover(self,true)
	if site: site.depart(self)
	cancel_cast()
	sound.field.reset()
	fx.clear_transients()
	ruins.trim_future(initial_state.structure.count)
	_restore(initial_state)
	time_stopped=false
	history.assign([initial_state])
	recording_clock=0
	fire_tick=0
	player.position=spawn_point()
	player.velocity=Vector3.ZERO
	player.shake=0.
	player.dash=0.
	player.dash_lock=0.
	player.jump_requested=false
	player.rotation.y=0
	player.pitch=-.075
	player.update_camera(0)
	select_slot(Arts.FIRE)
	begin()
	if site: site.embark(self)
	note({"coast":"列车已回站","meadow":"原野已复原","arena":"竞技场已复原","room":"现实空间试炼已复原"}[place])

func select_slot(i:int) -> void:
	if not gear.carried("staff"):
		note("先拾回地上的元素杖")
		return
	cancel_cast()
	single_sword=false
	dance.selected=-1
	if xr_active(): xr.sword_mode=false
	slot=posmod(i,Arts.LIST.size())
	player.avatar.select(Arts.tint(slot),slot==Arts.CLEAVE)
	hud.queue_redraw()

func note(msg:String) -> void:
	status=msg
	if journal.is_empty() or journal.back()!=msg: journal.append(msg)
	if journal.size()>24: journal.pop_front()
	status_time=2.35

func cancel_cast() -> void:
	dance.finish(self)
	rite.cancel(self)
	aqua.stop()
	meteor_plan.clear()
	menu_drag=false
	if is_instance_valid(field):
		fx.end_field(field)
	else:
		fx.sorcery.finish_field()
	field=null
	if cleave_mode:
		time_stopped=time_before_cut
	cleave_mode=false
	drawing=false
	held=false
	charge=0
	_set_pause(time_stopped)
	if mode=="play":
		if not xr_active(): Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

func _unhandled_input(event:InputEvent) -> void:
	if mode=="loading": return
	if mode=="play" and place=="meadow" and not link.active and keep.input(self,event):return
	if link.active and event.is_pressed():
		if event is InputEventMouseButton:
			link.stop()
			return
		if event is InputEventKey and not event.echo:
			var skip_key:int=event.physical_keycode if event.physical_keycode else event.keycode
			if skip_key in [KEY_SPACE,KEY_ENTER,KEY_KP_ENTER]:
				link.stop()
				return
			if skip_key>=KEY_0 and skip_key<=KEY_9:
				link.stop()
	if mode=="play" and place=="meadow" and slot==Arts.WATER and event is InputEventKey and event.pressed and not event.echo:
		var power_key:int=event.physical_keycode if event.physical_keycode else event.keycode
		if power_key in [KEY_BRACKETLEFT,KEY_BRACKETRIGHT]:
			rite.adjust(1 if power_key==KEY_BRACKETRIGHT else -1)
			if not rite.running(): note("魔力  %d"%rite.magic_power)
			return
	if mode=="play" and rite.running():
		if event is InputEventKey:
			if not event.pressed or event.echo: return
			var code:int=event.physical_keycode if event.physical_keycode else event.keycode
			match code:
				KEY_Q, KEY_SPACE: rite.press(self)
				KEY_ESCAPE: rite.cancel(self)
				KEY_M: sound.muted=not sound.muted
				KEY_V:
					if not xr_active() and not rite.fixed: player.set_view(not player.third_person)
				KEY_R: ask_reset()
				KEY_P: menu()
			return
		if event is InputEventMouseMotion and not xr_active() and not rite.fixed: player.turn(event.relative)
		if event is InputEventMouseButton and event.pressed and not xr_active():
			if event.button_index==MOUSE_BUTTON_LEFT: rite.press(self)
			elif event.button_index==MOUSE_BUTTON_RIGHT: rite.cancel(self)
		return
	if mode=="play" and place=="meadow" and event is InputEventKey and not event.echo and KEY_H in [event.physical_keycode,event.keycode]:
		if event.pressed: flight.call_bird(self)
		elif flight.carrier==&"call": flight.send(self)
		return
	if event is InputEventKey and event.pressed and not event.echo:
		var key:int=event.physical_keycode
		if key==0:
			key=event.keycode
		if key==KEY_M:
			sound.muted=not sound.muted
			note("声音关闭" if sound.muted else "声音开启")
			return
		if mode=="pause" and hud.picture_panel.opened:
			match key:
				KEY_ESCAPE,KEY_TAB,KEY_P:hud.picture_panel.close(hud)
				KEY_UP:hud.navigate(Vector2.UP)
				KEY_DOWN:hud.navigate(Vector2.DOWN)
				KEY_LEFT:hud.navigate(Vector2.LEFT)
				KEY_RIGHT:hud.navigate(Vector2.RIGHT)
				KEY_ENTER,KEY_KP_ENTER,KEY_SPACE:hud.activate(hud.hover)
			return
		if mode=="pause" and hud.pending_destination!="":
			if key==KEY_ESCAPE:hud.pending_destination=""
			elif key in [KEY_ENTER,KEY_KP_ENTER]:hud.confirm_transfer()
			return
		if mode=="pause" and not hud.pending_item.is_empty():
			if key==KEY_ESCAPE: hud.pending_item=""
			elif key in [KEY_ENTER,KEY_KP_ENTER]: hud.accept_item()
			return
		if mode=="glass_lab":
			if key in [KEY_LEFT,KEY_RIGHT]:
				hud.glass.thickness=clampf(hud.glass.thickness+(.015 if key==KEY_RIGHT else -.015),0.,1.)
				hud.save_lens()
			if key in [KEY_ESCAPE,KEY_ENTER]: close_glass_lab()
			return
		if mode=="tutorial":
			if key in [KEY_ESCAPE,KEY_TAB]: close_tutorial()
			elif key in [KEY_ENTER,KEY_RIGHT]: hud.advance_tour(1)
			elif key==KEY_LEFT: hud.advance_tour(-1)
			return
		if mode=="confirm":
			if key in [KEY_ENTER,KEY_KP_ENTER]: reset_meadow()
			elif key in [KEY_ESCAPE,KEY_TAB,KEY_P]: dismiss_reset()
			return
		if mode=="techniques":
			if key in [KEY_ESCAPE,KEY_B]: begin()
			elif key==KEY_TAB: book()
			elif key>=KEY_1 and key<=KEY_9: learn(key-KEY_1-1)
			return
		if mode!="play":
			if key==KEY_ENTER or key==KEY_KP_ENTER:
				if mode=="book":
					select_slot(hud.book_index)
				begin(mode=="title")
			elif key in [KEY_ESCAPE,KEY_TAB,KEY_P]:
				if was_started:
					begin()
				elif mode=="book":
					mode="title"
			elif mode=="book" and key>=KEY_0 and key<=KEY_9:
				select_slot(Arts.WATER if key==KEY_0 else key-KEY_1)
				begin()
			return
		if site and site.handle_key(key,self): return
		match key:
			KEY_ESCAPE,KEY_P:
				if cleave_mode: cancel_cast()
				else: menu()
			KEY_TAB:
				hud.book_index=slot
				book()
			KEY_V:
				if not cleave_mode and not xr_active(): player.set_view(not player.third_person)
			KEY_E:
				if gear.retrieve(self,gear.nearest(self,player.global_position,1.65)): return
				if local_action(): return
				if near_crystal(): start_trial()
				elif place=="meadow": guests.interact(self,guests.nearby(player.eye.global_transform))
			KEY_Q:
				if slot==Arts.WATER: rite.prepare(self)
			KEY_F: swing_sword()
			KEY_B: open_techniques()
			KEY_SPACE: player.jump_requested=true
			KEY_SHIFT: player.try_dash()
			KEY_R: ask_reset()
			_:
				if key>=KEY_0 and key<=KEY_9:
					select_slot(Arts.WATER if key==KEY_0 else key-KEY_1)
	if xr_active(): return
	if mode=="pause":
		if event is InputEventMouseButton and event.button_index==MOUSE_BUTTON_RIGHT:
			menu_close_drag=event.pressed
			menu_close_distance=0
		if event is InputEventMouseMotion and menu_close_drag:
			menu_close_distance=maxf(0.,menu_close_distance-event.relative.x)
			if menu_close_distance>=85:
				menu_close_drag=false
				begin()
				return
	if mode!="play":
		if event is InputEventMouseMotion:
			if hud.ui_capture!="": hud.move_control(event.position)
			else: hud.hover_at(event.position)
		if event is InputEventMouseButton and event.button_index==MOUSE_BUTTON_LEFT:
			if not event.pressed: hud.end_control()
			elif not hud.begin_control(event.position): hud.click(event.position)
		return
	if event is InputEventMouseMotion:
		if menu_drag:
			menu_drag_y+=event.relative.y
			menu_drag_length+=event.relative.length()
			if absf(menu_drag_y)>=80. and absf(menu_drag_y)>.8*menu_drag_length:
				if menu_drag_y>0.:
					menu()
					hud.show_droplets()
				else: open_spell_palette()
		elif drawing:
			line_end=event.position
		elif not cleave_mode and not dance.camera_locked:
			player.turn(event.relative)
	if event is InputEventMouseButton:
		if event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			select_slot(slot+(-1 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1))
		elif event.button_index==MOUSE_BUTTON_RIGHT:
			var can_open := not cleave_mode and not held
			if event.pressed: cancel_cast()
			menu_drag=event.pressed and can_open
			menu_drag_y=0.
			menu_drag_length=0.
		elif event.button_index==MOUSE_BUTTON_LEFT:
			if cleave_mode:
				if event.pressed:
					drawing=true
					line_start=event.position
					line_end=line_start
				elif drawing:
					line_end=event.position
					finish_cleave()
			elif event.pressed:
				if single_sword: swing_sword()
				else: start_cast()
			else:
				release_cast()

func start_cast() -> void:
	if rite.running():
		rite.press(self)
		return
	if not gear.carried("staff"): return
	if held: return
	if slot==Arts.CLEAVE:
		cleave_mode=true
		time_before_cut=time_stopped
		_set_pause(true)
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
		return
	if time_stopped and slot!=Arts.TIME:
		note("时停中 · 用时溯恢复时间")
		return
	held=true
	charge=0
	tick=0
	rewind_clock=0
	rewind_did_step=false
	field_anchor=player.target()
	if slot==Arts.EXPLOSION: _plan_stars(field_anchor)
	if slot==Arts.WATER and place=="meadow" and xr_active(): note("向上聚水再松开 · 引风升空")
	if slot==Arts.TORNADO:
		wind_burning=false
		var sight:=_wind_sight()
		wind_eye=sight.origin
		wind_direction=-sight.basis.z
		wind_goal=field_anchor
	if slot in [Arts.EXPLOSION,Arts.SINGULARITY,Arts.TORNADO]:
		field=fx.field(slot,_ground_point(field_anchor) if slot in [Arts.EXPLOSION,Arts.TORNADO] else field_anchor)
		if slot!=Arts.EXPLOSION:
			sound.play(slot)

func release_cast() -> void:
	if not held: return
	var p:=player.target()
	var power:=clampf(charge/1.25,0,1)
	match slot:
		Arts.WATER:
			if xr_active() and place=="meadow" and charge>=.93 and -xr.aim_ray().basis.z.y>.28:
				aqua.stop()
				held=false
				charge=0.
				rite.prepare(self)
				return
			aqua.launch(self,p,power)
			aqua.present(self)
		Arts.FIRE,Arts.WIND:
			var from:=player.cast_origin()
			var delay:=clampf(from.distance_to(p)/34.,.065,.78)
			fx.sorcery.particles.launch(slot,from,from.direction_to(p))
			pending.append({"at":p,"remaining":delay,"duration":delay,"source":from,"slot":slot,"power":power,"dir":(p-from).normalized()})
		Arts.FROST,Arts.GROWTH:
			_brush(p)
		Arts.EXPLOSION:
			if charge>=1.65 and meteor_plan.size()==3:
				var first:=meteor_plan[0]
				var hit:=player.trace(first.source,first.end,11)
				_star_hit(first,hit)
				pending.append(meteor_plan[1])
				pending.append(meteor_plan[2])
				fx.sorcery.present(pending)
			else:
				_impact(slot,field_anchor,power,Vector3.ZERO)
				fx.sorcery.impact(field_anchor,.7+.4*power,meteor_id)
			meteor_plan.clear()
		Arts.SINGULARITY:
			elements.hit(self,slot,field_anchor,6.,2.)
			ruins.blast(field_anchor+Vector3.UP*6.3,10.,7.+5.*power)
		Arts.TIME:
			if charge<.32:
				time_stopped=not time_stopped
				note("时间停止" if time_stopped else "时间恢复流动")
			else:
				time_stopped=false
				note("时溯结束" if rewind_did_step else "已到达记忆起点")
			_set_pause(time_stopped)
	sound.play(slot)
	player.avatar.strike=1.
	if is_instance_valid(field):
		fx.end_field(field,charge)
	else:
		fx.sorcery.finish_field()
	field=null
	held=false
	charge=0

func _ground_point(at:Vector3) -> Vector3:
	if site: return Vector3(at.x,site.floor_level(at),at.z)
	return Vector3(at.x,land.height_at(at.x,at.z) if place=="meadow" else 0.,at.z)

func _plan_stars(aim:Vector3) -> void:
	meteor_plan.clear()
	var across:=player.facing().cross(Vector3.UP).normalized()
	for i in 3:
		meteor_id+=1
		var floor_:=_ground_point(aim+across*float([0.,-2.95,3.05][i]))
		var end:=floor_-Vector3.UP*.22
		var source:=floor_+Vector3.UP*(maxf(aim.y-floor_.y,0.)+27.*fx.sorcery.Emission.FIELD_SCALE+i)
		if i>0: source-=across*(4.8-i*1.3)
		var ray:=player.trace(source,end,11)
		var duration:=.60+.14*i
		meteor_plan.append({"meteor_id":meteor_id,"slot":Arts.EXPLOSION,"source":source,"end":end,
			"at":ray.get("position",floor_),"floor":floor_,"duration":duration,"remaining":duration+.22*i,"secondary":i>0,"power":1. if i==0 else .83})

func _star_hit(event:Dictionary,hit:Dictionary) -> void:
	var point:Vector3=hit.get("position",event.floor)
	var power:float=event.power
	fx.sorcery.melt(_ground_point(point),3.6)
	elements.hit(self,Arts.EXPLOSION,point,2.5+power*.88,power)
	land.paint(point,1.9+power,Landscape.ASH,true)
	if place=="meadow" and point.y<Landscape.WATER_Y+.2: land.river.disturb(land,point,-2.7,1.12)
	ruins.blast(point,2.5+power*.88,7.+power*5.)
	trial.strike(point,2.85,22.+power*10.)
	sound.field.hit(&"ash",point,-5.,.93+power*.1,10.)
	sound.field.hit(&"fault",point,-10.,.85,9.)
	fx.sorcery.impact(point,power,event.meteor_id,event.get("secondary",false))
	fx.pulse(_ground_point(point),Arts.tint(Arts.EXPLOSION),2.5+power,.51)
	player.shake=maxf(player.shake,.42*power)

func _advance_star(event:Dictionary,previous_time:float) -> bool:
	var duration:float=event.duration
	if event.remaining>=duration: return false
	var u0:=clampf(1.-previous_time/duration,0,1)
	var u1:=clampf(1.-float(event.remaining)/duration,0,1)
	var source:Vector3=event.source
	var ray:=player.trace(source.lerp(event.end,u0*u0),source.lerp(event.end,u1*u1),11)
	if ray.is_empty() and u1<1.: return false
	_star_hit(event,ray)
	sound.play(Arts.EXPLOSION)
	return true

func _wind_sight() -> Transform3D:
	return xr.aim_ray() if xr_active() else player.eye.global_transform

func _wind_on_fire(at:Vector3) -> bool:
	var center:=land.cell_at(at)
	for dx in range(-2,3):
		for dz in range(-2,3):
			if dx*dx+dz*dz<=4 and land.fires.has(center+Vector2i(dx,dz)): return true
	return false

func _brush(p:Vector3) -> void:
	var ice:=slot==Arts.FROST
	var root:=_ground_point(p)
	if place=="meadow": root.y=maxf(root.y,Landscape.WATER_Y)
	var fresh:=fx.sorcery.sprout(root,slot)
	if ice and fresh:
		ruins.blast(p,1.48,2.8,Vector3.UP)
		sound.field.hit(&"rime",p,-13.,1.15,5.)
	if ice: trial.strike(p,2.3,2.,true)
	elements.hit(self,slot,p,2.4,1.)
	land.paint(p,2.4,Landscape.FROST if ice else Landscape.BLOOM)
	if not ice and place=="meadow" and p.y<Landscape.WATER_Y+.12 and land.shore(p.x,p.z)<0.:
		flight.awaken(self,Vector3(p.x,Landscape.WATER_Y,p.z))

func _impact(art:int,p:Vector3,power:float,dir:Vector3) -> void:
	if site: site.splash(p,power)
	if place=="meadow" and p.y<=Landscape.WATER_Y+.20:
		land.river.disturb(land,p,-1.4-power,.55+.48*power)
	var radius:=1.3+2.*power if art==Arts.FIRE else (3.6+4.*power if art==Arts.WIND else 3.4+4.*power)
	elements.hit(self,art,p,radius,power)
	if art in [Arts.FIRE,Arts.EXPLOSION]: fx.sorcery.melt(_ground_point(p),1.5+power*2.1)
	match art:
		Arts.FIRE:
			var immersed:=place=="meadow" and land.shore(p.x,p.z)<0. and p.y<Landscape.WATER_Y+.4
			sound.field.hit(&"plunge" if immersed else &"ash",p,-11.+3.*power,1.25-.4*power,7.)
			land.paint(p,1.3+2.0*power,Landscape.ASH,true)
			ruins.blast(p,1.3+1.3*power,3.+power*2.)
		Arts.WIND:
			sound.field.hit(&"lift",p,-8.,1.34,7.)
			ruins.blast(p,3.6+4.0*power,6.+8.*power,(dir+Vector3.UP*.52).normalized())
		Arts.EXPLOSION:
			sound.field.hit(&"ash",p,-6.,.94,9.)
			sound.field.hit(&"fault",p,-10.,.8,10.)
			land.paint(p,3.4+4.0*power,Landscape.ASH,true)
			ruins.blast(p,4.8+5.2*power,7.4+6.5*power)
			player.shake=.8
	trial.strike(p,3.3+power*2.7,14.+power*18. if art!=Arts.EXPLOSION else 36.+power*30.)
	if art==Arts.FIRE:
		var water:=place=="meadow" and land.height_at(p.x,p.z)<Landscape.WATER_Y and p.y<Landscape.WATER_Y+.4
		fx.sorcery.particles.fire_burst(p,power,water)

func finish_cleave() -> void:
	if line_start.distance_to(line_end)<18:
		drawing=false
		note("拖出一条更长的斩线")
		return
	var cam:=player.camera
	var origin:=cam.global_position
	var ray_a:=cam.project_ray_normal(line_start)
	var ray_b:=cam.project_ray_normal(line_end)
	cut_rays(origin,ray_a,ray_b)

func cut_rays(origin:Vector3,ray_a:Vector3,ray_b:Vector3) -> void:
	var normal:=ray_a.cross(ray_b).normalized()
	var mid:=ray_a.slerp(ray_b,.5)
	var hit:=player.trace(origin,origin+mid*48.)
	var aim:Vector3=hit.position if not hit.is_empty() else origin+mid*17.
	# The player can aim the stroke across an arch opening. Use the nearest actual intersection along the drawn segment.
	for i in 21:
		var ray:=ray_a.slerp(ray_b,i/20.)
		var touched:=player.trace(origin,origin+ray*48.)
		if not touched.is_empty() and touched.collider.has_meta("piece_index"):
			aim=touched.position
			break
	time_stopped=false
	_set_pause(false)
	elements.slice(self,origin,ray_a,ray_b)
	appearance.sync(elements)
	var hits:=ruins.cleave(origin,normal,aim,11.,ray_a,ray_b)
	sound.field.hit(&"edge",aim,-6.,1.14,10.)
	if hits: sound.field.hit(&"fault",aim,-6.,.9,11.)
	for i in 32:
		var ray:=ray_a.slerp(ray_b,i/31.)
		var cut_hit:=player.trace(origin,origin+ray*48.)
		var pos:=origin+ray*origin.distance_to(aim)
		if not cut_hit.is_empty():
			pos=cut_hit.position
			if absf(pos.y-Landscape.height_at(pos.x,pos.z))<.8:
				land.paint(pos,.85,Landscape.ASH)
		fx.sorcery.particles.grain(fx.sorcery.particles.STAR,pos,Vector3.ZERO,.5,Vector2(.22,.06),Color(1,.85,.5))
	if trial.active():
		var boar:Vector3=trial.actor.position+Vector3.UP*.67
		var delta := boar-origin
		var boar_dir := delta.normalized()
		var projected := boar_dir.slide(normal).normalized()
		if delta.length()<36 and absf(delta.dot(normal))<.9 and ray_a.angle_to(projected)+projected.angle_to(ray_b)<=ray_a.angle_to(ray_b)+.015:
			trial.strike(boar,1.5,66.)
	var edge:Vector3=(ray_b-ray_a)*origin.distance_to(aim)
	if edge.length_squared()>.001: fx.slash_trace(aim,edge,edge.length())
	player.shake=1.
	player.avatar.strike=1.
	sound.play(slot)
	var was_stopped:=time_before_cut
	time_before_cut=false
	cancel_cast()
	time_stopped=was_stopped
	_set_pause(was_stopped)
	note("雷闪 · 切开 %d 块构件"%hits if hits else "雷闪")

func _physics_process(dt:float) -> void:
	status_time=maxf(0.,status_time-dt)
	link.step(self,dt)
	hud.update_damage(dt)
	sound.mix_world(self,dt)
	if place=="meadow" and mode=="title" and is_instance_valid(flight) and flight.is_inside_tree():
		flight.step(self,dt)
		guests.step(dt,flight.view(self),elements)
		land.advance_weather(dt,flight.opening,flight.evening)
		arrival.step(self,dt)
		_meadow_light()
	if mode=="glass_lab" and not xr_active():
		glass_time+=dt
		move_glass_view(glass_time)
	if mode!="play":
		hud.queue_redraw()
		return
	if not keep.cabin.aboard() and not gear.drops.is_empty(): gear.recover(self,false)
	if xr_active():
		xr.sync_body()
		if not keep.engaged():
			if not keep.cabin.aboard() or keep.cabin.inside():xr.turn_with_stick()
			if not keep.cabin.aboard():xr.sample_swing(dt)
	if place=="arena": land.keeper.animate(dt,0.)
	if place=="arena" and player.position.y < -2.:
		player.position=spawn_point()
		player.velocity=Vector3.ZERO
	if place=="meadow" and not time_stopped and not cleave_mode and not (held and slot==Arts.TIME):
		rite.step(self,dt)
	if keep.engaged() or keep.cabin.aboard() or rite.running() or (site and site.controls_motion()):
		pass
	elif place=="room":
		player.avatar.animate(dt,0.,minf(charge,1.))
	elif not cleave_mode:
		player.run(dt,minf(charge,1.),not dance.playing(),land if place=="meadow" and not time_stopped else null)
	_update_atmosphere(dt)
	if held:
		charge+=dt
		if slot==Arts.WATER:
			aqua.gather(self,dt)
		elif slot!=Arts.TIME:
			var target:=player.target()
			if slot==Arts.EXPLOSION: target=field.position
			elif slot==Arts.SINGULARITY: target=field.position+Vector3.UP*6.3
			elif slot==Arts.TORNADO: target=field.position+Vector3.UP*2.4
			fx.sorcery.channel(player.cast_origin(),target,charge,slot,dt)
		tick-=dt
		if slot==Arts.TIME and charge>=.32:
			_set_pause(true)
			rewind_clock-=dt
			if rewind_clock<=0 and history.size()>1:
				rewind_clock=.055
				history.pop_back()
				var frame:=history.back() as Dictionary
				_restore(frame)
				ruins.trim_future(frame.structure.count)
				rewind_did_step=true
				fx.clear_transients()
			hud.queue_redraw()
			return
		if slot==Arts.EXPLOSION:
			fx.sorcery.particles.blast_charge(field.position,minf(1.,charge/1.65),dt)
			fx.sorcery.charge(field,charge,meteor_plan[0].at,meteor_plan[0].source)
			if charge>=1.65: release_cast()
		elif slot in [Arts.SINGULARITY,Arts.TORNADO]:
			if slot==Arts.TORNADO:
				var sight:=_wind_sight()
				if wind_direction.angle_to(-sight.basis.z)>.012 or wind_eye.distance_to(sight.origin)>.12:
					wind_direction=-sight.basis.z
					wind_eye=sight.origin
					wind_goal=player.target()
				field_anchor=field_anchor.lerp(wind_goal,1.-exp(-4.*dt))
				field.position=_ground_point(field_anchor)
				if tick<=0:
					wind_burning=_wind_on_fire(field.position)
					if place=="meadow": land.river.disturb(land,field.position,1.75,.91)
				fx.sorcery.wind(field,charge,wind_burning)
			else:
				fx.sorcery.Forms.hole_step(field.get_node("Accretion"),charge,fx.sorcery.Emission.FIELD_SCALE)
			fx.sorcery.particles.draw_field(slot,field.position+Vector3.UP*(6.3 if slot==Arts.SINGULARITY else 0.),charge,fx.sorcery.heat,dt)
			var center:Vector3=field.position+Vector3.UP*(6.3 if slot==Arts.SINGULARITY else 3.5)
			var radius:=lerpf(4.9,10.6,smoothstep(0,.85,charge)) if slot==Arts.TORNADO else 10.6
			ruins.vortex(center,radius,dt,slot==Arts.TORNADO)
			if tick<=0:
				tick=.10
				elements.hit(self,slot,field_anchor,minf(6.,radius),1.,slot==Arts.TORNADO and wind_burning)
				trial.strike(field_anchor,6.,1.7)
		elif slot in [Arts.GROWTH,Arts.FROST] and tick<=0:
			tick=.16
			_brush(player.target())
	if not time_stopped and not cleave_mode:
		if site: site.step(self,dt)
		if dance.playing() or dance.short_stroke>0.: dance.step(self,dt)
		if place=="meadow":
			if not (held and slot==Arts.TIME):
				keep.advance(self,dt)
			flight.visible=not keep.cabin.aboard()
			flight.step(self,dt)
			guests.step(dt,flight.view(self),elements)
			land.river.buoyancy(land,ruins,dt)
			if xr_active():
				for role:XRController3D in [xr.support_hand,xr.action_hand]:
					land.river.finger(land,role.tracker,xr.hands.hand_point(role),dt)
			land.river.advance(dt)
			var tips:=[]
			if xr_active():
				for hand:XRController3D in [xr.support_hand,xr.action_hand]: tips.append(xr.hands.hand_point(hand))
			land.reeds.step(dt,player.position,tips)
			player.avatar.rig.wet(land.river.depth(land,player.position),dt)
			var gust:=Vector4.ZERO
			if slot==Arts.TORNADO and is_instance_valid(field):
				gust=Vector4(field.position.x,field.position.z,6.,minf(1.,charge))
			if gust==Vector4.ZERO and keep.grasp.pressure.length()>1.:
				var p:=keep.origin-keep.grasp.pressure.normalized()*3.
				gust=Vector4(p.x,p.z,13.,minf(1.,keep.grasp.pressure.length()*.13))
			land.advance_weather(dt,flight.opening,flight.evening,player.position,gust)
			_meadow_light()
		player.avatar.fabric(dt,self)
		if place=="arena": land.keeper.finish_pose(dt,Vector3.ZERO)
		for i in range(pending.size()-1,-1,-1):
			var e:=pending[i]
			var previous:float=e.remaining
			e.remaining-=dt
			if e.slot==Arts.WATER:
				if aqua.travel(self,e,previous): pending.remove_at(i)
			elif e.has("meteor_id"):
				if _advance_star(e,previous): pending.remove_at(i)
			else:
				var duration:float=e.get("duration",.5)
				var age:=clampf(duration-float(e.remaining),0.,duration)
				var from:Vector3=e.get("source",e.at-e.dir*34.*duration)
				var at:=from.lerp(e.at,age/duration)
				if e.slot==Arts.FIRE:
					at.y+=1.6*age*(duration-age)
					fx.sorcery.particles.fire_trail(at,(Vector3(e.at)-from)/duration,e.power,age,dt)
				elif e.slot==Arts.WIND:
					fx.sorcery.particles.gust(_ground_point(at),e.dir,e.power,age,dt)
				if e.remaining<=0:
					_impact(e.slot,e.at,e.power,e.dir)
					pending.remove_at(i)
		aqua.present(self)
		fire_tick+=dt
		if fire_tick>=.20:
			for p: Vector3 in land.tick_fire(fire_tick):
				fx.flame(p)
			fx.show_fire(land,player.global_position)
			elements.environmental_tick(self,fire_tick)
			ruins.burn_timber(land.fires)
			fire_tick=0.
		trial.step(dt,player)
		if trial.phase!=last_trial_phase and trial.phase in ["won","lost"]:
			note("讨伐完成 · 狂暴山猪" if trial.phase=="won" else "讨伐失败 · 可再次挑战")
		last_trial_phase=trial.phase
		ruins.settle_supports()
		fx.step(dt)
		fx.sorcery.advance(dt,pending)
		land.refresh_texture()
		elements.advance_coats(dt)
		appearance.sync(elements)
		recording_clock+=dt
		if recording_clock>=.22:
			recording_clock=0.
			history.append(_snapshot())
			if history.size()>80:
				history.pop_front()
	hud.queue_redraw()

func _snapshot() -> Dictionary:
	return {"region":site.capture_region() if site else {},"atmosphere":rite.capture() if place=="meadow" else {},"elements":elements.capture(),"fire_clock":fire_tick,"moisture":land.moisture.duplicate(),"land_rng":land.rng.state,"ruins_rng":ruins.rng.state,
		"meadow":flight.capture() if place=="meadow" else {}, "weather":land.weather_time,
		"weeds":land.reeds.capture() if place=="meadow" else [],
		"fish":land.shoal.capture() if place=="meadow" else [],
		"howl_castle":keep.capture() if place=="meadow" else {},
		"visitors":guests.capture() if place=="meadow" else {},
		"water":land.river.capture() if place=="meadow" else {},
		"particles":fx.sorcery.particles.capture(),"sprouts":fx.sorcery.sprouts.duplicate(true),"impacts":fx.sorcery.impacts.duplicate(true),"trial":trial.capture(),"structure":ruins.capture(),"pixels":land.image.get_data(),"fires":land.fires.duplicate(),"pending":pending.duplicate(true)}

func _restore(frame:Dictionary) -> void:
	player.avatar.rig.reset_fabric()
	if site: site.restore_region(frame.region)
	if place=="meadow":
		rite.restore(self,frame.get("atmosphere",{}))
		flight.restore(frame.meadow)
		guests.restore(frame.visitors)
		keep.effects.silence()
		keep.restore(self,frame.get("howl_castle",{}))
		land.weather_time=frame.weather
		land.advance_weather(0.,flight.opening,flight.evening)
		_meadow_light()
	fire_tick=frame.fire_clock
	land.moisture=frame.moisture.duplicate()
	land.rng.state=frame.land_rng
	ruins.rng.state=frame.ruins_rng
	elements.restore(frame.elements)
	appearance.sync(elements)
	trial.restore(frame.trial)
	ruins.restore(frame.structure)
	land.restore_snapshot(frame.pixels,frame.fires)
	if place=="meadow":
		land.river.restore(frame.water)
		land.shoal.restore(land,frame.fish)
		land.reeds.restore(frame.weeds)
	pending.assign(frame.pending.duplicate(true))
	aqua.present(self)
	fx.sorcery.particles.restore(frame.get("particles",{}))
	fx.show_fire(land,player.global_position)
	fx.sorcery.restore(frame.get("impacts",[]),pending,frame.get("sprouts",{}))

func _notification(what:int) -> void:
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and mode=="play" and is_instance_valid(hud) and hud.game!=null:
		menu()

func near_crystal() -> bool:
	return shrine_index>=0 and not ruins.hidden.has(shrine_index) and player.position.distance_to(ruins.pieces[shrine_index].position)<3.7

func _update_atmosphere(dt:float) -> void:
	var goal:=0.
	if time_stopped or cleave_mode: goal=.56
	if held and slot in [Arts.SINGULARITY,Arts.TORNADO,Arts.EXPLOSION,Arts.TIME]:
		goal=minf(1.,charge*1.5)
	var show_clock:bool=time_stopped or (held and slot==Arts.TIME and charge>=.32)
	if show_clock and not is_instance_valid(time_glyph):
		time_glyph=preload("res://scripts/gameplay/spell_form.gd").new()
		fx.add_child(time_glyph)
		time_glyph.build(Arts.TIME)
		time_glyph.scale=Vector3.ONE*144.
		time_glyph.position=player.position+Vector3.UP*48.
		time_glyph.marker.rotation=Vector3.ZERO
		time_motes=fx.sorcery.Forms.time_motes(time_glyph,player.position,_ground_point)
		time_hands=.9
	elif not show_clock and is_instance_valid(time_glyph):
		time_glyph.queue_free()
		time_glyph=null
	if is_instance_valid(time_glyph):
		time_glyph.age+=dt
		var backwards:=held and slot==Arts.TIME and charge>=.32
		if backwards and history.size()>1: time_hands-=dt*4.6
		fx.sorcery.Forms.clock_step(time_glyph.marker,time_glyph.age,backwards)
		time_glyph.marker.set_instance_shader_parameter("uHands",time_hands)
		time_glyph.marker.set_instance_shader_parameter("uSpin",(.9-time_hands)*.087)
		time_motes.material_override.set_shader_parameter("uReal",time_glyph.age)
		time_motes.material_override.set_shader_parameter("uOn",minf(1.,time_glyph.age*9.))
	if is_equal_approx(spell_shadow,goal) and goal==0.: return
	spell_shadow=move_toward(spell_shadow,goal,dt*1.8)
	sun.light_energy=(1.12 if place=="arena" else .72)*(1.-.5*spell_shadow)
	var tint:=Vector3(.49,.43,.69)
	var haze:=Color("#797ba1")
	match slot:
		Arts.EXPLOSION:
			tint=Vector3(.76,.32,.18)
			haze=Color("#ac735b")
		Arts.TORNADO:
			tint=Vector3(.37,.45,.54)
			haze=Color("#717c89")
	sky_material.set_shader_parameter("spell_filter",tint)
	environment.fog_light_color=Color("#b7d5e1").lerp(haze,spell_shadow)
	sky_material.set_shader_parameter("eclipse",spell_shadow)

func _sky_fill(enabled:bool) -> void:
	# 晴空映光 uses the existing painted sky for diffuse fill and glossy reflections.
	# Only change radiance settings at style/region boundaries.
	environment.ambient_light_source=Environment.AMBIENT_SOURCE_SKY if enabled else Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_sky_contribution=.54 if enabled else 0.
	environment.reflected_light_source=Environment.REFLECTION_SOURCE_SKY if enabled else Environment.REFLECTION_SOURCE_DISABLED
	environment.ssao_enabled=enabled and not xr_active() and RenderingServer.get_current_rendering_method()=="forward_plus"
	sky_material.set_shader_parameter("castle_palette",enabled)
	sun.directional_shadow_blend_splits=enabled
	sun.shadow_blur=1.5 if enabled else 1.
	if not enabled:sun.rotation_degrees=Vector3(-49,-37,0)

func _meadow_light() -> void:
	var dusk:=smoothstep(0.,1.,flight.evening)
	var morning:=smoothstep(0.,1.,flight.opening)
	var ambient:Color=[Color("#c3dbea"),Color("#abd0fa"),Color("#d4dee5")][paint_style]
	var daylight:Color=[Color("#fff1cf"),Color("#fff4d4"),Color("#ffefdb")][paint_style]
	var haze:Color=[Color("#a3cee6"),Color("#b3def5"),Color("#bfd6dc")][paint_style]
	var power:float=[.96,1.35,.91][paint_style]
	var mapped:=paint_style==1
	var shower:=clampf(rite.rain,0.,1.) if mapped else 0.
	if mapped:
		var ray:=Vector3(-9.-23.*dusk,34.-18.*dusk,38.-46.*dusk)
		sun.basis=Basis.looking_at(-ray,Vector3.UP)
		sky_material.set_shader_parameter("drift",land.weather_time)
		sky_material.set_shader_parameter("rain_cover",shower)
	environment.fog_density=lerpf(.034,.00145+.006*shower if mapped else .0044,morning)
	environment.ambient_light_color=ambient.lerp(Color("#c1aeed"),dusk)
	environment.ambient_light_energy=lerpf(.51 if mapped else .48,.44,dusk)+.12*shower
	sun.light_color=daylight.lerp(Color("#ff9a50") if mapped else Color("#ffb780"),dusk)
	sun.light_energy=lerpf(power,1.08 if mapped else .81,dusk)*(1.-.65*shower)*(1.-.5*spell_shadow)
	if sky_material.get_shader_parameter("evening")!=dusk:
		sky_material.set_shader_parameter("evening",dusk)
	if spell_shadow<=0.:
		environment.fog_light_color=haze.lerp(Color("#ffb294"),dusk).lerp(Color("#cbd9e5"),shower)
	keep.cabin.sunlit.apply(self)
