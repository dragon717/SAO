extends SceneTree

var game
var checks:=0
var failures:=0

func _initialize() -> void: call_deferred("run")

func check(ok:bool,label:String) -> void:
	checks+=1
	if ok: print("PASS  ",label)
	else:
		failures+=1
		printerr("FAIL  ",label)

func frames(n:int) -> void:
	for i in n: await physics_frame

func key(code:int) -> void:
	for pressed in [true,false]:
		var e:=InputEventKey.new()
		e.physical_keycode=code
		e.pressed=pressed
		Input.parse_input_event(e)
		Input.flush_buffered_events()

func button(pressed:bool,which:=MOUSE_BUTTON_LEFT) -> void:
	var e:=InputEventMouseButton.new()
	e.button_index=which
	e.pressed=pressed
	root.push_input(e,true)

func aim(p:Vector3) -> void:
	var d:Vector3=game.player.eye.global_position.direction_to(p)
	game.player.rotation.y=atan2(-d.x,-d.z)
	game.player.pitch=asin(d.y)
	game.player.update_camera(0)

func reset_world() -> void:
	key(KEY_R)
	key(KEY_ENTER)
	await frames(5)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=true
	await frames(4)
	key(KEY_ENTER)
	var pier:=Vector3(-3.25,2.1,-11)
	aim(pier)
	key(KEY_5)
	button(true)
	await frames(25)
	var rings:=game.field.get_node("Rings") as Node3D
	check(rings.get_child_count()==6 and game.fx.sorcery.focus_light.visible,"Six original seals gather above the illuminated target")
	check(rings.get_child(0).get_instance_shader_parameter("written")>0 and not rings.get_child(5).visible,"The lowest seal is written before the highest one")
	button(false)
	await frames(3)
	check(game.pending.is_empty() and not game.ruins.loose.is_empty() and game.fx.sorcery.impacts.size()==1,"Early release remains a single local blast")
	await reset_world()
	aim(pier)
	key(KEY_5)
	button(true)
	await frames(78)
	check(game.field.get_node("Omen").visible,"First meteor becomes visible during the last casting beat")
	button(true,MOUSE_BUTTON_RIGHT)
	button(false,MOUSE_BUTTON_RIGHT)
	button(false)
	await frames(34)
	check(game.pending.is_empty() and game.ruins.loose.is_empty() and not game.fx.sorcery.focus_light.visible,"Canceling a charge leaves no pending hit or light")
	button(true)
	await frames(108)
	check(not game.held and game.pending.size()==2 and game.fx.sorcery.impacts.size()==1,"Full charge lands the first star and schedules two distinct flights")
	var first_loose:int=game.ruins.loose.size()
	check(first_loose>0,"First collision detaches real architectural pieces")
	var shot_ids:Array=game.pending.map(func(s):return s.meteor_id)
	var remaining:float=game.pending[0].remaining
	var flash_age:float=game.fx.sorcery.impacts[0].age
	var cloud=game.fx.sorcery.blast_models.values()[0]
	check(cloud.get_node("Billows").multimesh.instance_count==84,"The primary blast contains its cap, stem and ground skirt")
	var pool=game.fx.sorcery.particles
	var frozen:=pool.positions.duplicate() as PackedVector3Array
	key(KEY_8)
	button(true)
	button(false)
	await frames(25)
	check(is_equal_approx(game.pending[0].remaining,remaining) and is_equal_approx(game.fx.sorcery.impacts[0].age,flash_age) and pool.positions==frozen,"Time stop freezes the flights, expanding cloud and individual particles")
	button(true)
	button(false)
	var centers:Dictionary={}
	for i in 82:
		for hit in game.fx.sorcery.impacts: centers[hit.seed]=hit.point
		await frames(1)
	check(game.pending.is_empty() and centers.size()==3 and game.ruins.loose.size()>first_loose,"Three staggered collisions remove additional supports")
	check(centers.has(shot_ids[0]) and centers.has(shot_ids[1]) and Vector3(centers[shot_ids[0]]).distance_to(centers[shot_ids[1]])>2.,"Follow-up impacts reach different locations")
	button(true)
	for i in 60:
		await frames(1)
		if game.charge>.32 and game.pending.size()==2: break
	button(false)
	check(game.pending.size()==2 and game.fx.sorcery.meteors.has(shot_ids[0]) and game.fx.sorcery.meteors.has(shot_ids[1]),"Rewind rebuilds the visible meteors from the restored pending attacks")
	await frames(90)
	check(game.pending.is_empty() and game.fx.sorcery.meteors.is_empty(),"Restored attacks complete once and return their visuals")
	await reset_world()
	game.player.position=Vector3(-3,.06,4)
	await frames(4)
	aim(Vector3(-5.15,.7,-3.7))
	key(KEY_1)
	button(true)
	await frames(26)
	button(false)
	await frames(48)
	key(KEY_7)
	button(true)
	await frames(24)
	var locked_anchor:Vector3=game.field_anchor
	await frames(45)
	check(game.fx.sorcery.heat>.7 and game.fx.sorcery.focus_light.light_color.r>.8,"Tornado entrains an actual fire cell and warms its light")
	check(game.field_anchor.distance_to(locked_anchor)<.08 and not game.ruins.loose.is_empty(),"Wind holds its ground target while the roof it tore away moves")
	check(game.field.get_node("Circle2").visible,"Three seals appear while the wind gathers")
	await frames(47)
	var dust=game.fx.sorcery.particles
	check(dust.batches[0].visible_instance_count>0 and dust.batches[1].visible_instance_count>0 and dust.grains.size()<=dust.LIMIT,"The burning vortex carries both opaque debris and luminous particles")
	aim(Vector3(5,0,4))
	await frames(36)
	check(game.field_anchor.distance_to(locked_anchor)>3.,"Moving the aim steers the active wind column")
	button(false)
	await reset_world()
	check(game.fx.sorcery.meteors.is_empty() and game.fx.sorcery.impacts.is_empty() and game.fx.sorcery.count==0 and not game.fx.sorcery.focus_light.visible,"Reset clears debris effects, cast lights and outstanding impacts")
	key(KEY_TAB)
	await frames(4)
	check(game.hud.previews.models.size()==9 and game.hud.previews.render_target_update_mode==SubViewport.UPDATE_ALWAYS,"Spell book renders one shared live nine-form atlas")
	var ice=game.hud.previews.models[1]
	ice.animate(.02)
	var seed_height:float=ice.accents[0].scale.y
	ice.animate(1.4)
	var peak:float=ice.accents[0].scale.y
	ice.animate(2.98)
	check(peak>seed_height*3 and ice.accents[0].scale.y<peak*.25,"Ice grows and melts within the glass preview")
	var air=game.hud.previews.models[2]
	air.animate(.12)
	var column:float=air.core.scale.y
	air.animate(1.65)
	var breeze:float=air.core.scale.y
	air.animate(2.94)
	check(column>breeze*2 and air.orbit.visible and air.orbit.scale.x>.7,"Air cycles from funnel to wind band to orb")
	key(KEY_2)
	aim(Vector3(0,0,2))
	button(true)
	await frames(13)
	button(false)
	var actual=game.fx.sorcery.sprout_models.values()[0]
	check(actual.get_script()==ice.get_script() and actual.accents[0].material_override==ice.accents[0].material_override,"Ice on the ground and ice in the menu use the same model and material")
	var saved:Dictionary=pool.capture()
	var samples:PackedVector3Array=saved.positions.duplicate()
	pool.step(.16)
	pool.restore(saved)
	check(pool.positions==samples and pool.grains.size()==samples.size() and pool.velocities.size()==samples.size(),"Restoring a particle snapshot reproduces every live position with its velocity")
	game.cancel_cast()
	check(not game.fx.sorcery.stream.visible and not game.fx.sorcery.hand_light.visible,"Canceling a poured spell removes its beam and hand light")
	print("%d sorcery checks, %d failed"%[checks,failures])
	game.queue_free()
	await process_frame
	quit(1 if failures else 0)
