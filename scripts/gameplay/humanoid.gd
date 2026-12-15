extends Node3D

const Model=preload("res://art/characters/field_swordsman.glb")
var skeleton: Skeleton3D
var armor: MeshInstance3D
var face: MeshInstance3D
var tree:=AnimationTree.new()
var clock:=0.
var idle_offset:=0.
var expressions: Dictionary={}
var glance:=Vector2.ZERO
var head_index:=-1
var carrying:=false
var gait:=preload("res://scripts/gameplay/step_contact.gd").new()
var drape:=preload("res://scripts/gameplay/cloth/field_coat.gd").new()

func build(guard:=false,source:PackedScene=Model) -> void:
	carrying=not guard
	var model:=source.instantiate() as Node3D
	add_child(model)
	model.rotation.y=PI
	skeleton=model.get_node("AincradHumanoid/Skeleton3D")
	face=skeleton.get_node("Face")
	head_index=skeleton.find_bone("Head")
	for i in face.mesh.get_surface_count():
		var original:=face.get_active_material(i) as StandardMaterial3D
		if original.resource_name=="Sclera":
			var eye:=ShaderMaterial.new()
			eye.shader=preload("res://shaders/cornea.gdshader")
			face.set_surface_override_material(i,eye)
		elif original.resource_name=="Skin":
			var skin:=ShaderMaterial.new()
			skin.shader=preload("res://shaders/face.gdshader")
			skin.set_shader_parameter("skin",original.albedo_color)
			skin.set_shader_parameter("shadow_field",preload("res://art/characters/face_shadow.png"))
			skin.set_shader_parameter("hair_field",preload("res://art/characters/forelock.res"))
			face.set_surface_override_material(i,skin)
			look_materials.append(skin)
	_skin_layers()
	drape.setup(skeleton)
	look_materials.append(drape.material)
	armor=skeleton.get_node("Plate") as MeshInstance3D
	for i in armor.mesh.get_surface_count():
		var original:=armor.get_active_material(i) as StandardMaterial3D
		var metal:=ShaderMaterial.new()
		metal.shader=preload("res://shaders/plate.gdshader")
		metal.set_shader_parameter("alloy",original.albedo_color)
		armor.set_surface_override_material(i,metal)
	armor.set_instance_shader_parameter("heraldry",Color("#bf8445") if guard else Color("#507590"))
	armor.set_instance_shader_parameter("wear",.42 if guard else .12)
	var player:=model.get_node("AnimationPlayer") as AnimationPlayer
	player.get_animation("Idle").loop_mode=Animation.LOOP_LINEAR
	player.get_animation("Walk").loop_mode=Animation.LOOP_LINEAR
	var graph:=AnimationNodeBlendTree.new()
	player.get_animation("Invoke").loop_mode=Animation.LOOP_LINEAR
	for clip: String in ["Idle","Walk","Sword","Invoke"]:
		var node:=AnimationNodeAnimation.new()
		node.animation=clip
		graph.add_node(clip,node)
	graph.add_node("Locomotion",AnimationNodeBlend2.new())
	graph.connect_node("Locomotion",0,"Idle")
	graph.connect_node("Locomotion",1,"Walk")
	var upper:=AnimationNodeOneShot.new()
	upper.filter_enabled=true
	upper.fadein_time=.07
	upper.fadeout_time=.12
	var swing:=player.get_animation("Sword")
	for i in swing.get_track_count():
		var path:=swing.track_get_path(i)
		if not str(path).contains("Leg"): upper.set_filter_path(path,true)
	graph.add_node("SwordAction",upper)
	var casting:=AnimationNodeBlend2.new()
	casting.filter_enabled=true
	for i in swing.get_track_count():
		var path:=swing.track_get_path(i)
		if not str(path).contains("Leg"): casting.set_filter_path(path,true)
	graph.add_node("Invocation",casting)
	graph.connect_node("Invocation",0,"Locomotion")
	graph.connect_node("Invocation",1,"Invoke")
	graph.connect_node("SwordAction",0,"Invocation")
	graph.connect_node("SwordAction",1,"Sword")
	graph.connect_node("output",0,"SwordAction")
	model.add_child(tree)
	tree.anim_player=tree.get_path_to(player)
	tree.tree_root=graph
	tree.callback_mode_process=AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL
	tree.active=true
	tree.advance(.01)
	if guard:
		idle_offset=1.8
		var hand:=socket("LeftLowerArm")
		var shield:=preload("res://scripts/world/art.gd").gem(hand,Vector3(0,.08,-.02),Vector3(.18,.27,.054),preload("res://scripts/world/art.gd").material(Color("#49697b"),.87),8)
		shield.rotation.z=.12

