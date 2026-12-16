extends CharacterBody3D

const Avatar = preload("res://scripts/gameplay/avatar.gd")
var xr: XROrigin3D
var river_land
var camera:=Camera3D.new()
var eye:=Node3D.new()
var first_hand:=Node3D.new()
var avatar:=Avatar.new()
var pitch:=-.075
var third_person:=false
var dash:=0.
var dash_lock:=0.
var jump_requested:=false
var max_extent:=52.
var shake:=0.

func build() -> void:
	collision_layer=4
	collision_mask=3
	floor_snap_length=.30
	var capsule:=CapsuleShape3D.new()
	capsule.radius=.30
	capsule.height=1.8
	var col:=CollisionShape3D.new()
	col.shape=capsule
	col.position.y=.91
	add_child(col)
	add_child(eye)
	eye.position.y=1.65
	eye.add_child(camera)
	camera.current=true
	camera.near=.055
	camera.far=245
	camera.fov=72
	camera.add_child(first_hand)
	add_child(avatar)
	avatar.build(first_hand)
	set_view(false)

func set_view(third: bool) -> void:
	third_person=third
	first_hand.visible=not third
	avatar.visible=third
	update_camera(0)

func turn(delta: Vector2) -> void:
	rotation.y-=delta.x*.00225
	pitch=clampf(pitch-delta.y*.0021,-1.24,1.19)

func update_camera(dt: float) -> void:
	eye.rotation.x=pitch
	var local_offset:=Vector3.ZERO
	var interior:=collision_mask==32
	if third_person:
		local_offset=Vector3(.23,.24,1.49) if interior else Vector3(.65,.61,3.50)
		var from:=eye.global_position
		var to:=eye.to_global(local_offset)
		var hit:=trace(from,to,collision_mask)
		if not hit.is_empty():
			local_offset *= maxf(.04,(from.distance_to(hit.position)-.20)/from.distance_to(to))
	camera.position=local_offset
	camera.rotation=Vector3.ZERO
	if third_person:
		var forward:=-eye.global_basis.z
		var focus:=eye.global_position+forward*42.
		var target_hit:=trace(eye.global_position,focus,32 if interior else 11)
		if not target_hit.is_empty():
			focus=target_hit.position
		camera.look_at(focus,Vector3.UP)
	shake=move_toward(shake,0,dt*1.7)
	camera.h_offset=sin(Time.get_ticks_msec()*.062)*.025*shake
	camera.v_offset=cos(Time.get_ticks_msec()*.071)*.022*shake

func trace(from: Vector3,to: Vector3,mask:=3) -> Dictionary:
	var q:=PhysicsRayQueryParameters3D.create(from,to,mask,[get_rid()])
	return get_world_3d().direct_space_state.intersect_ray(q)

func cast_origin() -> Vector3:
	if xr:
		if xr.weapon.visible: return avatar.crystals[1].global_position
		return xr.aim_ray().translated_local(Vector3(.12,-.12,-.22)).origin
	return avatar.crystals[0 if third_person else 1].global_position

func target() -> Vector3:
	var start: Vector3
	var dir: Vector3
	if xr:
		var ray: Transform3D=xr.aim_ray()
		start=ray.origin
		dir=-ray.basis.z
	else:
		var center:=get_viewport().get_visible_rect().size*.5
		start=camera.project_ray_origin(center)
		dir=camera.project_ray_normal(center)
	var hit:=trace(start,start+dir*42.,11)
	# Water is not a walkable collider. Intersect the sight ray with the
	# surface before the bed, but never through the bridge, a prop or ice.
	if river_land and dir.y<-.0001:
		if river_land.river and river_land.river.lake:
			var ahead:float=(river_land.FirstFloor.WATER-start.y)/dir.y
			if ahead>0. and ahead<42. and (hit.is_empty() or start.distance_to(hit.position)>ahead):
				var surface:=start+dir*ahead
				if river_land.river.lake.contains(surface):return surface
		var range_m:float=(river_land.WATER_Y-start.y)/dir.y
		if range_m>0. and range_m<42. and (hit.is_empty() or start.distance_to(hit.position)>range_m):
			var crossing:=start+dir*range_m
			if river_land.shore(crossing.x,crossing.z)<0.: return crossing
	if not hit.is_empty():
		return hit.position
	return position+Vector3(dir.x,0,dir.z).normalized()*23.+Vector3.UP*.15

func run(dt:float,charge:float,allow_move:bool,wet_land=null) -> void:
	var input:=Vector2.ZERO
	if allow_move:
		input=Vector2(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W))).normalized()
	var dir:=transform.basis*Vector3(input.x,0,input.y)
	if xr and allow_move and xr.platform.controller_aim():
		var stick:Vector2=xr.support_hand.get_vector2(&"primary")
		if stick.length()>.17:
			var ahead:=facing()
			dir=(ahead*stick.y+ahead.cross(Vector3.UP)*stick.x).limit_length(1.)
	var running:=Input.is_physical_key_pressed(KEY_SHIFT)
	var speed:=7.4 if running else 4.55
	dash=maxf(0,dash-dt)
	dash_lock=maxf(0,dash_lock-dt)
	if dash>0 and allow_move:
		dir=dir if dir.length_squared()>.01 else -transform.basis.z
		speed=14.5
	var water:=0.
	var current:=Vector3.ZERO
	if wet_land!=null:
		water=clampf(wet_land.river.depth(wet_land,position)/.9,0.,1.)
		# Never pull a stationary headset along. Stick locomotion can feel the
		# current, room-scale tracking remains one-to-one.
		if water>0. and (not xr or dir.length_squared()>.01):
			current=wet_land.river.flow(wet_land,position)*water
	var goal:=dir*speed*(1.-.62*water)+current
	var accel:=lerpf(49.,13.,water)
	velocity.x=move_toward(velocity.x,goal.x,dt*accel)
	velocity.z=move_toward(velocity.z,goal.z,dt*accel)
	if not is_on_floor():
		velocity.y-=dt*(17.6-water*8.)
		velocity.y*=exp(-water*dt*2.6)
	elif jump_requested and allow_move:
		velocity.y=6.2
	jump_requested=false
	var impact:=maxf(0.,-velocity.y)
	move_and_slide()
	if wet_land!=null: wet_land.river.feet(wet_land,position,impact)
	position.x=clampf(position.x,-max_extent,max_extent)
	position.z=clampf(position.z,-max_extent,max_extent)
	avatar.animate(dt,Vector2(velocity.x,velocity.z).length(),charge)
	if third_person and allow_move and is_on_floor() and dash<=0.:
		avatar.rig.gait.advance(avatar.rig,dt,get_real_velocity(),self)
	else:
		avatar.rig.gait.release()
	update_camera(dt)

func facing() -> Vector3:
	var direction:Vector3=-xr.head.global_basis.z if xr else -global_basis.z
	return Vector3(direction.x,0,direction.z).normalized()

func guards_against(attack_direction:Vector3) -> bool:
	var guarding:bool=xr.blocked if xr else Input.is_physical_key_pressed(KEY_G)
	return guarding and facing().dot(-attack_direction)>.30

func try_dash() -> void:
	if dash_lock<=0:
		dash=.16
		dash_lock=.71
