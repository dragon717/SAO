extends SceneTree

var game
var failed:=0
var checks:=0

func _initialize() -> void:
	call_deferred("run")

func check(ok:bool,description:String) -> void:
	checks+=1
	if ok: print("PASS  ",description)
	else:
		failed+=1
		printerr("FAIL  ",description)

func drive(count:int,key:int) -> float:
	var e:=InputEventKey.new()
	e.physical_keycode=key
	e.pressed=true
	Input.parse_input_event(e)
	Input.flush_buffered_events()
	var start:Vector3=game.player.position
	for i in count:
		await physics_frame
		game._physics_process(1./60.)
	e.pressed=false
	Input.parse_input_event(e)
	Input.flush_buffered_events()
	return Vector2(game.player.position.x-start.x,game.player.position.z-start.z).length()

func run() -> void:
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	game=current_scene
	game.sound.muted=true
	game.set_physics_process(false)
	game.begin()
	var land=game.land
	var river=land.river
	var p:=Vector3(land.stream_x(3.),land.WATER_Y,3.)
	var i:int=river.index_at(land,p)
	check(land.get_node("WindwardScenery/River").mesh.get_surface_count()==1,"Runtime uses the baked, subdivided river")
	check(river.h.size()==river.W*river.L and river.material.get_shader_parameter("heights")==river.surface,"Height grid is bound to the live water surface")
	check(not river.disturb(land,p+Vector3.RIGHT*4.,1.),"No wake on dry sand")
	check(river.disturb(land,p,-2.1,.39),"A wet contact applies a local impulse")
	river.advance(.025)
	check(river.h[i]<-.02 and river.h[i+5]==0.,"Contact starts locally")
	var start=river.capture()
	for n in 14: river.advance(.025)
	check(absf(river.h[i+4])>.0001,"Wave reaches a point 80 cm away after contact")
	var normal:PackedFloat32Array=river.h.duplicate()
	river.restore(start)
	river.tension=0.
	for n in 14: river.advance(.025)
	check(absf(river.h[i]-normal[i])>.0001,"Capillary term changes the short-wave response")
	river.tension=river.TENSION
	river.restore(start)
	for n in 14: river.advance(.025)
	check(normal==river.h,"Restoring displacement and speed reproduces the wave exactly")
	var at:=Time.get_ticks_usec()
	for n in 265: river.advance(.025)
	print("6.625 seconds of wave simulation in ",Time.get_ticks_usec()-at," us")
	print("Residual height ", Array(river.h).max()," v ",Array(river.v).max()," active bounds ",river.row_start," to ",river.row_end)
	check(river.capture().is_empty(),"Damping returns the river to rest and retires the grid")
	river.finger(land,&"hand",p+Vector3.UP*.05,.016)
	river.finger(land,&"hand",p-Vector3.UP*.015,.016)
	river.advance(.025)
	check(river.h[i]<-.01,"A tracked finger crossing the surface depresses water")
	var snap:Dictionary=game._snapshot()
	land.paint(p,2.,land.FROST)
	check(land.ice_tiles.size()>0 and river.h[i]==0. and not river.disturb(land,p,-2.),"Ice pins displacement and rejects splashes")
	check(river.depth(land,p-Vector3.UP*.5)==0.,"Standing on frozen water adds no drag")
	game._restore(snap)
	check(land.ice_tiles.is_empty() and river.h[i]<-.01 and river.blocked[i]==0,"Rewinding before frost restores liquid state and wave")
	var height:float=river.h[i]
	var t:float=land.weather_time
	game.time_stopped=true
	for n in 20: game._physics_process(1./60.)
	check(land.weather_time==t and river.h[i]==height,"Time stop holds caustics, foliage and waves")
	game.time_stopped=false
	game.menu()
	game._physics_process(.1)
	check(land.weather_time==t and river.h[i]==height,"Opening a menu does not advance the river")
	game.begin()
	# The fork at z=8.5 now intersects the former dry path. Start on the
	# same line three metres back so the drag comparison has a clear run.
	game.player.position=Vector3(-2.6,land.height_at(-2.6,13.)+.046,13.)
	game.player.velocity=Vector3.ZERO
	var distance_dry:float=await drive(32,KEY_W)
	check(not game.player.is_on_wall(),"Dry control is clear of fixtures")
	game.player.position=Vector3(p.x,land.height_at(p.x,p.z)+.046,p.z)
	game.player.velocity=Vector3.ZERO
	var distance_wet:float=await drive(32,KEY_W)
	print("Dry vs upstream metres ",distance_dry," ",distance_wet)
	check(distance_dry>1.6 and distance_wet>.16 and distance_wet<distance_dry*.64,"The same movement input covers less ground upstream")
	check(not river.capture().is_empty(),"Wading disturbs the actual water")
	var current:Vector3=river.flow(land,p)
	check(current.z>.3 and current.x>0.,"Current follows the local tangent of the channel")
	# Reuse physical pieces, never a stand-in buoyancy model.
	var wood:int=game.ruins.groups.find("bridge")
	var rock:int=game.ruins.groups.find("arcade")
	game.ruins.set_stopped(false)
	for index in [wood,rock]:
		game.ruins.release(index,Vector3.ZERO)
		var body:RigidBody3D=game.ruins.pieces[index]
		body.position=p+Vector3(0.,.82,-2. if index==wood else 2.)
		body.linear_velocity=Vector3.DOWN
	for k in 145:
		await physics_frame
		river.buoyancy(land,game.ruins,1./60.)
	var plank:RigidBody3D=game.ruins.pieces[wood]
	var block:RigidBody3D=game.ruins.pieces[rock]
	print("Plank vs stone elevations ",plank.position.y," ",block.position.y)
	check(plank.position.y>block.position.y+.17 and plank.position.y>-.5,"Loose wood floats higher than stone")
	game.reset_meadow()
	check(river.capture().is_empty() and river.last_tips.is_empty() and river.body_contacts.is_empty(),"Reset clears contact history")
	var entry:int=game.ruins.batched.keys()[0]
	var batch:Dictionary=game.ruins.batched[entry]
	var visible:int=batch.multi.visible_instance_count
	game.ruins.release(entry,Vector3.ONE)
	check(batch.multi.visible_instance_count==visible-1 and game.ruins.pieces[entry].get_child(1).visible,"A released piece leaves its static batch exactly once")
	game.reset_meadow()
	check(batch.multi.visible_instance_count==visible and not game.ruins.pieces[entry].get_child(1).visible,"Reset puts the piece back without a duplicate")
	print("%d river checks, %d failed"%[checks,failed])
	game.queue_free()
	for wait_index in 6: await process_frame
	await process_frame
	quit(1 if failed else 0)