func socket(bone:String) -> BoneAttachment3D:
	var point:=BoneAttachment3D.new()
	skeleton.add_child(point)
	point.bone_name=bone
	return point

func swing() -> void:
	tree.set("parameters/SwordAction/request",AnimationNodeOneShot.ONE_SHOT_REQUEST_FIRE)

func set_expression(weights:Dictionary) -> void:
	for key in expressions:
		if not weights.has(key): face.set_blend_shape_value(face.find_blend_shape_by_name(key),0)
	expressions.clear()
	for name_ in weights:
		var index:=face.find_blend_shape_by_name(name_)
		if index<0: continue
		var weight:=clampf(float(weights[name_]),0,1)
		if str(name_).begins_with("cheek") or str(name_).begins_with("nose"): weight*=.4
		expressions[name_]=weight
		face.set_blend_shape_value(index,weight)
	_glance(0.)

func _glance(dt:float) -> void:
	var move_x:float=expressions.get("eyeLookOutLeft",0.)-expressions.get("eyeLookInLeft",0.)+expressions.get("eyeLookInRight",0.)-expressions.get("eyeLookOutRight",0.)
	var move_y:float=expressions.get("eyeLookUpLeft",0.)-expressions.get("eyeLookDownLeft",0.)+expressions.get("eyeLookUpRight",0.)-expressions.get("eyeLookDownRight",0.)
	var aim:=Vector2(move_x*.085,move_y*.053)
	if expressions.is_empty():
		var phase:=fposmod(clock+idle_offset,7.51)
		aim+=Vector2(.064,.017)*(smoothstep(1.82,1.91,phase)-smoothstep(2.91,3.04,phase))
		aim-=Vector2(.049,.029)*(smoothstep(4.65,4.74,phase)-smoothstep(5.61,5.76,phase))
	glance=glance.lerp(aim,1.-exp(-dt*34.)) if dt>0. else aim
	face.set_instance_shader_parameter("gaze",glance)

func animate(dt:float,speed:float,charge:=0.) -> void:
	gait.clear(self)
	clock+=dt
	tree.set("parameters/Locomotion/blend_amount",clampf(speed/4.,0,1))
	var current:float=tree.get("parameters/Invocation/blend_amount")
	tree.set("parameters/Invocation/blend_amount",move_toward(current,smoothstep(0.,.48,charge),dt*4.))
	tree.advance(dt)
	_head_frame()
	_glance(dt)
	_contract(dt)
	if carrying: hold_at_rest()
	else: open_hand("Right",charge)
	open_hand("Left",charge)
	var blink:=maxf(0.,1.-absf(fmod(clock+idle_offset,3.67)-.09)/.09)
	for eye:String in ["eyeBlinkLeft","eyeBlinkRight"]:
		face.set_blend_shape_value(face.find_blend_shape_by_name(eye),maxf(blink,expressions.get(eye,0.)))

func _head_frame() -> void:
	var head_rot:=skeleton.get_bone_global_pose(head_index).basis*skeleton.get_bone_global_rest(head_index).basis.inverse()
	face.set_instance_shader_parameter("head_side",head_rot.x)
	face.set_instance_shader_parameter("head_axis",head_rot.z)

