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
var place := "meadow"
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
var ruins:=Structures.new()
var player:=Player.new()
var fx:=Effects.new()
var sound:=Sound.new()
var hud:=Interface.new()
var vista:=Camera3D.new()
var sun:=DirectionalLight3D.new()
var sky_material:=ShaderMaterial.new()
var environment:=Environment.new()
var spell_shadow:=0.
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
var field_anchor:=Vector3.ZERO
var pending:Array[Dictionary]=[]
var history:Array[Dictionary]=[]
var recording_clock:=0.
var rewind_clock:=0.
var rewind_did_step:=false
var initial_state: Dictionary
var status:=""
var status_time:=0.
var glass_return:="title"
var glass_time:=0.
var glass_vista:=Transform3D.IDENTITY
var loading_detail:="正在准备空间"
var was_started:=false
var time_before_cut:=false
var menu_drag := false
var menu_drag_y := 0.
var menu_close_drag:=false
var menu_close_distance:=0.

var desktop_instance: TCPServer

func _ready() -> void:
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--sao-instance-port="):
			var port:=argument.trim_prefix("--sao-instance-port=").to_int()
			desktop_instance=TCPServer.new()
			if port<1024 or port>65535 or desktop_instance.listen(port,"127.0.0.1")!=OK:
				printerr("无法占用 SAO 桌面启动端口 ",port)
				set_physics_process(false)
				get_tree().quit(1)
				return
			break
	_light()
	add_child(scene_root)
	add_child(fx)
	add_child(player)
	player.position=spawn_point()
	player.build()
	player.avatar.select(Arts.tint(slot),false)
	add_child(vista)
	vista.fov=60
	vista.far=260
	vista.position=Vector3(5.3,3.55,14.8)
	vista.look_at(Vector3(-1.2,2.9,-9.2))
	vista.current=true
	add_child(sound)
	add_child(hud)
	hud.game=self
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
		loading_detail="正在载入风见原野"
		hud.queue_redraw()
		if DisplayServer.get_name()!="headless": await RenderingServer.frame_post_draw
		await get_tree().process_frame
		print("SAO UI ready at ",Time.get_ticks_msec()," ms since engine start")
	scene_root.add_child(land)
	land.generate()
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
	mode="title"
	print("SAO world ready at ",Time.get_ticks_msec()," ms; world setup ",Time.get_ticks_msec()-started," ms")
	initial_state=_snapshot()
	history.append(initial_state)
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	if "--glass-lab" in OS.get_cmdline_user_args(): open_glass_lab()

func _light() -> void:
	var env:=environment
	env.background_mode=Environment.BG_SKY
	env.sky=Sky.new()
	var sky:=sky_material
	sky.shader=preload("res://shaders/sky.gdshader")
	sky.set_shader_parameter("linear_output",RenderingServer.get_current_rendering_method()!="gl_compatibility")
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
	match place:
		"arena": return Vector3(0,.05,9)
		"room": return Vector3(0,.05,0)
	return Vector3(.2,.03,11.4)

func travel_to(destination: String) -> bool:
	if destination==place or destination not in ["meadow","arena","room"]: return false
	if destination=="room" and (not xr_active() or not xr.set_mixed(true)):
		note("当前设备未提供透视模式")
		return false
	if place=="room" and not xr.set_mixed(false): return false
	cancel_cast()
	fx.clear_transients()
	sleeping_places[place]={"root":scene_root,"land":land,"ruins":ruins,"trial":trial,"initial":initial_state,
		"frame":_snapshot(),"history":history,"stopped":time_stopped,"pose":player.transform,"pitch":player.pitch}
	remove_child(scene_root)
	place=destination
	if sleeping_places.has(place):
		var saved:Dictionary=sleeping_places[place]
		sleeping_places.erase(place)
		scene_root=saved.root
		land=saved.land
		ruins=saved.ruins
		trial=saved.trial
		initial_state=saved.initial
		history=saved.history
		add_child(scene_root)
		time_stopped=saved.stopped
		_restore(saved.frame)
		player.transform=saved.pose
		player.pitch=saved.pitch
	else:
		scene_root=Node3D.new()
		add_child(scene_root)
		land=MixedRoom.new() if place=="room" else SkyArena.new()
		ruins=Structures.new()
		trial=FieldTrial.new()
		scene_root.add_child(land)
		land.generate()
		scene_root.add_child(ruins)
		ruins.build(place)
		scene_root.add_child(trial)
		trial.build(fx)
		pending.clear()
		time_stopped=false
		initial_state=_snapshot()
		history=[initial_state]
		player.position=spawn_point()
		player.rotation.y=0
		player.pitch=-.06
	shrine_index=ruins.groups.rfind("waystone")
	fx.show_fire(land)
	player.velocity=Vector3.ZERO
	player.update_camera(0)
	# Eliminate spells and counters carried across the transition.
	recording_clock=0
	fire_tick=0
	last_trial_phase=trial.phase
	if is_instance_valid(time_glyph):
		time_glyph.queue_free()
		time_glyph=null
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
	begin()
	note({"arena":"已转移至回廊竞技场","room":"已进入现实空间试炼","meadow":"已返回风见原野"}[place])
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

