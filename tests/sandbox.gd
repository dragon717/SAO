extends SceneTree

# Drive the shipping scene, keyboard and mouse bindings, physics, and the rewind buffer.
var game
var failed:=0
var assertions:=0

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool, description:String) -> void:
	assertions+=1
	if not ok:
		failed+=1
		printerr("FAIL  ",description)
	else:
		print("PASS  ",description)

func ticks(n:int) -> void:
	for i in n:
		await physics_frame

func key(code:int, pressed:=true) -> void:
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.pressed=pressed
	Input.parse_input_event(e)
	Input.flush_buffered_events()

func tap(code:int) -> void:
	key(code)
	key(code,false)

func mouse(pressed:bool, point:=Vector2(640,360), button:=MOUSE_BUTTON_LEFT) -> void:
	var e:=InputEventMouseButton.new()
	e.button_index=button
	e.position=point
	e.pressed=pressed
	root.push_input(e,true)

func aim(p:Vector3) -> void:
	var dir:Vector3=(p-game.player.eye.global_position).normalized()
	game.player.rotation.y=atan2(-dir.x,-dir.z)
	game.player.pitch=asin(dir.y)
	game.player.update_camera(0)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	if DisplayServer.get_name()!="headless":
		root.grab_focus()
		await ticks(55)
	await ticks(5)
	check(game.mode=="title" and game.ruins.pieces.size()>300,"Title loads the complete meadow")
	tap(KEY_ENTER)
	await ticks(3)
	check(game.mode=="play","Enter starts the sandbox")
	tap(KEY_ESCAPE)
	await ticks(4)
	mouse(true,Vector2(568,497))
	mouse(false,Vector2(568,497))
	await ticks(3)
	check(game.mode=="pause" and game.hud.category==4,"Round System icon opens its detail panel")
	mouse(true,Vector2(780,283))
	mouse(false,Vector2(780,283))
	check(game.sound.muted,"System sound row toggles audio")
	tap(KEY_M)
	mouse(true,Vector2(780,396))
	mouse(false,Vector2(780,396))
	await ticks(3)
	check(game.mode=="confirm" and game.ruins.frozen_world,"Reset opens the confirmation and keeps the world paused")
	mouse(true,Vector2(705,411))
	mouse(false,Vector2(705,411))
	check(game.mode=="pause","Red cancel button returns to the system menu")
	tap(KEY_ENTER)
	mouse(true,Vector2(640,360),MOUSE_BUTTON_RIGHT)
	var drag:=InputEventMouseMotion.new()
	drag.relative=Vector2(1,92)
	root.push_input(drag,true)
	mouse(false,Vector2(640,452),MOUSE_BUTTON_RIGHT)
	check(game.mode=="pause","Downward mouse gesture summons the menu")
	tap(KEY_ENTER)
	tap(KEY_3)
	tap(KEY_R)
	tap(KEY_ESCAPE)
	check(game.mode=="play" and game.slot==2,"Cancel from the R shortcut preserves the equipped skill")
	tap(KEY_R)
	await ticks(3)
	mouse(true,Vector2(575,411))
	mouse(false,Vector2(575,411))
	check(game.mode=="play" and game.slot==0,"Blue confirm button restores the meadow")
	var spawn:Vector3=game.player.position
	key(KEY_W)
	await ticks(36)
	key(KEY_W,false)
	check(game.player.position.z<spawn.z-1.5,"W travels forward on the actual ground")
	tap(KEY_SPACE)
	await ticks(8)
	check(game.player.position.y>.35,"Jump leaves the ground")
	tap(KEY_V)
	check(game.player.third_person and game.player.avatar.visible,"V selects the third-person rig")
	tap(KEY_V)
	check(not game.player.third_person and game.player.first_hand.visible,"V restores the first-person weapon")
	tap(KEY_TAB)
	check(game.mode=="book","Tab opens the manual")
	tap(KEY_2)
	check(game.mode=="play" and game.slot==1,"Manual number key equips frost and resumes")
	await ticks(45)
	var river:=Vector3(game.land.stream_x(3.),-.3,3)
	aim(river)
	mouse(true)
	await ticks(24)
	mouse(false)
	await ticks(2)
	check(not game.land.ice_tiles.is_empty(),"Held frost builds collidable ice on the actual river")
	var ice_cell:Vector2i=game.land.ice_tiles.keys()[0]
	var ice_p:=Vector3(ice_cell.x-63.5,1.,ice_cell.y-63.5)
	var ice_hit:Dictionary=game.player.trace(ice_p,ice_p-Vector3.UP*3)
	check(not ice_hit.is_empty() and ice_hit.collider in game.land.ice_tiles.values(),"A physics ray lands on frozen water")
	var bank_pos:Vector3=game.player.position
	game.player.position=ice_p+Vector3.UP*.4
	game.player.velocity=Vector3.ZERO
	await ticks(48)
	check(game.player.is_on_floor() and game.player.position.y>-.27,"Player stands on the ice above the riverbed")
	game.player.position=bank_pos
	await ticks(4)
	tap(KEY_1)
	var ground:=Vector3(.0,0,2.5)
	aim(ground)
	mouse(true)
	await ticks(19)
	mouse(false)
	await ticks(50)
	check(not game.land.fires.is_empty(),"Fire projectile impacts the aimed meadow")
	var c:Vector2i=game.land.cell_at(game.player.target())
	tap(KEY_4)
	mouse(true)
	await ticks(12)
	mouse(false)
	check(game.land.image.get_pixelv(c).b>.9 and not game.land.fires.has(c),"Growth replaces the burning surface")
	var source_count:int=game.ruins.pieces.size()
	var pillar:=Vector3(1.1-4.35,2.0,-11.)
	aim(pillar)
	tap(KEY_3)
	mouse(true)
	await ticks(12)
	mouse(false)
	await ticks(60)
	check(not game.ruins.loose.is_empty(),"Wind transfers impulse to the arcade")
	tap(KEY_R)
	tap(KEY_ENTER)
	await ticks(4)
	check(game.ruins.loose.is_empty() and game.land.fires.is_empty() and game.land.ice_tiles.is_empty(),"Reset restores architecture, fire and ice")
	aim(pillar)
	tap(KEY_5)
	mouse(true)
	await ticks(108)
	check(not game.held and not game.ruins.loose.is_empty(),"Charged explosion detonates automatically")
	tap(KEY_8)
	mouse(true)
	mouse(false)
	var id:int=game.ruins.loose.keys()[0]
	var pose:Transform3D=game.ruins.pieces[id].transform
	await ticks(12)
	check(game.time_stopped and game.ruins.pieces[id].transform.is_equal_approx(pose),"Time stop freezes a moving rigid body")
	mouse(true)
	mouse(false)
	await ticks(3)
	check(not game.time_stopped and not game.ruins.pieces[id].freeze,"Second tap resumes world physics")
	tap(KEY_R)
	tap(KEY_ENTER)
	await ticks(18)
	aim(pillar)
	tap(KEY_6)
	mouse(true)
	await ticks(18)
	check(is_instance_valid(game.field) and not game.ruins.loose.is_empty(),"Singularity detaches and attracts nearby blocks")
	mouse(false)
	tap(KEY_R)
	tap(KEY_ENTER)
	aim(pillar)
	tap(KEY_7)
	mouse(true)
	await ticks(12)
	var before:Vector3=game.field_anchor
	aim(Vector3(2,0,4))
	await ticks(20)
	check(is_instance_valid(game.field) and game.field_anchor.distance_to(before)>2 and not game.ruins.loose.is_empty(),"Tornado follows the aim and carries debris")
	mouse(false)
	tap(KEY_R)
	tap(KEY_ENTER)
	await ticks(30)
	aim(Vector3(1.1,2.2,-11))
	tap(KEY_9)
	mouse(true)
	mouse(false)
	check(game.cleave_mode and game.ruins.frozen_world,"Cleave arms and stops the scene on the first click")
	var p1:Vector2=game.player.camera.unproject_position(Vector3(-3.6,1.81,-11))
	var p2:Vector2=game.player.camera.unproject_position(Vector3(4.8,2.42,-11))
	mouse(true,p1)
	mouse(false,p2)
	await ticks(22)
	check(not game.cleave_mode and game.ruins.pieces.size()>source_count and game.ruins.hidden.size()>0,"A drawn slash replaces intersected blocks with physical halves")
	var fragment_id:int=game.ruins.fragments.keys()[0] if not game.ruins.fragments.is_empty() else -1
	check(fragment_id>=0 and game.ruins.pieces[fragment_id].get_child(0).shape is ConvexPolygonShape3D,"Cut face has convex collision geometry")
	tap(KEY_8)
	mouse(true)
	await ticks(92)
	mouse(false)
	await ticks(2)
	check(game.ruins.pieces.size()==source_count and game.ruins.hidden.is_empty(),"Held rewind reconstructs the pre-cut blocks and discards future shards")
	tap(KEY_9)
	mouse(true)
	mouse(false)
	mouse(true,Vector2(640,360),MOUSE_BUTTON_RIGHT)
	check(not game.cleave_mode and not game.time_stopped,"Right click cancels an armed cut")
	tap(KEY_R)
	tap(KEY_ENTER)
	game.player.position=Vector3(3.4,.15,5.6)
	await ticks(4)
	tap(KEY_E)
	check(game.trial.active(),"E activates the first-floor trial at the crystal")
	game.player.position=game.trial.actor.position+Vector3(0,.05,1.4)
	aim(game.trial.actor.position+Vector3.UP*.6)
	for i in 4:
		tap(KEY_F)
		await ticks(29)
		game.player.position=game.trial.actor.position+Vector3(0,.05,1.4)
		aim(game.trial.actor.position+Vector3.UP*.6)
	check(game.trial.phase=="won" and game.trial.rounds==1,"Sword attacks complete the boar trial")
	tap(KEY_ESCAPE)
	check(game.mode=="pause","Escape pauses the sandbox")
	tap(KEY_ENTER)
	check(game.mode=="play","Paused session resumes")
	tap(KEY_R)
	tap(KEY_ENTER)
	game.player.position=Vector3(1.1,.08,-8.5)
	game.player.rotation.y=0
	key(KEY_W)
	await ticks(79)
	key(KEY_W,false)
	check(game.player.position.z < -13.0,"Walk through the middle arch at player height")
	key(KEY_S)
	await ticks(85)
	key(KEY_S,false)
	check(game.player.position.z > -9.5,"Return through the same arch")
	game.player.position=Vector3(6.6,.08,-4.8)
	game.player.velocity=Vector3.ZERO
	key(KEY_D)
	await ticks(142)
	key(KEY_D,false)
	check(game.player.position.x>16.5 and game.player.position.y>-.3,"Cross the timber bridge to the far bank")
	print("%d checks, %d failed"%[assertions,failed])
	game.queue_free()
	await process_frame
	for i in 6:
		OS.delay_msec(18)
		await process_frame
	quit(1 if failed else 0)