# In third person the palm is a real contact surface. The motion, gaze and
# perch come from the same keyed forearm before cloth and light are sampled.
# A tracked hand never passes through this procedural pose.
func welcome(amount:float,rise:float) -> Vector3:
	var load:=smoothstep(.0,1.,amount)
	var tip:=Vector3(.205,.025+rise*.27,-.992).normalized()
	var elbow:=Vector3(-.398,-.599+rise*.24,-.791)
	var forearm:=Vector3(.176,.659+rise*.45,-.841)
	orient("LeftUpperArm","LeftLowerArm",elbow,load)
	orient("LeftLowerArm","LeftHand",forearm,load)
	open_hand("Left",load*.27)
	var wrist:=skeleton.find_bone("LeftHand")
	var pose:=skeleton.get_bone_global_pose(wrist)
	var back:=Vector3.DOWN.slide(tip).normalized()
	var hand:=Basis(tip.cross(back).normalized(),tip,back)
	var goal:=skeleton.global_basis.inverse()*global_basis*hand
	pose.basis=pose.basis.orthonormalized().slerp(goal.orthonormalized(),load)
	turn_joint(wrist,pose.basis)
	var local:=skeleton.get_bone_global_pose(wrist)*Vector3(.0,.067,-.018)
	var head:=skeleton.get_bone_global_pose(head_index)
	var forward:=head.basis.z.normalized()
	var aim:=(head.origin+Vector3.UP*.067).direction_to(local+Vector3.UP*.065)
	var turn:=Quaternion(forward,aim)
	var gaze_weight:=clampf(.34/maxf(.34,turn.get_angle()),.0,1.)*load
	head.basis=Basis(Quaternion.IDENTITY.slerp(turn,gaze_weight))*head.basis
	turn_joint(head_index,head.basis)
	_head_frame()
	face.set_instance_shader_parameter("gaze",glance.lerp(Vector2(.052,-.102),load))
	return skeleton.to_global(local)

# Drive local pose corrections after the animation blend. The quick muscle
# bulge and the slower outer envelope are distinct. Neither moves joints.
var flexors:MeshInstance3D
var locks:MeshInstance3D
var wisps:MeshInstance3D
var regions:Array[Dictionary]=[]
var look_materials:Array[ShaderMaterial]=[]
var exertion:=0.

func _skin_layers() -> void:
	flexors=skeleton.get_node("Flexors")
	var outer:MeshInstance3D=skeleton.get_node("FieldCoat")
	locks=skeleton.get_node("Locks")
	var cached:={}
	wisps=skeleton.get_node_or_null("Flyaways")
	for mesh:MeshInstance3D in [outer,flexors,locks,wisps]:
		if not mesh:continue
		for i in mesh.mesh.get_surface_count():
			var src:=mesh.get_active_material(i) as StandardMaterial3D
			if src and src.resource_name=="Skin":
				var mat:=ShaderMaterial.new()
				mat.shader=preload("res://shaders/complexion.gdshader")
				mat.set_shader_parameter("skin",src.albedo_color)
				look_materials.append(mat)
				mesh.set_surface_override_material(i,mat)
				continue
			if not src or src.resource_name not in ["Midnight wool","Tunic","Hair","Hair tint","Facing","Leather","Piping"]: continue
			var kind:=String(src.resource_name)+str(mesh==wisps)
			if not cached.has(kind):
				var mat:=ShaderMaterial.new()
				mat.shader=preload("res://shaders/wardrobe.gdshader")
				mat.set_shader_parameter("dye",src.albedo_color)
				mat.set_shader_parameter("hair",src.resource_name.begins_with("Hair"))
				mat.set_shader_parameter("trim",src.resource_name=="Piping")
				mat.set_shader_parameter("fine",mesh==wisps)
				cached[kind]=mat
				look_materials.append(mat)
			mesh.set_surface_override_material(i,cached[kind])
	for side in ["Left","Right"]:
		for limb in ["Arm","Leg"]:
			var upper:String=side+"Upper"+limb
			regions.append({"a":skeleton.find_bone(upper),"b":skeleton.find_bone(side+"Lower"+limb),
				"c":skeleton.find_bone(side+("Hand" if limb=="Arm" else "Foot")),
				"muscle":flexors.find_blend_shape_by_name(upper+"Flex"),
				"sheath":flexors.find_blend_shape_by_name(upper+"Sheath"),"load":0.,"lag":0.})

