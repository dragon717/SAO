extends SceneTree
## Test the imported skin, not just the IK targets.
const Flight=preload("res://scripts/world/howl/flight.gd")
var failures:=0
var checks:=0

func check(value:bool,label:String):
	checks+=1
	if not value:failures+=1
	print("PASS " if value else "FAIL ",label)

func _initialize():call_deferred("run")

func check_hover(k):
	var rig=k.hull
	var bones:Skeleton3D=rig.legs
	var leg_error:=0.
	var toe_error:=0.
	for i in 4:
		var thigh:Transform3D=rig.global_transform*bones.get_bone_global_pose(1+3*i)
		var shin:Transform3D=rig.global_transform*bones.get_bone_global_pose(2+3*i)
		var ankle:Transform3D=rig.global_transform*bones.get_bone_global_pose(3+3*i)
		for link:Vector3 in [shin.origin-thigh.origin,ankle.origin-shin.origin,ankle.basis*rig.Talons.PALMS[i]]:
			leg_error=maxf(leg_error,link.angle_to(Vector3.DOWN))
	for d in rig.talons.digits:
		var root:Transform3D=rig.global_transform*bones.get_bone_global_pose(d.base)
		var tip:Transform3D=rig.global_transform*bones.get_bone_global_pose(d.base+1)
		var blade:Vector3=tip.basis*(Quaternion(d.axis,d.rest_angle.y)*d.direction)
		toe_error=maxf(toe_error,maxf((tip.origin-root.origin).angle_to(Vector3.DOWN),blade.angle_to(Vector3.DOWN)))
	check(k.stage==Flight.Stage.FLY and k.flight.height==4. and rad_to_deg(leg_error)<2.,"Low hover, relaxed hip, knee and ankle error %.2f degrees"%rad_to_deg(leg_error))
	check(rad_to_deg(toe_error)<4.,"All 48 loose toe segments hang down, error %.2f degrees"%rad_to_deg(toe_error))

