extends SceneTree
## Probe the built components with the actual player's standing volume.
const World=preload("res://scripts/world/structures.gd")
const Player=preload("res://scripts/gameplay/player.gd")
var count:=0
var failures:=0

func _initialize() -> void: call_deferred("run")

func check(ok:bool,label:String) -> void:
	count+=1
	if ok:print("PASS  ",label)
	else:
		printerr("FAIL  ",label)
		failures+=1

func opening(house:String,world,shape:CapsuleShape3D,layout:Dictionary) -> void:
	var p: Array=layout[house].position
	var base:=Vector3(p[0],p[1],p[2])
	var front:=Basis(Vector3.UP,.11 if house=="cottage" else -.32)
	var query:=PhysicsShapeQueryParameters3D.new()
	query.shape=shape
	query.collision_mask=2
	query.margin=.008
	var bad:={}
	var samples:=0
	for off in [-.04,.0,.04]:
		for j in range(31):
			# The Blender boards stand 16 mm above the site datum. Start the
			# test on their upper surface with the same sole clearance.
			var offset:=Vector3(off,.926,2.68-.062*j)
			query.transform=Transform3D(front,base+front*offset)
			for hit:Dictionary in root.world_3d.direct_space_state.intersect_shape(query):
				if hit.collider.has_meta("piece_index"):
					var idx:int=hit.collider.get_meta("piece_index")
					bad[idx]=world.groups[idx]
			samples+=1
	print("Door ",house," samples ",samples," radius ",shape.radius," height ",shape.height," obstructions ",bad)
	for k:int in bad:
		var x:Vector3=front.inverse()*(world.homes[k].origin-base)
		print("obstruction ",k," at ",x," dimensions ",world.dimensions[k])
	check(bad.is_empty(),house+" standing player clears door")
	query.transform=Transform3D(front,base+front*Vector3(.495,.91,1.869))
	check(not root.world_3d.direct_space_state.intersect_shape(query).is_empty(),house+" adjacent timbers are solid")

func run() -> void:
	var player:=Player.new()
	root.add_child(player)
	player.build()
	var shape:=player.get_child(0).shape as CapsuleShape3D
	var layout:Dictionary=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/meadow-layout.json"))
	for place in ["meadow","arena","coast","room"]:
		var world:=World.new()
		root.add_child(world)
		world.build(place)
		await physics_frame
		await physics_frame
		check(world.pieces.size()>0 and world.pieces.size()==world.dimensions.size(),place+" populated and aligned")
		if place=="meadow":
			opening("cottage",world,shape,layout)
			opening("farm",world,shape,layout)
			check(world.supported_initially.size()==world.pieces.size(),"every component has a load path to the ground")
			print("Meadow ",world.pieces.size()," bodies, supported ",world.supported_initially.size())
			var pole:=world.groups.find("tower")
			for i in world.pieces.size():
				if world.groups[i]=="tower" and world.materials[i]==world.wood and world.dimensions[i].y>2.:pole=i
			var snap:=world.capture()
			for i in world.pieces.size():
				if world.groups[i]=="tower" and world.materials[i]==world.wood and world.dimensions[i].z>1.8:world.release(i,Vector3.RIGHT*.51)
			world.settle_supports()
			check(world.loose.has(pole),"losing the support releases the flag")
			for n in 9: await physics_frame
			var falling:=world.capture()
			var body:RigidBody3D=world.pieces[pole]
			var recorded:Transform3D=falling.moving[pole][0]
			check(recorded.origin.distance_to(world.homes[pole].origin)>.01,"unsupported flag left the fixture")
			for n in 4: await physics_frame
			world.set_stopped(true)
			world.restore(falling)
			var frozen:Transform3D=PhysicsServer3D.body_get_state(body.get_rid(),PhysicsServer3D.BODY_STATE_TRANSFORM)
			check(frozen.is_equal_approx(recorded) and body.transform.is_equal_approx(recorded),"rewind restores suspended geometry and collision together")
			world.set_stopped(false)
			world.restore(snap)
			await physics_frame
			check(world.loose.is_empty() and world.pieces[pole].freeze,"restore returns the support")
			var settled:Transform3D=PhysicsServer3D.body_get_state(body.get_rid(),PhysicsServer3D.BODY_STATE_TRANSFORM)
			check(settled.is_equal_approx(world.homes[pole]) and body.transform.is_equal_approx(settled),"reset survives the following physics tick")
		if place in ["arena","meadow","room"]:
			var center:=world.groups.rfind("waystone")
			check(center>=0 and world.pieces[center].get_child(1).mesh is ArrayMesh,place+" crystal is the final waystone element")
		world.free()
	player.queue_free()
	await process_frame
	print(count," architecture checks, ",failures," failed")
	quit(int(failures>0))
