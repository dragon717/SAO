extends "res://tests/howl_crossings.gd"
## Isolated joints are evaluated in deck space on the actual player mesh.
## The paired action tests additionally exercise the full walking input.
const Vault=preload("res://scripts/world/howl/vault.gd")
const Feet=preload("res://scripts/world/howl/stair_feet.gd")
var sk:Skeleton3D
var actor
var soles:={}
var hair:={}
var skin_checks:Array=[]
var bindings:={}
var boot_error:=0.
var rigid_samples:=0

func boot_weights(mesh:MeshInstance3D):
	for i in mesh.skin.get_bind_count():
		var name:=mesh.skin.get_bind_name(i)
		var bone:=mesh.skin.get_bind_bone(i) if name.is_empty() else sk.find_bone(name)
		if sk.get_bone_name(bone) in ["LeftFoot","RightFoot","LeftToes","RightToes"]:
			bindings[i]=[bone,mesh.skin.get_bind_pose(i)]
	for surface in mesh.mesh.get_surface_count():
		var a:=mesh.mesh.surface_get_arrays(surface)
		for j in a[Mesh.ARRAY_VERTEX].size():
			var v:Vector3=a[Mesh.ARRAY_VERTEX][j]
			if v.y>.016:continue
			var influence:={}
			var total:=0.
			for i in 4:
				var weight:float=a[Mesh.ARRAY_WEIGHTS][4*j+i]
				if weight==0.:continue
				influence[a[Mesh.ARRAY_BONES][4*j+i]]=weight
				total+=weight
			var foot:=sk.find_bone("LeftFoot" if v.x>.0 else "RightFoot")
			skin_checks.append([v,foot,sk.get_bone_global_rest(foot).affine_inverse()*v,influence,total])
	check(skin_checks.size()>=130 and bindings.size()==4,"Check every skinned vertex on both soles")

func check_boot_pose():
	var poses:={}
	for i:int in bindings:
		poses[i]=sk.get_bone_global_pose(bindings[i][0])*bindings[i][1]
	for info in skin_checks:
		var actual:=Vector3.ZERO
		for id:int in info[3]:
			actual+=(poses[id]*info[0])*info[3][id]
		var rigid:Vector3=sk.get_bone_global_pose(info[1])*info[2]
		boot_error=maxf(boot_error,(actual/info[4]).distance_to(rigid))
		rigid_samples+=1

func collect(mesh:MeshInstance3D,bone:String,shoe:bool):
	var b:=sk.find_bone(bone)
	var rest:=sk.get_bone_global_rest(b).affine_inverse()
	var points:=PackedVector3Array()
	var cells:={}
	for n in mesh.mesh.get_surface_count():
		var a:=mesh.mesh.surface_get_arrays(n)
		for v:Vector3 in a[Mesh.ARRAY_VERTEX]:
			if shoe and (v.y>.016 or (v.x>0.)!=(bone=="LeftFoot")):continue
			var cell:=(v*48.).round()
			if cells.has(cell):continue
			cells[cell]=true
			points.append(rest*v)
	if shoe:soles[b]=points
	else:hair[b]=points
	print("Contact samples ",bone," ",points.size())
	check(points.size()>9,"Use actual contact mesh for "+bone)