func _contract(dt:float) -> void:
	exertion=0.
	for region:Dictionary in regions:
		var a:=skeleton.get_bone_global_pose(region.a).origin
		var b:=skeleton.get_bone_global_pose(region.b).origin
		var c:=skeleton.get_bone_global_pose(region.c).origin
		var bend:=(b-a).angle_to(c-b)
		var effort:=smoothstep(.14,1.08,bend)
		region.load=lerpf(region.load,effort,1.-exp(-26.*dt))
		region.lag=lerpf(region.lag,region.load,1.-exp(-8.4*dt))
		flexors.set_blend_shape_value(region.muscle,region.load)
		flexors.set_blend_shape_value(region.sheath,region.lag)
		exertion=maxf(exertion,region.load)
	face.set_instance_shader_parameter("tension",exertion)
	flexors.set_instance_shader_parameter("tension",exertion)

var damp:=0.
func finish_pose(dt:float,wind:Vector3,floor_y:float=-INF,gain:=1.) -> void:
	if not is_visible_in_tree():
		if not drape.first: reset_fabric()
		return
	drape.tick(dt,wind,damp,gain,floor_y)
	locks.set_instance_shader_parameter("flutter",drape.fly)
	locks.set_instance_shader_parameter("wetness",damp)
	if wisps:
		wisps.set_instance_shader_parameter("flutter",drape.fly*1.21)
		wisps.set_instance_shader_parameter("wetness",damp)

func reset_fabric() -> void:
	gait.release()
	drape.reset()
	locks.set_instance_shader_parameter("flutter",Vector2.ZERO)
	if wisps: wisps.set_instance_shader_parameter("flutter",Vector2.ZERO)

func wet(depth:float,dt:float) -> void:
	var next:=move_toward(damp,clampf(depth/.95,0.,1.),dt*(1.5 if depth>0. else .14))
	if next==damp: return
	damp=next
	flexors.set_instance_shader_parameter("wetness",damp)
	skeleton.get_node("FieldCoat").set_instance_shader_parameter("wetness",damp)

# Procedural rotation must never rewrite the animated local translation
# or inherit accumulated scale from a parent's global decomposition.
func turn_joint(joint:int,world_axes:Basis) -> void:
	var parent:=skeleton.get_bone_parent(joint)
	var axes:=world_axes.orthonormalized()
	if parent>=0:
		var parent_axes:=skeleton.get_bone_global_pose(parent).basis.orthonormalized()
		axes=parent_axes.transposed()*axes
	skeleton.set_bone_pose_rotation(joint,axes.get_rotation_quaternion().normalized())

func place_joint(joint:int,world_point:Vector3) -> void:
	var parent:=skeleton.get_bone_parent(joint)
	var at:=skeleton.get_bone_global_pose(parent).affine_inverse()*world_point if parent>=0 else world_point
	skeleton.set_bone_pose_position(joint,at)

# Re-aim a keyed joint after the manual animation tick. The vector is in
# avatar space. Length and inherited twist stay with the original skeleton.
func orient(bone:String,child:String,to:Vector3,weight:float) -> void:
	if weight<=.0001: return
	if bone.ends_with("UpperArm"):
		# Raise and protract the shoulder girdle before solving the humerus.
		# The opposite collar half stays seated at the base of the neck.
		var side:="Left" if bone=="LeftUpperArm" else "Right"
		var direction:=to.normalized()
		var elevation:=smoothstep(-.421,.935,direction.y)
		var sign_x:=-1. if side=="Left" else 1.
		var clavicle:=Vector3(sign_x,.086+.474*elevation,direction.z*.276)
		orient(side+"Shoulder",bone,clavicle,weight)
	var i:=skeleton.find_bone(bone)
	var j:=skeleton.find_bone(child)
	var pose:=skeleton.get_bone_global_pose(i)
	var old:Vector3=(skeleton.get_bone_global_pose(j).origin-pose.origin).normalized()
	var goal:Vector3=(skeleton.global_basis.inverse()*global_basis*to).normalized()
	var delta:=Quaternion.IDENTITY.slerp(Quaternion(old,goal),weight)
	pose.basis=Basis(delta)*pose.basis
	turn_joint(i,pose.basis)