func equip_sword() -> void:
	if not gear.carried("sword"):
		note("先拾回地上的单手剑")
		return
	cancel_cast()
	single_sword=true
	if xr_active(): xr.sword_mode=true
	player.avatar.select(Arts.tint(Arts.CLEAVE),true)
	begin()
	note("已装备单手剑")

func open_glass_lab() -> void:
	glass_return=mode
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
	vista.global_transform=glass_vista
	if glass_return=="title":
		mode="title"
	else:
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
	if not gear.carried("sword"): return
	if time_stopped or cleave_mode or held or trial.melee_cd>0.: return
	player.avatar.swing_sword()
	trial.melee(player)
	sound.play(Arts.CLEAVE)

func start_trial() -> void:
	if near_crystal() and not trial.active() and not time_stopped and not cleave_mode:
		trial.start(ruins.pieces[shrine_index].position)
		if place=="room": trial.actor.position=Vector3(0,.08,-2.4)
		note("试炼开始 · 讨伐狂暴山猪")

func begin() -> void:
	was_started=true
	menu_close_drag=false
	mode="play"
	if not xr_active():
		player.camera.current=true
	_set_pause(time_stopped)
	if not xr_active(): Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	hud.queue_redraw()

func _set_pause(stop:bool) -> void:
	ruins.set_stopped(stop)

func menu() -> void:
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
	gear.recover(self,true)
	cancel_cast()
	fx.clear_transients()
	ruins.trim_future(initial_state.structure.count)
	_restore(initial_state)
	time_stopped=false
	history.assign([initial_state])
	recording_clock=0
	fire_tick=0
	player.position=spawn_point()
	player.velocity=Vector3.ZERO
	player.rotation.y=0
	player.pitch=-.075
	player.update_camera(0)
	select_slot(Arts.FIRE)
	begin()
	note({"meadow":"原野已复原","arena":"竞技场已复原","room":"现实空间试炼已复原"}[place])

func select_slot(i:int) -> void:
	if not gear.carried("staff"):
		note("先拾回地上的元素杖")
		return
	cancel_cast()
	single_sword=false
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
	menu_drag=false
	if is_instance_valid(field):
		fx.end_field(field)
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
	if event is InputEventKey and event.pressed and not event.echo:
		var key:int=event.physical_keycode
		if key==0:
			key=event.keycode
		if key==KEY_M:
			sound.muted=not sound.muted
			note("声音关闭" if sound.muted else "声音开启")
			return
		if mode=="pause" and not hud.pending_item.is_empty():
			if key==KEY_ESCAPE: hud.pending_item=""
			elif key in [KEY_ENTER,KEY_KP_ENTER]: hud.accept_item()
			return
		if mode=="glass_lab":
			if key>=KEY_1 and key<=KEY_3: hud.glass.variant=key-KEY_1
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
		if mode!="play":
			if key==KEY_ENTER or key==KEY_KP_ENTER:
				if mode=="book":
					select_slot(hud.book_index)
				begin()
			elif key in [KEY_ESCAPE,KEY_TAB,KEY_P]:
				if was_started:
					begin()
				elif mode=="book":
					mode="title"
			elif mode=="book" and key>=KEY_1 and key<=KEY_9:
				select_slot(key-KEY_1)
				begin()
			return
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
				if not gear.retrieve(self,gear.nearest(self,player.global_position,1.65)): start_trial()
			KEY_F: swing_sword()
			KEY_SPACE: player.jump_requested=true
			KEY_SHIFT: player.try_dash()
			KEY_R: ask_reset()
			_:
				if key>=KEY_1 and key<=KEY_9:
					select_slot(key-KEY_1)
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
			hud.hover_at(event.position)
		if event is InputEventMouseButton and event.button_index==MOUSE_BUTTON_LEFT and event.pressed:
			hud.click(event.position)
		return
	if event is InputEventMouseMotion:
		if menu_drag:
			menu_drag_y=maxf(0.,menu_drag_y+event.relative.y)
			if menu_drag_y>=80:
				menu()
		elif drawing:
			line_end=event.position
		elif not cleave_mode:
			player.turn(event.relative)
	if event is InputEventMouseButton:
		if event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			select_slot(slot+(-1 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1))
		elif event.button_index==MOUSE_BUTTON_RIGHT:
			var can_open := not cleave_mode and not held
			if event.pressed: cancel_cast()
			menu_drag=event.pressed and can_open
			menu_drag_y=0.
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
	if slot in [Arts.EXPLOSION,Arts.SINGULARITY,Arts.TORNADO]:
		field=fx.field(slot,field_anchor,Arts.tint(slot))
		if slot!=Arts.EXPLOSION:
			sound.play(slot)

