extends RefCounted
## Desktop first person shows only the sleeves, wrists and fingers of the
## same skinned actor that the third-person view uses. No proxy glove in XR.
const UP:=Vector3.UP
var avatar
var rig
var bones:Skeleton3D
var limbs:Array[MeshInstance3D]=[]
var raised:=[0.,0.]
var targets:=[Vector3.ZERO,Vector3.ZERO]
var cursor:=0.
var duration:=0.
var anchor:=Vector3.ZERO
var action:=""
var hand_mark:=Vector3.ZERO
var palm_stamp:=Vector3.ZERO
var palm_on:=false
var installed:=false
var max_length_error:=0.
var was_visible:=true

func setup(game):
	if installed or game.xr_active():return
	installed=true
	avatar=game.player.avatar
	rig=avatar.rig
	bones=rig.skeleton
	var source:MeshInstance3D=bones.get_node("FieldCoat")
	for j in 2:
		var coat:=ArrayMesh.new()
		for clothes:MeshInstance3D in [source,bones.get_node("Flexors")]:
			for i in clothes.mesh.get_surface_count():
				var a:=clothes.mesh.surface_get_arrays(i)
				var positions:PackedVector3Array=a[Mesh.ARRAY_VERTEX]
				var tri:PackedInt32Array=a[Mesh.ARRAY_INDEX]
				var selected:=PackedInt32Array()
				for index in range(0,tri.size(),3):
					var v:=positions[tri[index]]
					if v.x*(1.-j*2.)>.178 and v.y>1.272:
						selected.append(tri[index])
						selected.append(tri[index+1])
						selected.append(tri[index+2])
				if selected.is_empty():continue
				a[Mesh.ARRAY_INDEX]=selected
				coat.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,a)
				coat.surface_set_material(coat.get_surface_count()-1,clothes.get_active_material(i))
		var part:=MeshInstance3D.new()
		part.name="CabinArm"+str(j)
		part.mesh=coat
		part.skin=source.skin
		part.custom_aabb=AABB(Vector3(-1.,-.24,-1.4),Vector3(2.,2.61,2.8))
		part.layers=32
		part.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		game.player.add_child(part)
		part.skeleton=part.get_path_to(bones)
		part.global_transform=source.global_transform
		part.hide()
		limbs.append(part)

func enter(game):
	if game.xr_active():return
	setup(game)
	was_visible=avatar.weapon.visible
	avatar.weapon.hide()
	raised=[0.,0.]
	duration=0.
	palm_on=false
	action=""

func leave():
	if not installed:return
	for arm in limbs:arm.hide()
	if is_instance_valid(avatar):avatar.weapon.visible=was_visible
	raised=[0.,0.]
	action=""
	duration=0.
	palm_on=false

func cue(label:String,where:Vector3,seconds:float):
	cursor=0.
	anchor=where
	action=label
	duration=seconds

func direct(s:String,child:String,toward:Vector3,weight:float):
	var i:=bones.find_bone(s)
	var current:=bones.get_bone_global_pose(i)
	var direction:Vector3=bones.get_bone_global_pose(bones.find_bone(child)).origin-current.origin
	var goal:Vector3=bones.global_basis.inverse()*toward
	if goal.length_squared()<.00001:return
	var turn:=Quaternion(direction.normalized(),goal.normalized())
	current.basis=Basis(Quaternion.IDENTITY.slerp(turn,weight))*current.basis
	rig.turn_joint(i,current.basis)

func place_hand(index:int,where:Vector3,aim:Vector3,up:Vector3,grasp:float,weight:float) -> Vector3:
	var side:="Left" if index==0 else "Right"
	var shoulder:=bones.find_bone(side+"UpperArm")
	var elbow:=bones.find_bone(side+"LowerArm")
	var wrist:=bones.find_bone(side+"Hand")
	var first:float=bones.get_bone_rest(elbow).origin.length()
	var last:float=bones.get_bone_rest(wrist).origin.length()
	var start:=bones.to_global(bones.get_bone_global_pose(shoulder).origin)
	var direction:=aim.normalized()
	var back:=up.slide(direction).normalized()
	if back.length_squared()<.1:back=avatar.global_basis.x.slide(direction).normalized()
	var basis:=Basis(direction.cross(back).normalized(),direction,back)
	var pos:=where-basis*Vector3(0.,.071,-.016)
	var vec:=pos-start
	var r:=clampf(vec.length(),absf(first-last)+.026,first+last-.002)
	var axis:=vec.normalized()
	var pole:Vector3=avatar.global_basis*Vector3(-.74 if not index else .74,-1.,.4)
	var sideward:=pole.slide(axis).normalized()
	var along:=(first*first-last*last+r*r)*.5/r
	var bend:=start+axis*along+sideward*sqrt(maxf(.0,first*first-along*along))
	var target:=start+axis*r
	direct(side+"UpperArm",side+"LowerArm",bend-start,weight)
	direct(side+"LowerArm",side+"Hand",target-bend,weight)
	rig.open_hand(side,.519*(1.-grasp))
	var pose:=bones.get_bone_global_pose(wrist)
	var final_basis:=bones.global_basis.inverse()*basis
	pose.basis=pose.basis.orthonormalized().slerp(final_basis.orthonormalized(),weight)
	rig.turn_joint(wrist,pose.basis)
	for finger in ["Index","Middle","Ring","Little"]:
		for j in 3:
			var id:=bones.find_bone(side+finger+["Proximal","Intermediate","Distal"][j])
			var angle:float=[.292,.58,.429][j]*grasp*weight
			bones.set_bone_pose_rotation(id,bones.get_bone_pose_rotation(id)*Quaternion(Vector3.RIGHT,-angle))
	var check_upper:Vector3=bones.to_global(bones.get_bone_global_pose(elbow).origin)
	var check_lower:Vector3=bones.to_global(pose.origin)
	max_length_error=maxf(max_length_error,maxf(absf(check_upper.distance_to(start)-first),absf(check_lower.distance_to(check_upper)-last)))
	return bones.to_global(pose*Vector3(0.,.071,-.016))