func forward_bend(angle:float) -> void:
	# Distribute flexion across the lower and thoracic spine. A deep lean
	# should not rotate the waist through the raised leg.
	for pair in [["Spine",.49],["Chest",.35],["UpperChest",.16]]:
		var i:=skeleton.find_bone(pair[0])
		var pose:=skeleton.get_bone_global_pose(i)
		var axis:=skeleton.global_basis.inverse()*global_basis.x
		pose.basis=Basis(axis.normalized(),angle*float(pair[1]))*pose.basis
		turn_joint(i,pose.basis)

func high_step(dir:Vector3) -> Vector3:
	# Blend into the limit of the unbent pelvis without a velocity jump.
	var n:=dir.normalized()
	if n.y<-.356:return n
	var d:=Vector3(n.x,0.,n.z)
	if d.length_squared()<.0001:d=Vector3.FORWARD
	var y:float=-.236-.12*exp(-(n.y+.356)/.12)
	return d.normalized()*sqrt(1.-y*y)+Vector3.UP*y

func hold_at_rest() -> void:
	var elbow:=skeleton.get_bone_global_pose(skeleton.find_bone("RightLowerArm")).origin
	var hand:=skeleton.get_bone_global_pose(skeleton.find_bone("RightHand")).origin
	var lower:=skeleton.global_basis*elbow.direction_to(hand)
	var across:=global_basis*Vector3(-.12,-.44,.93).normalized()
	var fingers:=lower.slide(across)
	if fingers.length_squared()<.02: fingers=(-global_basis.y).slide(across)
	fingers=fingers.normalized()
	grip(Basis(across,fingers,across.cross(fingers)))

func open_hand(side:String,reach:float) -> void:
	# Resting fingers retain a cascade, the last two curl most. Separate
	# splay from flexion so an open gesture doesn't become a flat paddle.
	var sign_x:=1. if side=="Left" else -1.
	var open:=smoothstep(.04,.56,reach)
	var pulse:=sin(1.94*clock+sign_x*.71)
	var hand:=skeleton.find_bone(side+"Hand")
	skeleton.reset_bone_pose(hand)
	var wrist:=skeleton.get_bone_pose_rotation(hand)
	skeleton.set_bone_pose_rotation(hand,wrist*Quaternion(Vector3.UP,sign_x*(.173+.139*open+.027*pulse))*Quaternion(Vector3.RIGHT,-.051-.043*open))
	for i in 4:
		var finger:String=["Index","Middle","Ring","Little"][i]
		for j in 3:
			var joint:String=["Proximal","Intermediate","Distal"][j]
			var index:=skeleton.find_bone(side+finger+joint)
			skeleton.reset_bone_pose(index)
			var rest_q:=skeleton.get_bone_pose_rotation(index)
			var curl:float=([.17,.214,.298,.394][i]+.027*pulse)*[.94,1.23,.61][j]
			var tilt:float=[-.034,.014,.028,.074][i]*sign_x*(1.+1.34*open) if j==0 else 0.
			skeleton.set_bone_pose_rotation(index,rest_q*Quaternion(Vector3.BACK,tilt)*Quaternion(Vector3.RIGHT,-curl*(1.-.686*open)))
	for i in 3:
		var name_:String=side+"Thumb"+["Metacarpal","Proximal","Distal"][i]
		var id:=skeleton.find_bone(name_)
		skeleton.reset_bone_pose(id)
		var rest_q:=skeleton.get_bone_pose_rotation(id)
		skeleton.set_bone_pose_rotation(id,rest_q*Quaternion(Vector3.RIGHT,-.226+.111*open)*Quaternion(Vector3.BACK,sign_x*(.089-.13*open)))