func pose_run(label:String,q:Vector3,face0:Vector3,idx:int):
	var deck:Transform3D=cabin.deck_frame
	var a:=Vault.new()
	var job:=Vault.possible(game,cabin,q,face0,true)
	print("From ",q," ",label," -> ",job.get("finish",Vector3.INF))
	check(not job.is_empty() and job.window==idx,label+" has a path")
	if job.is_empty():return
	var at:Vector3=deck.basis*face0
	p.rotation.y=atan2(-at.x,-at.z)
	p.position=deck*q
	p.velocity=Vector3.ZERO
	a.start(job,actor)
	var count:=0
	var low:=INF
	var crown:=INF
	var jamb:=INF
	var toes:=INF
	var jump:=0.
	var prev:=q
	var beam:=0.
	var lintel:=0.
	var frame_gap:=INF
	if idx>=0:
		var s:Dictionary=space.doors.sashes[idx]
		lintel=s.center.y+s.height*.5
		beam=s.half
	while not a.route.is_empty() and count<272:
		count+=1
		var pos:=a.update(game,cabin,actor,STEP,true)
		jump=maxf(jump,pos.distance_to(prev))
		prev=pos
		var frame:Transform3D=deck.affine_inverse()*sk.global_transform
		if a.dropping:
			# The last tick is in field metres. Reproject the same rigid
			# boot before measuring it against the room-space frame.
			var relay:=Transform3D(Basis.IDENTITY.scaled(Vector3.ONE*a.metric),a.world*(1.-a.metric))
			frame=cabin.seam.external(a.crossed).affine_inverse()*relay*sk.global_transform
		for b:int in soles:
			var tf:=frame*sk.get_bone_global_pose(b)
			for shoe:Vector3 in soles[b]:
				var pt:=tf*shoe
				var depth:float=(pt-job.edge).dot(job.face)
				if absf(depth)<.061:
					var rail:float=Feet.height(pt.z)+.988 if label.begins_with("Stair") else job.edge.y
					low=minf(low,pt.y-rail)
				if idx==6:
					var delta:=pt-Vector3(-7.057,4.314,2.071)
					if Vector2(delta.x,delta.z).length()<.584:toes=minf(toes,delta.y)
		if idx>=0:
			for b:int in hair:
				var tf:=frame*sk.get_bone_global_pose(b)
				for vertex:Vector3 in hair[b]:
					var at0:=tf*vertex
					var pane:Dictionary=space.doors.sashes[idx]
					var delta:Vector3=at0-pane.center
					if absf(delta.dot(pane.basis.z))<.106:
						crown=minf(crown,lintel-at0.y)
						jamb=minf(jamb,beam-absf(delta.dot(pane.basis.x)))
						frame_gap=minf(frame_gap,delta.y+.5*pane.height)
			for part:String in ["LeftUpperArm","RightUpperArm","Hips","Chest"]:
				var pt:Vector3=frame*sk.get_bone_global_pose(sk.find_bone(part)).origin
				var pane:Dictionary=space.doors.sashes[idx]
				var delta:Vector3=pt-pane.center
				if absf(delta.dot(pane.basis.z))<.142:
					jamb=minf(jamb,beam-absf(delta.dot(pane.basis.x))-.071)
					frame_gap=minf(frame_gap,delta.y+.5*pane.height-.101)
	print("SILL ",label," n ",count," gap ",low," lintel ",crown," width ",jamb," waist ",frame_gap," table ",toes," hands ",a.hand_error," step ",jump)
	check(a.route.is_empty() and jump<.156 and a.hand_error<.043,label+" has continuous reach and release")
	check(low>.002 and low<INF and (idx<0 or crown>.008 and crown<INF and jamb>.001 and frame_gap>.006) and toes>.012,label+" boots, hair and shoulders clear the frame")
	a.reset(actor)
	p.eye.position.y=1.65
	p.collision_mask=32

