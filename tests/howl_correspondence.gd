extends "res://tests/howl_motion.gd"
## Verify paired frames at rest and throughout a hinge sweep, then lift
## out of the castle. The exterior camera sees the actual last window state.
const UP:=Vector3.UP
const Lens=preload("res://scripts/world/howl/through_glass.gd")
var film:Camera3D
var portal
var north:Node3D
var aft:Node3D
var loss:=0.
var error:=0.
var links_checked:=0
var sweep_error:=0.

func facade(i:int,label:String,focus:=.0):
	if not graphics:return null
	var gate=portal.links[i]
	var pose:Transform3D=portal.host*gate.b
	var width:float=gate.mouth.x*gate.metric
	var height:float=gate.mouth.y*gate.metric
	var distance:=maxf(height,width)*1.53
	film.current=true
	film.set_meta("field_observer",true)
	film.global_position=pose*Vector3(distance*focus,distance*.051,-distance)
	film.look_at(pose.origin,UP)
	film.fov=54.
	var image:Image=await picture(label)
	check(film.cull_mask&Lens.THE_ROOM==0 and portal.outer.panes[i].selected,"Private layer isolated and visible through "+gate.key)
	for channel in portal.eyes:
		if channel.used:error=maxf(error,channel.offset_error)
	return image

func continuity(i:int):
	var seam=portal.links[i]
	var s:Dictionary=space.doors.sashes[i]
	for j in 2:
		var left:MeshInstance3D=s.parts[j]
		var right:MeshInstance3D=portal.outer.panes[i].leaves[j]
		var mapped:Transform3D=portal.host*seam.proxy*left.transform
		var delta:=mapped.origin.distance_to(right.global_position)
		var look:=mapped.basis.z.distance_to(right.global_basis.z)
		loss=maxf(loss,maxf(delta,look))
		if not right.is_visible_in_tree():loss+=10.
		links_checked+=1
	for corner in [Vector3.ZERO,Vector3(.147,.911,.23),Vector3(.34,-.183,-.17)]:
		var q:Vector3=s.center+corner
		var step0:Vector3=seam.point(portal.host,q)
		sweep_error=maxf(sweep_error,seam.reverse(portal.host,step0).distance_to(q))

func plates():
	var anchors:Array=portal.outer.permanent.get_meta("joins")
	check(anchors.size()==7,"Two lookout braces and five rear gallery supports")
	var tree:TriangleMesh=rig.NEAR.generate_triangle_mesh()
	var margin:=0.
	for item:Array in anchors:
		var end:Vector3=item[1]
		var dir:=Vector3.FORWARD if end.z>3.2 else Vector3.RIGHT
		var hit:Dictionary=tree.intersect_segment(end-dir*.16,end+dir*.16)
		if hit.is_empty():margin=1.
		else:margin=maxf(margin,end.distance_to(hit.position))
	check(margin<.004,"Bracket tips contact the scanned casting")
	check(north.is_visible_in_tree() and aft.is_visible_in_tree(),"Both platforms present regardless of door state")

func windows():
	var ctl=space.linen.curtains
	for i in 8:
		var s:Dictionary=space.doors.sashes[i]
		var label:="pane%d"%i
		continuity(i)
		var closed=await facade(i,label+"a")
		space.doors.sash(game,i)
		for j in 73:
			step(1)
			continuity(i)
			if j==19 and i in [0,4,6]:await facade(i,label+"b")
		check(s.open>.99 and portal.outer.panes[i].leaves[0].rotation.y>1.17,"Both casements swing from the same hinge "+str(i))
		var opened=await facade(i,label+"c")
		if graphics:
			var amount:=different(closed,opened,Rect2(.273,.174,.449,.688),.041)
			print("PANE ",i," changed ",amount," offset ",loss)
			check(amount>.036,"Opening changes the visible glazing "+str(i))
			await facade(i,label+"d",.42)
		space.doors.sash(game,i)
		step(93)
		continuity(i)
		check(s.open<.001 and portal.outer.panes[i].leaves[0].is_visible_in_tree(),"Closed leaf and its frame persist "+str(i))
	check(loss<.00025 and sweep_error<.00001 and links_checked>=1200,"Both leaves at every step, including halfway")
	print("Hinges ",links_checked," pose error ",loss," round trip ",sweep_error," projection ",error)
	space.doors.sash(game,0)
	step(80)
	ctl.toggle(game,0)
	step(117)
	await facade(0,"curtain")
	check(ctl.pairs[0].draw>.982,"Curtain closed behind an open window")
	ctl.toggle(game,0)
	step(117)
	await facade(0,"returned")
	check(error<.0002,"Off-axis reprojection remains centred")

func exit_watch():
	look(Vector3(.09,.014,1.178),Vector3(-.014,1.226,1.79),65.)
	step(76)
	tap(KEY_L)
	step(440)
	print("Return state ",cabin.stage," ",cabin.passage," ",space.deck.visible," outside ",portal.unoccupied_view)
	check(not cabin.aboard(),"Back in the real meadow")
	if not cabin.aboard():
		continuity(0)
		check(space.doors.sashes[0].open>.98 and portal.outer.panes[0].leaves[1].rotation.y< -1.17,"Open pair survives the lift down")
		await facade(0,"after_lift")
		check(north.is_visible_in_tree() and aft.is_visible_in_tree(),"No platform stows on exit")
	game.reset_meadow()
	step(16)
	check(not space.deck.visible and not portal.occupied and not portal.unoccupied_view,"Reset closes the optical links and restores camera masks")
	check(north.is_visible_in_tree() and aft.is_visible_in_tree(),"Permanent balconies remain mounted after reset")

func run():
	await boot()
	portal=cabin.seam
	north=portal.outer.permanent.get_node("North/NorthLookout")
	aft=portal.outer.permanent.get_node("Aft/Terrace")
	plates()
	board()
	if graphics:
		film=Camera3D.new()
		film.near=.027
		game.add_child(film)
	plates()
	await windows()
	await exit_watch()
	await cleanup()
