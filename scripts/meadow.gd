extends Node3D

const Landscape=preload("res://scripts/world/landscape.gd")
const Structures=preload("res://scripts/world/structures.gd")
const Player=preload("res://scripts/gameplay/player.gd")
const Arts=preload("res://scripts/gameplay/arts.gd")
const Effects=preload("res://scripts/gameplay/effects.gd")
const Sound=preload("res://scripts/gameplay/audio.gd")
const Interface=preload("res://scripts/ui/interface.gd")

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
var was_started:=false
var time_before_cut:=false
var menu_drag := false
var menu_drag_y := 0.

func _ready() -> void:
	_light()
	add_child(land)
	land.generate()
	add_child(ruins)
	ruins.build()
	add_child(fx)
	add_child(trial)
	trial.build(fx)
	shrine_index=ruins.groups.rfind("waystone")
	add_child(player)
	player.position=Vector3(.2,.03,11.4)
	player.build()
	player.avatar.select(Arts.tint(slot),false)
	add_child(vista)
	vista.fov=60
	vista.far=260
	vista.position=Vector3(5.3,3.55,14.8)
	vista.look_at(Vector3(-1.2,2.9,-9.2))
	vista.current=true
	add_child(sound)
	sound.build()
	add_child(hud)
	hud.game=self
	if OS.has_feature("visionos"):
		xr=MeadowXR.new()
		player.add_child(xr)
		if xr.setup(self, XRServer.find_interface("visionOS")):
			player.xr=xr
			player.first_hand.visible=false
		else:
			push_error("未能初始化 visionOS 沉浸视图")
	initial_state=_snapshot()
	history.append(initial_state)
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func _light() -> void:
	var env:=environment
	env.background_mode=Environment.BG_SKY
	env.sky=Sky.new()
	var sky:=sky_material
	sky.shader=preload("res://shaders/sky.gdshader")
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
	if time_stopped or cleave_mode or held or trial.melee_cd>0.: return
	player.avatar.swing_sword()
	trial.melee(player)
	sound.play(Arts.CLEAVE)

func start_trial() -> void:
	if near_crystal() and not trial.active() and not time_stopped and not cleave_mode:
		trial.start(ruins.pieces[shrine_index].position)
		note("试炼开始 · 讨伐狂暴山猪")

func begin() -> void:
	was_started=true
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
	cancel_cast()
	mode="pause"
	hud.refresh_portrait()
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func book() -> void:
	cancel_cast()
	mode="book"
	_set_pause(true)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE

func reset_meadow() -> void:
	cancel_cast()
	fx.clear_transients()
	ruins.trim_future(initial_state.structure.count)
	_restore(initial_state)
	time_stopped=false
	history.assign([initial_state])
	recording_clock=0
	fire_tick=0
	player.position=Vector3(.2,.03,11.4)
	player.velocity=Vector3.ZERO
	player.rotation.y=0
	player.pitch=-.075
	player.update_camera(0)
	select_slot(Arts.FIRE)
	begin()
	note("原野已复原")

func select_slot(i:int) -> void:
	cancel_cast()
	if xr_active(): xr.sword_mode=false
	slot=posmod(i,Arts.LIST.size())
	player.avatar.select(Arts.tint(slot),slot==Arts.CLEAVE)
	hud.queue_redraw()

func note(msg:String) -> void:
	status=msg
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
	if event is InputEventKey and event.pressed and not event.echo:
		var key:int=event.physical_keycode
		if key==0:
			key=event.keycode
		if key==KEY_M:
			sound.muted=not sound.muted
			note("声音关闭" if sound.muted else "声音开启")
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
				start_trial()
			KEY_F: swing_sword()
			KEY_SPACE: player.jump_requested=true
			KEY_SHIFT: player.try_dash()
			KEY_R: ask_reset()
			_:
				if key>=KEY_1 and key<=KEY_9:
					select_slot(key-KEY_1)
	if xr_active(): return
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
				start_cast()
			else:
				release_cast()

func start_cast() -> void:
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
	if mode!="play":
		hud.queue_redraw()
		return
	if xr_active(): xr.sync_body()
	if not cleave_mode:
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
	sun.light_energy=lerpf(.72,.36,spell_shadow)
	environment.fog_light_color=Color("#b7d5e1").lerp(Color("#797ba1"),spell_shadow)
	sky_material.set_shader_parameter("eclipse",spell_shadow)
