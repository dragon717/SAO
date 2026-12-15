extends "res://tests/howl_motion.gd"
## Sweep the physical underside using the real ramp, car and slat corners.
var lowest_gap:=100.
var closest_panel:=100.
var fastest_leaf:=0.
var gate_history:=[]
var car_history:=[]
func around(part:Node3D,t:Transform3D) -> AABB:
	return (t*part.global_transform)*part.get_aabb()
func overlap(a:AABB,b:AABB) -> Vector3:
	return (a.end.min(b.end)-a.position.max(b.position))

func sweep():
	var dock=k.grasp.lift
	var works=rig.works
	var basis:Transform3D=works.frame.global_transform.affine_inverse()
	var boxes:Array[AABB]=[]
	for part in dock.car.get_children():
		if part is MeshInstance3D and part.visible:boxes.append(around(part,basis))
	if boxes.is_empty():return
	# The two skin halves share a moving hull. Project the skin bounds
	# onto that local X axis. World-aligned boxes overlap on a banked hull.
	var hull_space:Transform3D=rig.global_transform.affine_inverse()
	var l:AABB=around(works.scales[0],hull_space)
	var r:AABB=around(works.scales[1],hull_space)
	var split:=r.position.x-l.end.x
	closest_panel=minf(closest_panel,split)
	for a in boxes:
		for plate in works.scales+works.planks:
			var b:AABB=around(plate,basis)
			var touching:=overlap(a,b)
			lowest_gap=minf(lowest_gap,-minf(touching.x,minf(touching.y,touching.z)))
	if not gate_history.is_empty():
		fastest_leaf=maxf(fastest_leaf,gate_history.back().distance_to(r.position))
	gate_history.append(r.position)
	car_history.append(dock.car.position.y)

func run():
	await boot()
	var dock=k.grasp.lift
	var art=rig.works
	p.position=k.origin
	tap(KEY_L)
	step(89)
	check(dock.waiting and dock.progress<.12,"No platform descends onto someone under the hatch")
	p.position=game.spawn_point()
	for i in 256:
		step(1)
		if dock.visible and i<=198:sweep()
	print("Door-to-cage bounding box clearance ",lowest_gap," outside gap ",closest_panel," peak panel travel per tick ",fastest_leaf)
	check(gate_history.size()>185 and lowest_gap>.028,"Doors and inner roll clear every moving car part")
	check(fastest_leaf<.141 and closest_panel>-.0001,"Two original skin leaves follow continuous nonintersecting tracks")
	check(dock.visible and dock.progress>3.7 and dock.ramp_body.collision_layer==2,"Landing ramp supports the passenger at full extension")
	tap(KEY_L)
	step(261)
	check(not dock.visible and art.opening==0. and art.scales[0].transform.is_equal_approx(Transform3D.IDENTITY) and art.scales[1].transform.is_equal_approx(Transform3D.IDENTITY),"Original belly closes without a replacement plate")
	game.reset_meadow()
	p.rotation.y=PI*.5
	tap(KEY_E)
	check(k.pilot,"Helm active")
	for i in 2:
		check(art.trim[i].name=="Iris"+str(i) and art.trim[5+i].name=="StarPort"+str(i) and art.trim[5+i].position.y>art.trim[i].position.y+2.,"Dark upper pair and lower blue eyes keep their own height")
	var a:Vector3=art.trim[0].global_position
	tap(KEY_N)
	step(36)
	check(art.smile>.736 and art.nod<-.086 and a.distance_to(art.trim[0].global_position)>.164,"Visible independent nod, smiling lip and moving eyes")
	step(141)
	check(art.smile<.41 and absf(art.nod)<.073,"Head returns to breathing and survey")
	tap(KEY_K)
	step(16)
	check(k.spell.cast>0. and k.spell.charge()>.55 and k.spell.hits==0,"Key charges one magic star")
	var early:bool=k.spell.side
	check(k.spell.at.distance_to(art.trim[6 if early else 5].global_position)<.266 and k.spell.at.distance_to(art.trim[1 if early else 0].global_position)>2.23,"First light appears above both eyes")
	tap(KEY_K)
	check(k.spell.side==early,"Ignore additional taps during charge")
	step(27)
	var snapshot:Dictionary=game._snapshot()
	var old:Vector3=k.spell.at
	game.menu()
	for i in 18:game._physics_process(STEP)
	check(k.spell.at==old,"Paused magic stays at its world position")
	game.begin()
	step(136)
	check(k.spell.hits==1 and not k.spell.root.visible and k.spell.last_hit.distance_to(k.spell.origin)>3.6,"A meadow hit resolves and hides its trail")
	var impact:Vector3=k.spell.last_hit
	game._restore(snapshot)
	check(k.spell.root.visible and k.spell.at.is_equal_approx(old) and k.spell.hits==0,"Rewind restores the complete airborne spell")
	step(136)
	check(k.spell.hits==1 and k.spell.last_hit.distance_to(impact)<.37,"Repeated impact after rewind")
	tap(KEY_K)
	step(30)
	check(k.spell.side!=early,"Second star appears on the other side")
	game.travel_to("coast")
	check(not k.spell.root.visible and k.spell.cast<0.,"No projectiles after region change")
	game.travel_to("meadow")
	await cleanup()