func release_cast() -> void:
	if not held: return
	var p:=player.target()
	var power:=clampf(charge/1.25,0,1)
	match slot:
		Arts.FIRE,Arts.WIND:
			var from:=player.cast_origin()
			var delay:=clampf(from.distance_to(p)/34.,.065,.78)
			fx.bolt(from,p,Arts.tint(slot),.14+.22*power,delay)
			pending.append({"at":p,"remaining":delay,"slot":slot,"power":power,"dir":(p-from).normalized()})
		Arts.FROST,Arts.GROWTH:
			_brush(p)
		Arts.EXPLOSION:
			_impact(slot,field_anchor,power,Vector3.ZERO)
		Arts.SINGULARITY:
			ruins.blast(field_anchor+Vector3.UP*6.3,10.,7.+5.*power)
			fx.burst(field_anchor+Vector3.UP*6.3,Arts.tint(slot),1.55)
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
		fx.end_field(field)
	field=null
	held=false
	charge=0

func _brush(p:Vector3) -> void:
	var ice:=slot==Arts.FROST
	if ice: trial.strike(p,2.3,2.,true)
	land.paint(p,2.4,Landscape.FROST if ice else Landscape.BLOOM)
	var from:=player.cast_origin()
	fx.bolt(from,p,Arts.tint(slot),.085,.15)
	for i in 8:
		var a:=fx.rng.randf()*TAU
		var off:=Vector3(cos(a),0,sin(a))*fx.rng.randf_range(.1,2.0)
		fx.spark(p+off,Vector3.UP*fx.rng.randf_range(.65,2.),Arts.tint(slot),.07,.46,1.)

func _impact(art:int,p:Vector3,power:float,dir:Vector3) -> void:
	match art:
		Arts.FIRE:
			land.paint(p,1.3+2.0*power,Landscape.ASH,true)
			ruins.blast(p,1.3+1.3*power,3.+power*2.)
		Arts.WIND:
			ruins.blast(p,3.6+4.0*power,6.+8.*power,(dir+Vector3.UP*.52).normalized())
		Arts.EXPLOSION:
			land.paint(p,3.4+4.0*power,Landscape.ASH,true)
			ruins.blast(p,4.8+5.2*power,7.4+6.5*power)
			player.shake=.8
	trial.strike(p,3.3+power*2.7,14.+power*18. if art!=Arts.EXPLOSION else 36.+power*30.)
	fx.burst(p+Vector3.UP*.3,Arts.tint(art),1.+power)
	fx.pulse(p,Arts.tint(art),2.+power*3.)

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
	var hits:=ruins.cleave(origin,normal,aim,11.,ray_a,ray_b)
	for i in 32:
		var ray:=ray_a.slerp(ray_b,i/31.)
		var cut_hit:=player.trace(origin,origin+ray*48.)
		var pos:=origin+ray*origin.distance_to(aim)
		if not cut_hit.is_empty():
			pos=cut_hit.position
			if absf(pos.y-Landscape.height_at(pos.x,pos.z))<.8:
				land.paint(pos,.85,Landscape.ASH)
		fx.spark(pos,Vector3.UP*1.7,Arts.tint(slot),.17,.50,3.)
	if trial.active():
		var boar:Vector3=trial.actor.position+Vector3.UP*.67
		var delta := boar-origin
		var boar_dir := delta.normalized()
		var projected := boar_dir.slide(normal).normalized()
		if delta.length()<36 and absf(delta.dot(normal))<.9 and ray_a.angle_to(projected)+projected.angle_to(ray_b)<=ray_a.angle_to(ray_b)+.015:
			trial.strike(boar,1.5,66.)
	fx.burst(aim,Arts.tint(slot),1.65)
	player.shake=1.
	player.avatar.strike=1.
	sound.play(slot)
	hud.slash_flash=.38
	var was_stopped:=time_before_cut
	time_before_cut=false
	cancel_cast()
	time_stopped=was_stopped
	_set_pause(was_stopped)
	note("雷霆大斩 · 切开 %d 块构件"%hits if hits else "雷霆大斩")