func staircase(direction:float):
	var top:=direction>0.
	var begin:=Vector3(4.112,3.473 if top else .023,-2.918 if top else 3.279)
	stand(begin,begin+UP*1.611+Vector3.BACK*direction,64.)
	advance(12)
	var planted:=0
	var tilting:=0.
	var sink:=0.
	var worst:=Vector3.ZERO
	var miss:=0.
	var swing:=0.
	var heel_error:=.0
	var toe_error:=.0
	var fixed:Dictionary={}
	key(KEY_W)
	var contact=cabin.crossing.hero.feet
	for k0 in 303:
		advance(1)
		var q:Vector3=cabin.local_player(game)
		if top and q.z>3.098 or not top and q.z< -2.847:break
		if not contact.active:continue
		check_boot_pose()
		var matrix:Transform3D=cabin.deck_frame.affine_inverse()*sk.global_transform
		for bone:int in soles:
			var i:=int(bone==sk.find_bone("RightFoot"))
			var shoe:=matrix*sk.get_bone_global_pose(bone)
			var grounded:bool=contact.fixed[i]
			var hi:=-INF
			var low:=INF
			var supported:=0
			var heel:=INF
			var toe:=INF
			var index:=Feet.level(shoe.origin.z)
			for sample:Vector3 in soles[bone]:
				var pt:=shoe*sample
				# The front edge of the oak overhangs the riser by 35 mm.
				var surface:=Feet.step_at(pt.z-.035)
				var error:=pt.y-surface
				if grounded:
					hi=maxf(hi,pt.y)
					low=minf(low,pt.y)
					if absf(error)<.019:supported+=1
					if error< -sink:
						sink=-error
						worst=pt
					if (pt.z-shoe.origin.z)*direction>.082:toe=minf(toe,absf(error))
					if (pt.z-shoe.origin.z)*direction<-.036:heel=minf(heel,absf(error))
				else:swing=maxf(swing,-error)
			if grounded:
				fixed[index]=true
				planted+=1
				miss=maxf(miss,1.-float(supported)/soles[bone].size())
				tilting=maxf(tilting,hi-low)
				heel_error=maxf(heel_error,heel)
				toe_error=maxf(toe_error,toe)
	key(KEY_W,false)
	advance(16)
	print("STAIRS ",direction," ",fixed.keys()," contacts ",planted," heel ",heel_error," toe ",toe_error," sink ",sink," worst ",worst," tilt ",tilting," swing ",swing," miss ",miss)
	check(fixed.size()==19 and planted>=124,"Contact all 18 treads and the landing")
	check(toe_error<.019 and heel_error<.019 and tilting<.018 and sink<.009,"Sole rests on its horizontal board")
	check(swing<.021,"Swing foot clears the next step nose")

func run():
	await boot()
	board()
	tap(KEY_V)
	actor=p.avatar.rig
	sk=actor.skeleton
	boot_weights(sk.get_node("FieldCoat"))
	for key in ["LeftFoot","RightFoot"]:collect(sk.get_node("FieldCoat"),key,true)
	collect(sk.get_node("Locks"),"Head",false)
	for i in space.doors.sashes.size():space.doors.sash(game,i)
	step(128)
	pose_run("Stair into",Vector3(2.814,.0,1.621),Vector3.RIGHT,-1)
	pose_run("Stair return",Vector3(4.053,Feet.height(1.895),1.895),Vector3.LEFT,-1)
	pose_run("Rail side",Vector3(-7.922,3.45,-3.683),Vector3.FORWARD,-1)
	pose_run("Rail fixed",Vector3(-7.912,3.45,2.896),Vector3.LEFT,-1)
	pose_run("Rail lookout",Vector3(4.083,3.45,-6.446),Vector3.FORWARD,-1)
	for item in [[0,-3.565,-2.64],[1,-3.177,2.866],[2,3.593,3.452],[3,-3.951,4.12],[4,-.104,-4.351],[5,-4.346,-4.696],[6,-4.397,2.585],[6,-7.944,2.943],[7,-5.185,-2.849],[7,-6.99,-3.671]]:
		var i:int=item[0]
		var s:Dictionary=space.doors.sashes[i]
		var q:=Vector3(item[1],.0 if i<3 else 3.45,item[2])
		var dir:Vector3=-s.basis.z*signf((q-s.center).dot(s.basis.z))
		check(Vault.fits(game,cabin.deck_frame,q),"Clear start for "+str(i))
		pose_run("Pane"+str(i),q,dir,i)
	staircase(-1.)
	staircase(1.)
	print("Rigid shoe samples ",rigid_samples," maximum world discrepancy ",boot_error)
	check(rigid_samples>39000 and boot_error<.0002,"No bending, scaling or sliding inside the sole")
	await cleanup()
