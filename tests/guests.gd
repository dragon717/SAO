extends SceneTree
var passed:=0
var failed:=0
var game

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool,message:String) -> void:
	if ok:
		print("PASS  ",message)
		passed+=1
	else:
		printerr("FAIL  ",message)
		failed+=1

func key(code:int,pressed:bool) -> void:
	var e:=InputEventKey.new()
	e.physical_keycode=code
	e.pressed=pressed
	game._unhandled_input(e)

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	var v=game.guests
	var f=game.flight
	var rig=game.player.avatar.rig
	check(rig.skeleton.get_bone_count()==53 and rig.face.mesh.get_blend_shape_count()==52,"Rebuilt face and coat retain the complete skeleton and facial keys")
	check(f.ember.visible and not f.swift.visible and v.actors.size()==4 and v.sprites.size()==9,"All seven adapted models load")
	game.begin()
	var shape=v.skirt
	check(shape.mesh.get_blend_shape_count()==2 and v.downs.size()==6,"Two hanging skirt panels and six whole-sphere coats")
	check(f.eyes[0].mesh.get_blend_shape_count()==1 and f.mouth.mesh.get_blend_shape_count()==1,"The eyelids and smile are curved shape keys")
	var return_pose:Dictionary=game._snapshot()
	var hit:Vector3=game.elements.position_of(3)
	game.elements.hit(game,game.Arts.WIND,hit+Vector3.RIGHT*.44,1.,1.)
	for i in 8:game._physics_process(1./60.)
	var response:Vector2=v.spread
	var motion:Vector2=v.spread_speed
	check(response.length()>.17 and absf(response.x-response.y)>.01,"A lateral gust moves the two cloth panels independently")
	var gust:Dictionary=game._snapshot()
	game.elements.hit(game,game.Arts.FROST,hit,1.,1.)
	for i in 6:game._physics_process(1./60.)
	check(v.spread==response and v.spread_speed==motion,"Freezing arrests the current drape")
	game._restore(return_pose)
	check(v.spread.is_zero_approx() and v.spread_speed.is_zero_approx(),"Rewind clears the transient fold")
	game._restore(gust)
	check(v.spread==response and v.spread_speed==motion and is_equal_approx(shape.get_blend_shape_value(0),response.x),"Restore includes both displacement and velocity")
	game._restore(return_pose)
	for i in 110: game._physics_process(1./60.)
	var hand:=&"right_hand"
	var p:Vector3=v.target(0)
	check(not v.touch(game,hand,p+Vector3.RIGHT*.46),"Hand outside the belly does not trigger")
	check(v.touch(game,hand,p),"Direct touch on the animated belly is accepted")
	game._physics_process(.25)
	check(v.smile.visible and not v.quiet.visible,"Touch changes the mouth pose")
	for i in 232:
		v.touch(game,hand,v.target(0))
		v.step(1./60.,game.player.eye.global_transform)
	check(not v.smile.visible,"Resting a hand does not repeatedly retrigger the smile")
	var initial:Dictionary=game._snapshot()
	v.touch(game,hand,null)
	check(v.touch(game,hand,v.target(1)),"Gold has a hand-relative target")
	v.step(.08,game.player.eye.global_transform)
	check(not v.gold.visible and v.received,"A received gift leaves the palm")
	var received:Dictionary=game._snapshot()
	game._restore(initial)
	check(v.gold.visible and not v.received,"Rewind returns the gift once")
	game._restore(received)
	check(not v.gold.visible and v.received,"Restoring the later frame cannot duplicate gold")
	for index in [2,3]:
		var a:Node3D=v.actors[index]
		var pos:Vector3=a.global_position+a.global_basis.z*1.48
		game.player.position=pos
		game.player.rotation.y=a.rotation.y
		game.player.pitch=-.16
		game.player.update_camera(0)
		key(KEY_E,true)
		check(v.response[index]>3.,"E reaches "+v.NAMES[index]+" from a walkable spot")
	game.time_stopped=true
	var frozen:float=v.clock
	game._physics_process(.18)
	check(v.clock==frozen and not v.interact(game,1),"Time stop preserves pose and blocks new reactions")
	game.time_stopped=false
	game.menu()
	game.hud.select_category(1)
	await process_frame
	await process_frame
	game.hud.activate("companion")
	check(f.swift.visible and not f.ember.visible,"Party switches to the bird without a second active companion")
	game.begin()
	key(KEY_H,true)
	check(f.phase==f.Phase.PALM,"H calls the same palm companion")
	key(KEY_H,false)
	check(f.phase==f.Phase.FLIGHT,"Releasing H starts exactly one flight")
	check(game.travel_to("arena") and not v.is_inside_tree() and not f.is_inside_tree(),"Visitors stay behind when travelling")
	check(game.travel_to("meadow") and v.is_inside_tree() and v.received,"Visit state survives the round trip")
	game.reset_meadow()
	check(v.gold.visible and not v.received,"Explicit reset returns the original encounter")
	var shoal=game.land.shoal
	shoal.swim(game.land,.05)
	var fish:int=shoal.SCHOOL*2
	var contact:Vector3=shoal.multimesh.get_instance_transform(fish).origin
	# Headless drivers may not keep a rendering-side instance buffer.
	if DisplayServer.get_name()=="headless":
		var z:float=2.6+cos(.05*.44)*1.68-3.*.27
		contact=Vector3(game.land.stream_x(z),game.land.WATER_Y-.24,z)
	game.land.river.disturb(game.land,contact,-1.8,.56)
	shoal.swim(game.land,.016)
	check(shoal.spook[fish]>.1,"Local disturbance makes a fish recoil")
	game.land.paint(contact,2.,game.land.FROST)
	shoal.swim(game.land,.016)
	var tick:float=shoal.local_time[fish]
	shoal.swim(game.land,.025)
	check(shoal.local_time[fish]==tick,"Ice arrests the local fish clock")
	var saved:Dictionary=game._snapshot()
	game.reset_meadow()
	game._restore(saved)
	check(shoal.local_time[fish]==tick and shoal.stopped[fish],"Rewind restores a frozen school")
	print("%d visitor checks, %d failed"%[passed+failed,failed])
	game.queue_free()
	for i in 6: await process_frame
	quit(1 if failed else 0)