func run():
	change_scene_to_file("res://scenes/Meadow.tscn")
	await scene_changed
	var game=current_scene
	game.set_physics_process(false)
	game.sound.muted=true
	game.begin()
	var k=game.keep
	var rig=k.hull
	var legs:MeshInstance3D=rig.leg_mesh
	var skin:=legs.skin
	var bones:Skeleton3D=rig.legs
	check(preload("res://art/world/howl/near.res").surface_get_array_index_len(0)==779976 and preload("res://art/world/howl/far.res").surface_get_array_index_len(0)==184140 and preload("res://art/world/howl/legs.res").surface_get_array_index_len(0)==156000,"Original triangle counts")
	check(skin.get_bind_count()==61 and rig.body.skin.get_bind_count()==10,"Underbody + 12 leg bones + 24 double-jointed digits plus five wing and five face joints")
	var arr:=legs.mesh.surface_get_arrays(0)
	var verts:PackedVector3Array=arr[Mesh.ARRAY_VERTEX]
	var ids:PackedInt32Array=arr[Mesh.ARRAY_BONES]
	var weights:PackedFloat32Array=arr[Mesh.ARRAY_WEIGHTS]
	var original:=preload("res://art/world/howl/legs.res").surface_get_arrays(0)
	check(original[Mesh.ARRAY_VERTEX]==verts and original[Mesh.ARRAY_TEX_UV]==arr[Mesh.ARRAY_TEX_UV],"Original positions and UVs preserved")
	var src:PackedInt32Array=original[Mesh.ARRAY_INDEX]
	var cut:PackedInt32Array=arr[Mesh.ARRAY_INDEX]
	var cursor:=0
	var aperture:=true
	for j in range(0,src.size(),3):
		if cursor<cut.size() and src[j]==cut[cursor] and src[j+1]==cut[cursor+1] and src[j+2]==cut[cursor+2]:
			cursor+=3
		else:
			for i in 3:
				var v:=src[j+i]
				var q:=verts[v]
				if maxf(absf(q.x),absf(q.z))>2.215 or q.y> -6.31:aperture=false
				for slot in 4:
					if original[Mesh.ARRAY_BONES][v*4+slot]!=0 and original[Mesh.ARRAY_WEIGHTS][v*4+slot]>.001:aperture=false
	check(aperture and cut.size()==cursor and src.size()-cut.size()==4075*3,"Only the static hatch cap was cut, original limb topology preserved")
	var toes:=PackedInt32Array()
	var low:=PackedInt32Array()
	var min_sole:=[0.,0.,0.,0.]
	var source_weights:PackedFloat32Array=original[Mesh.ARRAY_WEIGHTS]
	var source_bones:PackedInt32Array=original[Mesh.ARRAY_BONES]
	for i in verts.size():
		if source_weights[i*4+3]>.99999:
			var limb:=int(source_bones[i*4+3]/3)-1
			min_sole[limb]=minf(min_sole[limb],verts[i].y)
	var min_gap:=0.
	var penetration:=0.
	var last:=PackedVector3Array()
	var active:=[false,false,false,false]
	var sufficient:=true
	for j in 24:
		var id:int=rig.talons.digits[j].base+1
		var best:=-1
		var reach:=0.
		var tip_low:=-1
		for i in verts.size():
			if ids[i*4+2]!=id or weights[i*4+2]<.999:continue
			if tip_low<0 or verts[i].y<verts[tip_low].y:tip_low=i
			var radius:float=verts[i].distance_to(rig.joints[int(j/6)].ankle)
			if radius>reach:
				best=i
				reach=radius
		sufficient=sufficient and best>=0
		toes.append(best)
		low.append(tip_low)
		last.append(Vector3.ZERO)
	check(sufficient,"All 24 tips have distal influence on the original mesh")
	var launches:=[]
	var contacts:=[]
	var hanging:=INF
	var flex:=0.
	var stretch:=0.
	var gathered:=[INF,INF,INF,INF]
	var touch_speed:=0.
	var ankles:=[Vector3.ZERO,Vector3.ZERO,Vector3.ZERO,Vector3.ZERO]
	var saved_bones:Array[Transform3D]=[]
	var opened:=false
	var drift:=0.
	var gap:=0.
	var supports:=0
	var pose:Transform3D
	var saved:Dictionary
	game.player.rotation.y=PI*.5
	check(game.local_action() and k.pilot,"Take helm from starting position")
	k.keys[KEY_W]=true
	for n in 900:
		if n in [162,450]:k.keys.clear()
		if n in [164,486]:k.toggle(game)
		if n in [428,838]:k.keys[KEY_W]=true
		k.advance(game,1./60.)
		if n==445:
			pose=rig.transform
			saved=game._snapshot()
			for j in bones.get_bone_count():saved_bones.append(bones.get_bone_pose(j))
		for j in 4:
			var air:bool=k.flight.height>k.feet[j].extension
			var hip:Vector3=rig.to_global(bones.get_bone_pose_position(1+3*j))
			var ankle:Vector3=rig.to_global(bones.get_bone_pose_position(3+3*j))
			if k.stage==Flight.Stage.FLY:
				hanging=minf(hanging,hip.y-ankle.y)
				flex=maxf(flex,rig.talons.closure[j])
			if k.flight.height-k.feet[j].extension>=.65:
				for id in [1+3*j,2+3*j]:stretch=maxf(stretch,absf(bones.get_bone_pose_scale(id).y-1.))
			if k.stage==Flight.Stage.DESCEND and k.flight.height>Flight.CLEAR_HEIGHT:
				gathered[j]=minf(gathered[j],hip.y-ankle.y)
			if air!=active[j]:
				if air:launches.append(j)
				else:
					contacts.append(j)
					touch_speed=maxf(touch_speed,ankle.distance_to(ankles[j])*60.)
				active[j]=air
			ankles[j]=ankle
		if n==760:opened=rig.talons.closure.max()<.001
		for j in 24:
			var id:=toes[j]
			var b:=ids[id*4+2]
			var p:Vector3=rig.global_transform*bones.get_bone_global_pose(b)*skin.get_bind_pose(b)*verts[id]
			if k.feet[int(j/6)].swing or active[int(j/6)]:
				last[j]=Vector3.ZERO
				continue
			gap=maxf(gap,absf(p.y-game.land.height_at(p.x,p.z)))
			var floor_point:Vector3=rig.global_transform*bones.get_bone_global_pose(b)*skin.get_bind_pose(b)*verts[low[j]]
			var diff:float=floor_point.y-game.land.height_at(floor_point.x,floor_point.z)
			penetration=minf(penetration,diff)
			if j%6==0:
				var foot_id:=int(j/6)
				var sole_bone:=3+foot_id*3
				var low_point:Vector3=rig.joints[foot_id].ankle
				low_point.y=min_sole[foot_id]
				var sole:Vector3=rig.global_transform*bones.get_bone_global_pose(sole_bone)*skin.get_bind_pose(sole_bone)*low_point
				min_gap=maxf(min_gap,absf(sole.y-game.land.height_at(sole.x,sole.z)))
			if last[j]!=Vector3.ZERO:
				drift=maxf(drift,p.distance_to(last[j]))
				supports+=1
			last[j]=p
	check(launches==[3,2,0,1] and contacts==[1,0,2,3],"Staggered release and reverse landing order")
	check(hanging>2.9 and flex==0. and stretch<.00001,"Cruise without gripping or stretching, shortest drop %.3f m"%hanging)
	check(gathered.max()<hanging-.55 and opened,"Bend only for landing, spread all toes before contact")
	check(touch_speed<.35,"Fastest ankle at first contact %.3f m/s"%touch_speed)
	check(supports>500 and drift<.001,"World lock %d samples, max drift %.6f m"%[supports,drift])
	check(min_gap<.145,"Sole contact error %.4f m"%min_gap)
	check(gap<.08 and penetration>-.016,"Worst tip offset %.4f m, deepest sampled penetration %.4f m"%[gap,-penetration])
	check(k.landing_contacts==4 and k.stage==0 and k.flight.spread==0. and k.contacts>13,"Land, fold and walk again")
	k.release(game)
	game._restore(saved)
	check(rig.transform.is_equal_approx(pose) and k.flight.height>11. and not k.pilot,"Restore flight and release live inputs")
	var same:=true
	for j in bones.get_bone_count():same=same and saved_bones[j].is_equal_approx(bones.get_bone_pose(j))
	check(same,"Rewind restores all swinging joints without advancing the simulation")
	var clock:float=k.clock
	game.time_stopped=true
	game._physics_process(.016)
	check(k.clock==clock,"Time stop")
	game.time_stopped=false
	check(game.travel_to("arena") and not k.is_inside_tree(),"Detach with meadow")
	check(game.travel_to("meadow") and k.is_inside_tree() and k.clock==clock,"Return to saved instant")
	k.engage(game,true)
	k.keys[KEY_Z]=true
	for n in 505:k.advance(game,1./60.)
	check_hover(k)
	k.release(game)
	game.reset_meadow()
	check(k.clock==0. and k.stage==0 and k.flight.height==0. and not k.engaged(),"Reset castle, input and camera")
	check(not k.open_ground(Vector3(13.,0.,0.)) and not k.open_ground(Vector3(-6.6,0.,-4.4)),"Reject water and occupied plots")
	print(checks," Howl checks, ",failures," failed")
	game.queue_free()
	for i in 4:await process_frame
	quit(0 if failures==0 else 1)
