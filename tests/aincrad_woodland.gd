extends SceneTree
## Exercise real PhysicsServer queries against the streaming trunk pool.
var failed:=0
var checks:=0
func check(test:bool,message:String) -> void:
	checks+=1
	if not test:
		print("FAIL  ",message)
		failed+=1
	else:print("PASS  ",message)
func _initialize() -> void:
	call_deferred("run")
func ticks(n:int) -> void:
	for i in n:await physics_frame
func run() -> void:
	assert(change_scene_to_file(ProjectSettings.get_setting("application/run/main_scene"))==OK)
	await scene_changed
	var game=current_scene
	game.sound.muted=true
	game.begin()
	game.link.stop()
	game.flight.opening=1.
	await ticks(8)
	var w=game.aincrad
	var forest=w.woodland
	var census=forest.DATA
	check(forest.ready_to_stream and forest.groups.size()==9,"Three species use three levels of detail")
	check(census.count==census.roots.size()/8 and census.cells.size()>2100,"The entire disc census is loaded")
	check(not forest.visible and not game.keep.visible,"North field and machine do not draw through the square")
	var pos:Vector3=game.player.position
	var start:=Time.get_ticks_usec()
	var hdiff:=0.
	var upper:=0.
	var not_clear:=0
	for i in range(0,census.roots.size(),8):
		var x:float=census.roots[i]
		var z:float=census.roots[i+2]
		var y:float=census.roots[i+1]
		hdiff=maxf(hdiff,absf(w.Geo.at(x,z)-y-.073))
		upper=maxf(upper,y+census.roots[i+3])
		var offset:float=54.*sin(-z*.0033)+84.*sin(-z*.00161)
		if absf(x+offset*(1.-smoothstep(8180.,9110.,-z)))<8.67 or w.Geo.in_lake(x,z):not_clear+=1
	print("CENSUS ",census.count," error ",hdiff," highest ",upper," clearance violations ",not_clear," usec ",Time.get_ticks_usec()-start)
	check(hdiff<.009,"Root data and triangle interpolation agree to within 9 mm")
	check(upper<96.,"No crown intersects the upstairs floor")
	check(not_clear==0,"Every tree leaves the surveyed main road and the open water clear")
	var k:=0
	for j in range(0,census.roots.size(),8):
		if absf(census.roots[j]+1652.)<2. and absf(census.roots[j+2]+1685.)<2.:
			k=j
			break
	var trunk:=Vector3(census.roots[k],census.roots[k+1],census.roots[k+2])
	game.player.position=trunk+Vector3(.0,1.17,2.67)
	game.player.update_camera(.0)
	w.set_region(game)
	await ticks(14)
	var count:=0
	for m:MultiMesh in forest.groups:count+=m.visible_instance_count
	print("LOCAL ",forest.active_count," stems ",forest.solid_count," first placement microseconds ",forest.last_build_usec)
	check(forest.visible and not w.outside,"Going west activates the distant forest")
	check(forest.solid_count>0 and forest.solid_count<130,"Nearby trunk pool active")
	check(count==forest.active_count and count>0 and count<census.count/5,"Only local trees submitted and each rendered once")
	var hit:Dictionary=game.player.trace(trunk+Vector3(0.,1.07,1.26),trunk+Vector3(0.,1.07,-1.11),1)
	check(not hit.is_empty() and hit.collider==forest.trunks,"A horizontal ray finds the correct physical trunk")
	var previous:Vector2i=forest.eye_cell
	game.player.position.x+=29.
	game.player.update_camera(.0)
	await ticks(5)
	check(previous!=forest.eye_cell,"Walking to the next cell refreshes visibility")
	game.player.position=pos
	game.player.update_camera(.0)
	w.set_region(game)
	await ticks(5)
	check(not forest.visible and forest.trunks.collision_layer==0,"Returning to the plaza releases local collisions")
	game.player.position=w.FIELD
	game.player.update_camera(.0)
	w.set_region(game)
	await ticks(4)
	check(game.keep.visible and game.ruins.visible,"Windward field returns at the north gate")
	game.queue_free()
	await ticks(7)
	print("WOODLAND ",checks," checks, ",failed," failed")
	quit(int(failed!=0))