func step(game,room,pos:Vector3,dt:float):
	if not installed or game.xr_active():return
	var p=game.player
	cursor+=dt
	var crossing=game.keep.cabin.crossing.hero
	if crossing.busy() or crossing.landed:
		for limb in limbs:limb.visible=not p.third_person and not crossing.dropping and not crossing.landed and crossing.pose_time>.138
		raised.fill(0.)
		palm_on=false
		duration=0.
		return
	var in_range:bool=pos.distance_to(room.pins.ember)<2.48
	var palm:bool=room.hearth.hand_held and room.hearth.elapsed<0. and in_range and room.watching<0.
	var focus:bool=cursor<duration and room.watching<0.
	if not focus and not palm and raised[0]==0. and raised[1]==0.:
		for arm in limbs:arm.hide()
		palm_on=false
		return
	var third:bool=p.third_person
	if not third:avatar.animate(dt,0.,0.)
	var view:Transform3D=p.eye.global_transform
	var point:=anchor
	var pinch:=.619
	if action=="Drink":
		point=room.drinks.handle
		pinch=.811
		if focus and room.drinks.lean>.0001:
			var load:float=room.drinks.lean
			var hip:=bones.find_bone("Hips")
			var feet:=[bones.find_bone("LeftFoot"),bones.find_bone("RightFoot")]
			var at:=[bones.get_bone_global_pose(feet[0]).origin,bones.get_bone_global_pose(feet[1]).origin]
			var bend:Vector3=rig.global_basis*Vector3(.0,-.067,-.169)*load
			rig.place_joint(hip,bones.get_bone_global_pose(hip).origin+bones.global_basis.inverse()*bend)
			rig.gait.solved=true
			rig.forward_bend(-1.159*load)
			for i in 2:
				var foot:Vector3=rig.to_local(bones.to_global(at[i]))
				rig.plant("Left" if i==0 else "Right",foot,Vector3(.26*(2*i-1),0,-1),load)
	elif action=="Serve":
		if room.tea.drink>=0.:
			point=room.tea.cup.position+Vector3(.0,.007,.056)
		elif room.tea.serve>=0.:
			point=room.tea.pot.transform*Vector3(.0,.152,-.22)
	elif action.begins_with("Door"):
		var panel:Dictionary=room.panels[action.trim_prefix("Door")]
		point=room.doors.handle(panel,panel.open)
	elif action=="Food":
		var tray=room.snacks
		if tray.active>=0:
			var one:Dictionary=tray.portions[tray.active]
			point=one.model.transform*one.box.get_center()
			pinch=.781
	elif action=="Hem":
		point=room.linen.resting.target
		pinch=.324
	elif action=="Sew":
		point=room.sewing.eye
		pinch=.84
	elif action=="Bay":
		point=room.terrace.crank.transform*Vector3(.107,.0,.169)
	elif action=="Swirl":
		point=room.bath.hand_point+Vector3(.189*sin(cursor*6.),0.,.042)
		pinch=.037
	var target:Vector3=room.deck.to_global(point)
	var reach:=view.origin.distance_to(target)
	if reach>2.86:focus=false
	for i in 2:
		var will:bool=palm if i==0 else focus
		raised[i]=move_toward(raised[i],float(will),dt*(5.63 if will else 4.29))
		limbs[i].visible=not third and raised[i]>.055
		if will:targets[i]=view*Vector3(-.135,-.139,-.503) if i==0 else target
		if raised[i]<=.0:continue
		var u:=smoothstep(0.,1.,raised[i])
		var aim:Vector3=(targets[i]-view.origin).normalized()
		var down:=Vector3.DOWN if i==0 else UP
		if i==0:
			var end:=view.basis*Vector3(.21,.043,-.943)
			palm_stamp=place_hand(i,targets[i],end,down,.05,u)
			palm_on=will
		else:
			var intent:Vector3=targets[i]
			var finger:Vector3=(aim+view.basis.x*-.212+UP*.214).normalized()
			if (reach>.83 and action!="Drink") or action in ["Sew","Bay","Food","Paper"] or (action=="Serve" and room.tea.drink<.0):
				# Outside anatomical reach the hand only gestures; no arm stretch.
				var ratio:float=tan(deg_to_rad(p.camera.fov*.5))
				var gesture:=Vector3(.483*ratio,-.389*ratio,-.596)
				var centre:Vector3=view.affine_inverse()*target
				if centre.z<-.1:
					gesture.x+=clampf(centre.x*.096,-.045,.046)
					gesture.y+=clampf(centre.y*.142,-.028,.032)
				intent=view*gesture
				finger=(intent.direction_to(target)+view.basis.x*.06).normalized()
				pinch*=.326
			hand_mark=place_hand(i,intent,finger,down,pinch,u)