func grip(frame:Basis) -> void:
	# The contact pose takes priority over the keyed idle fingers. Reset before
	# curling from their own bind rotations so a long hold cannot accumulate.
	clear_grip()
	var hand:=skeleton.find_bone("RightHand")
	var pose:=skeleton.get_bone_global_pose(hand)
	pose.basis=skeleton.global_basis.inverse()*frame
	turn_joint(hand,pose.basis)
	for finger in ["Index","Middle","Ring","Little"]:
		for joint in ["Proximal","Intermediate","Distal"]:
			var id:=skeleton.find_bone("Right"+finger+joint)
			var q:=skeleton.get_bone_pose_rotation(id)
			var bend:=.61 if joint=="Proximal" else 1.045 if joint=="Intermediate" else .836
			skeleton.set_bone_pose_rotation(id,q*Quaternion(Vector3.RIGHT,-bend))

	for index in 3:
		var id:=skeleton.find_bone(["RightThumbMetacarpal","RightThumbProximal","RightThumbDistal"][index])
		var base:=skeleton.get_bone_pose_rotation(id)
		var turn:float=[-.31,-.62,-.51][index]
		skeleton.set_bone_pose_rotation(id,base*Quaternion(Vector3.BACK,turn)*Quaternion(Vector3.RIGHT,-.29))

func clear_grip() -> void:
	for key in ["RightHand","RightThumbMetacarpal","RightThumbProximal","RightThumbDistal"]:
		skeleton.reset_bone_pose(skeleton.find_bone(key))
	for finger in ["Index","Middle","Ring","Little"]:
		for joint in ["Proximal","Intermediate","Distal"]:
			skeleton.reset_bone_pose(skeleton.find_bone("Right"+finger+joint))

# The hip rides the torso pose. Given a foot contact in avatar coordinates
# solve a two-link triangle and rotate the ankle back to the field plane.
func plant(side:String,target:Vector3,bias:Vector3,weight:float) -> void:
	if weight<=.0001: return
	var thigh:=side+"UpperLeg"
	var shin:=side+"LowerLeg"
	var foot:=side+"Foot"
	var a:=skeleton.get_bone_global_pose(skeleton.find_bone(thigh)).origin
	var b:=skeleton.get_bone_global_pose(skeleton.find_bone(shin)).origin
	var c:=skeleton.get_bone_global_pose(skeleton.find_bone(foot)).origin
	var hip:=to_local(skeleton.to_global(a))
	var l:=a.distance_to(b)
	var r:=b.distance_to(c)
	var d:=clampf(hip.distance_to(target),absf(l-r)+.001,l+r-.0002)
	var direction:=hip.direction_to(target)
	var along:=(l*l+d*d-r*r)/(2.*d)
	var bend:=sqrt(maxf(.0,l*l-along*along))
	var pole:=bias.slide(direction).normalized()
	var knee:=direction*along+pole*bend
	# Swivel the knee around the hip-to-ankle line at a deep crouch. The
	# ankle target and both segment lengths stay unchanged.
	if knee.y>-.098 and bend>.001:
		var down:=Vector3.DOWN.slide(direction)
		var row:=down.length()
		if row>.0001:
			var across:=direction.cross(down).normalized()
			var h:=clampf((direction.y*along+.098)/(row*bend),-1.,1.)
			var out:float=1. if pole.dot(across)>=0. else -1.
			pole=down.normalized()*h+across*out*sqrt(maxf(0.,1.-h*h))
			knee=direction*along+pole*bend
	orient(thigh,shin,knee,weight)
	orient(shin,foot,direction*d-knee,weight)
	var id:=skeleton.find_bone(foot)
	skeleton.reset_bone_pose(id)
	var current:=skeleton.get_bone_global_pose(id)
	var level:=skeleton.global_basis.inverse()*get_parent_node_3d().global_basis*Basis(Vector3.UP,PI)*skeleton.get_bone_global_rest(id).basis
	current.basis=current.basis.orthonormalized().slerp(level.orthonormalized(),weight)
	turn_joint(id,current.basis)

func clear_feet() -> void:
	for id in ["LeftFoot","RightFoot"]: skeleton.reset_bone_pose(skeleton.find_bone(id))