func _physics_process(dt:float) -> void:
	status_time=maxf(0.,status_time-dt)
	hud.slash_flash=maxf(0.,hud.slash_flash-dt)
	hud.update_damage(dt)
	if mode=="glass_lab" and not xr_active():
		glass_time+=dt
		move_glass_view(glass_time)
	if mode!="play":
		hud.queue_redraw()
		return
	if not gear.drops.is_empty(): gear.recover(self,false)
	if xr_active():
		xr.sync_body()
		xr.turn_with_stick()
		xr.sample_swing(dt)
	if place=="arena": land.keeper.animate(dt,0.)
	if place=="arena" and player.position.y < -2.:
		player.position=spawn_point()
		player.velocity=Vector3.ZERO
	if place=="room":
		player.avatar.animate(dt,0.,minf(charge,1.))
	elif not cleave_mode:
		player.run(dt,minf(charge,1.),true)
	_update_atmosphere(dt)
	if held:
		charge+=dt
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
		if slot==Arts.EXPLOSION and charge>=1.65:
			release_cast()
		elif slot in [Arts.SINGULARITY,Arts.TORNADO]:
			if slot==Arts.TORNADO:
				field_anchor=field_anchor.lerp(player.target(),1.-exp(-4.*dt))
				field.position=field_anchor
			ruins.vortex(field_anchor+Vector3.UP*(6.3 if slot==Arts.SINGULARITY else 3.5),10.6,dt,slot==Arts.TORNADO)
			if tick<=0:
				tick=.10
				trial.strike(field_anchor,6.,1.7)
				var cell:=land.cell_at(field_anchor)
				if slot==Arts.TORNADO and land.fires.has(cell):
					for i in 9:
						var a:=fx.rng.randf()*TAU
						fx.flame(field_anchor+Vector3(cos(a),fx.rng.randf()*4.5,sin(a)),true)
		elif slot in [Arts.GROWTH,Arts.FROST] and tick<=0:
			tick=.16
			_brush(player.target())
	if not time_stopped and not cleave_mode:
		for i in range(pending.size()-1,-1,-1):
			var e:=pending[i]
			e.remaining-=dt
			if e.remaining<=0:
				_impact(e.slot,e.at,e.power,e.dir)
				pending.remove_at(i)
		fire_tick+=dt
		if fire_tick>=.20:
			for p: Vector3 in land.tick_fire(fire_tick):
				fx.flame(p)
			fx.show_fire(land)
			ruins.burn_timber(land.fires)
			fire_tick=0.
		trial.step(dt,player)
		if trial.phase!=last_trial_phase and trial.phase in ["won","lost"]:
			note("讨伐完成 · 狂暴山猪" if trial.phase=="won" else "讨伐失败 · 可再次挑战")
		last_trial_phase=trial.phase
		ruins.settle_supports()
		fx.step(dt)
		land.refresh_texture()
		recording_clock+=dt
		if recording_clock>=.22:
			recording_clock=0.
			history.append(_snapshot())
			if history.size()>80:
				history.pop_front()
	hud.queue_redraw()

func _snapshot() -> Dictionary:
	return {"trial":trial.capture(),"structure":ruins.capture(),"pixels":land.image.get_data(),"fires":land.fires.duplicate(),"pending":pending.duplicate(true)}

func _restore(frame:Dictionary) -> void:
	trial.restore(frame.trial)
	ruins.restore(frame.structure)
	land.restore_snapshot(frame.pixels,frame.fires)
	fx.show_fire(land)
	pending.assign(frame.pending.duplicate(true))

func _notification(what:int) -> void:
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and mode=="play" and is_instance_valid(hud) and hud.game!=null:
		menu()

func near_crystal() -> bool:
	return not ruins.hidden.has(shrine_index) and player.position.distance_to(ruins.pieces[shrine_index].position)<3.7

func _update_atmosphere(dt:float) -> void:
	var goal:=0.
	if time_stopped or cleave_mode: goal=.56
	if held and slot in [Arts.SINGULARITY,Arts.TORNADO,Arts.EXPLOSION,Arts.TIME]:
		goal=minf(1.,charge*1.5)
	var show_clock:bool=time_stopped or (held and slot==Arts.TIME and charge>=.32)
	if show_clock and not is_instance_valid(time_glyph):
		time_glyph=fx.sigil(6.5,Arts.tint(Arts.TIME))
		time_glyph.position=player.position-player.transform.basis.z*8.+Vector3.UP*6.8
		time_glyph.rotation.x=.25
	elif not show_clock and is_instance_valid(time_glyph):
		time_glyph.queue_free()
		time_glyph=null
	if is_instance_valid(time_glyph):
		time_glyph.rotation.y+=dt*.42
	if is_equal_approx(spell_shadow,goal): return
	spell_shadow=move_toward(spell_shadow,goal,dt*1.8)
	sun.light_energy=(1.12 if place=="arena" else .72)*(1.-.5*spell_shadow)
	environment.fog_light_color=Color("#b7d5e1").lerp(Color("#797ba1"),spell_shadow)
	sky_material.set_shader_parameter("eclipse",spell_shadow)
