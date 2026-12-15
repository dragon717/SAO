extends RefCounted
## The actor crosses an authored rail or an open casement, using the local
## moving frame until release. A meadow fall then uses its own world frame.
const Feet=preload("res://scripts/world/howl/stair_feet.gd")
const Reach=preload("res://scripts/world/howl/reach.gd")
const UP:=Vector3.UP
var feet:=Feet.new()
var reach:=Reach.new()
var route:Dictionary={}
var pose_time:=0.
var dropping:=false
var landed:=false
var world:=Vector3.ZERO
var speed:=Vector3.ZERO
var count:=0
var last_kind:=""
var hand_error:=INF
var visits:=0
var clearance:=INF
var actual_gap:=INF
var local_foot:=Vector3.ZERO
var last_contact:=Vector3.ZERO
var waist_shift:=.0
var air_time:=0.
var land_age:=0.
var impact:=0.
var metric:=1.
var crossed:=-1
var nearest_exit:=-1
var near_size:=1.
var max_resize:=0.

static func plan(label:String,start:Vector3,edge:Vector3,dir:Vector3,goal:Vector3,off:=false,window:=-1) -> Dictionary:
	var height:=edge.y-start.y
	if height<.23 or height>1.81:return {}
	return {"kind":label,"start":start,"edge":edge,"face":dir.normalized(),"finish":goal,
		"exterior":off,"window":window,"duration":.917+height*.154+maxf(.0,start.distance_to(edge)-1.45)*.152}

static func fits(game,deck:Transform3D,at:Vector3) -> bool:
	var probe:=PhysicsShapeQueryParameters3D.new()
	var shell:=CapsuleShape3D.new()
	shell.height=1.8
	shell.radius=.30
	probe.shape=shell
	probe.collision_mask=32
	probe.transform=deck*Transform3D(Basis.IDENTITY,at+UP*.982)
	return game.player.get_world_3d().direct_space_state.intersect_shape(probe,1).is_empty()

static func possible(game,cabin,q:Vector3,facing:Vector3,check_space:=true) -> Dictionary:
	var deck:Transform3D=cabin.deck_frame
	var dir:=(facing*Vector3(1,0,1)).normalized()
	var rt=cabin.space
	# The exposed side of the stair. Higher uprights and the cabinet
	# under the upper flight are not approached from the lower floor.
	if q.z>1.194 and q.z<2.84 and q.x>1.88 and q.x<4.424:
		var out:=q.x>3.19 and dir.x<-.42
		var onto:=q.x<3.19 and dir.x>.423
		if (out or onto) and (q.y<.105 or Feet.stair(q)):
			var z:=clampf(q.z+dir.z*.165,1.55,2.476)
			var y:=Feet.height(z)
			var edge:=Vector3(3.197,y+.99,z)
			var target:=Vector3(2.558,.023,z) if out else Vector3(3.952,Feet.height(z-.107)+.072,z-.107)
			if not check_space or fits(game,deck,target):
				return plan("Stair",q,edge,Vector3.LEFT if out else Vector3.RIGHT,target)
	if rt.north.surface(q) and q.z< -5.245:
		var arc=rt.north
		var local:Vector3=(q-arc.center).slide(UP)
		var outward:Vector3=arc.axis(q+dir*.147)
		var angle:=clampf(atan2(outward.x,-outward.z),-1.391,1.391)
		var edge:Vector3=arc.handhold(angle)
		var exit:Vector3=arc.axis(edge)
		if dir.dot(exit)>.542 and local.length()>arc.rail-1.152:
			if rt.panels.Lookout.open>.21 and local.x<-.211 and local.x>-.742 and local.z> -1.318:return {}
			var rail_jump:=plan("Rail",q,edge,exit,edge+exit*.996-UP*.537,true)
			if not rail_jump.is_empty():rail_jump.arc=angle
			return rail_jump
	if absf(q.y-3.45)<.214 and q.x< -6.169:
		var hold=rt.terrace
		var middle:bool=q.z>hold.MIN_Z+.184 and q.z<hold.MAX_Z-.184
		var x0:float=hold.X0-(hold.travel if middle else 0.)
		if dir.x<-.484 and q.x-x0<1.324 and q.x>x0-.21 and q.z> -4.19 and q.z<3.696:
			var front:=Vector3(x0,4.543,q.z)
			if middle and absf(hold.speed)>.016:return {}
			var flower:=minf(absf(q.z+3.13),minf(absf(q.z-.942),absf(q.z-2.961)))<.618
			if flower:front.y+=.249
			return plan("Rail",q,front,Vector3.LEFT,front+Vector3.LEFT*.96-UP*.562,true)
		for z:float in [-4.41,3.858,hold.MIN_Z,hold.MAX_Z]:
			var bay:bool=z==hold.MIN_Z or z==hold.MAX_Z
			if bay and (not hold.supported or q.x>hold.X0-.271):continue
			if not bay and q.x<hold.X0+.086:continue
			var side:=signf(z-q.z)
			if absf(z-q.z)>1.13 or dir.z*side<.51:continue
			var edge:=Vector3(q.x,4.543,z)
			return plan("Rail",q,edge,Vector3.BACK*side,edge+Vector3.BACK*side*1.07-UP*.519,true)
	# An open sash has a real sill, jambs and a usable clear width. The
	# upper pair over the terrace can be crossed both ways.
	for i in rt.doors.sashes.size():
		var pane:Dictionary=rt.doors.sashes[i]
		if not pane.unlatched or pane.open<.921 or pane.half<.488:continue
		var normal:Vector3=pane.basis.z
		var d:Vector3=q-pane.center
		var side:=signf(normal.dot(d))
		var depth:=absf(normal.dot(d))
		var along:float=d.dot(pane.basis.x)
		var chair_side:bool=i==6 and side<0.
		if depth>(2.317 if chair_side else 1.953) or absf(along)>pane.half+.368:continue
		if normal.dot(dir)*side>-.55 or absf(q.y+1.729-pane.center.y)>.655:continue
		var can_cross:=true
		for r:Dictionary in rt.linen.curtains.pairs:
			if r.window==i and r.draw>.71:can_cross=false
		if not can_cross:continue
		var across:Vector3=-normal*side
		var sill:Vector3=pane.center-UP*(pane.height*.5-.036)
		var floor0:float=3.45 if pane.center.y>3.4 else 0.
		var terrace:bool=i in [6,7]
		if side<0. and not terrace:continue
		if i==6:
			# The sewing bench and the veranda tea service leave no room
			# directly below the sill. Cross beside the hat, use the seat
			# next to the table, then step down into the open side aisle.
			var bench:=Vector3(-5.211,4.303,2.453)
			var seat:=Vector3(-7.047,4.036,2.928)
			var foot:=Vector3(-4.49,3.462,2.441) if chair_side else Vector3(-7.941,3.462,2.935)
			if chair_side and (q.x> -7.54 or q.z<2.32):continue
			if not fits(game,deck,foot):continue
			var crossing:=plan("Window",q,sill+Vector3.BACK*.104,across,foot,false,i)
			if crossing.is_empty():continue
			crossing.perch=seat if chair_side else bench
			crossing.descent=bench if chair_side else seat
			crossing.hold=.683 if chair_side else .782
			crossing.release=.731 if chair_side else .693
			crossing.duration+=crossing.hold+crossing.release
			return crossing
		if terrace:
			var drop:=sill+across*.894
			drop.y=floor0+.019
			for extra:float in [.0,.27,-.27,.57,-.57,.806,-.806]:
				var landing:Vector3=drop+pane.basis.x*extra
				if landing.z>3.55 or landing.z< -4.065:continue
				if fits(game,deck,landing):return plan("Window",q,sill,across,landing,false,i)
			continue
		var job:=plan("Window",q,sill,across,sill+across*.931-UP*.272,true,i)
		if i==1 and not job.is_empty():
			# The projecting wheel is higher than the window. Come to
			# the free end of the chart desk before loading the sill.
			var flank:=1. if q.x>=-3.308 else -1.
			job.perch=Vector3(-3.308+flank*.525,1.003,3.949)
			job.via=Vector3(-3.308+flank*.689,.0,2.987)
			job.hold=.744+minf(.438,q.distance_to(job.via)*.463)
			job.duration+=job.hold
		elif i==0 and not job.is_empty():
			# This bay has a real seat and a back higher than its sill.
			# Take the weight on the cushion, then clear the padded crest.
			job.perch=Vector3(-4.234,.499,-2.991)
			job.edge=Vector3(-4.824,1.185,-3.0045)
			job.hold=.628
			job.duration+=job.hold
		return job
	return {}

func busy() -> bool:return not route.is_empty() or dropping

func reset(rig):
	if rig:feet.release(rig)
	route={}
	pose_time=0.
	dropping=false
	landed=false
	count=0
	last_kind=""
	metric=1.
	crossed=-1
	nearest_exit=-1
	near_size=1.
	max_resize=0.
	speed=Vector3.ZERO
	local_foot=Vector3.ZERO
	waist_shift=0.

func start(job:Dictionary,rig):
	if busy() or job.is_empty():return false
	feet.release(rig)
	reach.bones=rig.skeleton
	reach.rig=rig
	reach.avatar=rig
	pose_time=0.
	route=job.duplicate()
	last_kind=route.kind
	local_foot=route.start
	hand_error=INF
	visits=0
	clearance=INF
	actual_gap=INF
	dropping=false
	landed=false
	waist_shift=0.
	return true

func foot_path(start:Vector3,finish:Vector3,bar:Vector3,u:float,side:float) -> Vector3:
	var dir:Vector3=route.face
	var lateral:=UP.cross(dir).normalized()
	var offset:=lateral*side
	var t:=smoothstep(.0,1.,u)
	var p:=start.lerp(finish,t)
	var cross_at:=bar+UP*(.146+.065*sin(PI*t))+offset*(.147+.076*sin(t*PI))
	p=p.lerp(cross_at,smoothstep(.014,.4,t)*(1.-smoothstep(.569,.995,t)))
	var crest:=smoothstep(.055,.41,u)*(1.-smoothstep(.611,.968,u))
	p.y=maxf(p.y,lerpf(lerpf(start.y,finish.y,t),bar.y+.213,crest))
	return p

func update(game,cabin,rig,dt:float,player:bool) -> Vector3:
	var deck:Transform3D=cabin.deck_frame
	var p=game.player
	if dropping:return airborne(game,rig,dt,player)
	if route.is_empty():return local_foot
	var anchor:Vector3=route.start
	var edge:Vector3=route.edge
	var finish:Vector3=route.get("descent",route.finish)
	var dir:Vector3=route.face
	var prior:float=pose_time
	pose_time+=dt
	var hold:float=route.get("hold",0.)
	var release:float=route.get("release",0.)
	var cross_end:float=route.duration-release
	if hold>0.:
		if pose_time<=hold:
			step_support(game,cabin,rig,dt,player,pose_time/hold,false)
			return local_foot
		anchor=route.perch
	if release>0. and pose_time>=cross_end:
		var t:=clampf((pose_time-cross_end)/release,.0,1.)
		step_support(game,cabin,rig,dt,player,t,true)
		if t>=1.:
			if player:p.eye.position.y=1.65
			route={}
			count+=1
			game.sound.field.hit(&"joint",deck*local_foot,-17.,.932,2.2)
		return local_foot
	var u:float=clampf((pose_time-hold)/(cross_end-hold),.0,1.)
	var near:=anchor.lerp(edge-dir*.42,.581)
	near.y=anchor.y
	var start:=anchor.lerp(near,smoothstep(0.,.211,u))
	var upper:=edge+dir*.03-UP*.034
	var first:=smoothstep(.102,.536,u)
	var second:=smoothstep(.535,.972,u)
	local_foot=start.lerp(upper,first).lerp(finish,second)
	var knee:=smoothstep(.04,.331,u)*(1.-smoothstep(.636,.961,u))
	var grip:=smoothstep(.071,.276,u)*(1.-smoothstep(.512,.694,u))
	if hold>0.:grip=maxf(grip,.4*(1.-smoothstep(0.,.21,u)))
	var crouch:=maxf(.141*sin(PI*smoothstep(0.,.256,u)),(.369+.137*smoothstep(.297,.516,u))*knee)
	waist_shift=crouch
	var heading:=deck.basis*dir
	var yaw:=atan2(-heading.x,-heading.z)
	if player:
		p.global_position=deck*local_foot
		if not game.xr_active():p.rotation.y=lerp_angle(p.rotation.y,yaw,minf(1.,dt*11.))
		p.velocity=Vector3.ZERO
		p.update_camera(dt)
		# Crouch under the lintel; leave the tracked head transform alone.
		if not game.xr_active():
			var amount:=.773 if route.kind=="Window" else .446
			p.eye.position.y=1.65-knee*amount
	else:
		rig.global_position=deck*local_foot
		rig.rotation.y=yaw
	rig.animate(dt,0.,0.)
	var sk:Skeleton3D=rig.skeleton
	var hip:=sk.find_bone("Hips")
	var pose:=sk.get_bone_global_pose(hip)
	var lateral:=UP.cross(dir)
	var offset:Vector3=deck.basis*(lateral*.086*sin(PI*u)*knee-dir*.119*knee-UP*crouch)
	pose.origin+=sk.global_basis.inverse()*offset
	rig.place_joint(hip,pose.origin)
	rig.gait.solved=true
	rig.forward_bend(-1.642*knee)
	var holds:Array[Vector3]=[]
	for j in 2:
		var mount:=edge+lateral*(.206*(1.-2.*j))
		if route.kind=="Stair":mount.y=Feet.height(mount.z)+.988
		if route.has("arc"):mount=cabin.space.north.support(mount)
		holds.append(deck*mount)
	# Follow the hands with the pelvis. This keeps both support arms
	# inside their reach envelopes, including on the sloping oak rail.
	var adjust:=Vector3.ZERO
	for it in 4:
		for j in 2:
			var label:="Left" if j==0 else "Right"
			var shoulder:=sk.to_global(sk.get_bone_global_pose(sk.find_bone(label+"UpperArm")).origin)
			var axis:=holds[j]+UP*.021-heading*.071-shoulder-adjust
			var excess:=axis.length()-.528
			if excess>.0:adjust+=axis.normalized()*excess
	pose=sk.get_bone_global_pose(hip)
	pose.origin+=sk.global_basis.inverse()*(adjust.limit_length(.319)*grip)
	rig.place_joint(hip,pose.origin)
	var fingertips:=0.
	for j in 2:
		var side:=1.-2.*j
		var palm:Vector3=holds[j]
		var arm:Vector3=reach.place_hand(j,palm+UP*.017,(heading+UP*.112).normalized(),UP,.596,grip)
		fingertips=maxf(fingertips,palm.distance_to(arm))
		var v:=clampf((u-(.147 if j==0 else .233))/.681,0.,1.)
		var off:=lateral*side*.113+UP*Feet.ANKLE
		var q:=foot_path(anchor+off,finish+off,edge,v,side)
		var pass_point:=absf((q-edge).dot(dir))
		if pass_point<.387:
			var wood:float=Feet.height(q.z)+.99 if route.kind=="Stair" else edge.y
			q.y=maxf(q.y,lerpf(q.y,wood+.222,1.-smoothstep(.277,.387,pass_point)))
		if pass_point<.125:clearance=minf(clearance,q.y-edge.y-.091)
		rig.plant("Left" if j==0 else "Right",rig.to_local(deck*q),Vector3(-side*.63,.76,-1.),smoothstep(.0,.19,u)*(1.-smoothstep(.883,.999,u)))
		var foot_id:=sk.find_bone("LeftFoot" if j==0 else "RightFoot")
		var ankle:=deck.affine_inverse()*sk.to_global(sk.get_bone_global_pose(foot_id).origin)
		var surface:float=Feet.height(ankle.z)+.99 if route.kind=="Stair" else edge.y
		if absf((ankle-edge).dot(dir))<.127:actual_gap=minf(actual_gap,ankle.y-surface-.098)
	if grip>.932:
		hand_error=minf(hand_error,fingertips)
		visits+=1
	if prior<hold+(cross_end-hold)*.228 and u>=.228:game.sound.field.hit(&"joint",deck*edge,-19.,1.16,2.6)
	if u>=1.:
		if player:p.eye.position.y=1.65
		var external:bool=route.exterior
		if external:
			crossed=route.window
			if crossed<0:crossed=9 if route.has("arc") else 8
		route={}
		if external:
			dropping=true
			air_time=0.
			landed=false
			var separation:=.0 if player else 1.21
			var impulse:=dir*3.36+lateral*separation-UP*1.12
			var axes:Basis=cabin.seam.transport(self,crossed,finish,impulse,dt)
			var facing:Vector3=(axes*heading).slide(UP).normalized()
			var heading_angle:=atan2(-facing.x,-facing.z)
			if player:
				p.collision_mask=3
				p.global_position=world
				p.velocity=speed
				p.rotation.y=heading_angle
				p.update_camera(dt)
			else:
				rig.global_position=world
				rig.rotation.y=heading_angle
		else:
			count+=1
			game.sound.field.hit(&"joint",deck*finish,-15.,.918,2.2)
	return local_foot

func step_support(game,cabin,rig,dt:float,player:bool,u:float,descending:bool):
	var deck:Transform3D=cabin.deck_frame
	var direction:Vector3=route.face
	var anchor:Vector3=route.finish if descending else route.start
	var perch:Vector3=route.descent if descending else route.perch
	var edge:Vector3=route.edge
	if descending:u=1.-u
	if route.has("via"):
		var approach:Vector3=route.via
		var across:=smoothstep(.0,.384,u)
		anchor=anchor.lerp(approach,across)
		u=clampf((u-.343)/.657,.0,1.)
	var q:=anchor.lerp(perch,smoothstep(.176,.972,u))
	q.y=lerpf(anchor.y,perch.y,smoothstep(.143,.85,u))
	local_foot=q
	var heading:=deck.basis*direction
	var yaw:=atan2(-heading.x,-heading.z)
	if player:
		game.player.global_position=deck*q
		game.player.velocity=Vector3.ZERO
		if not game.xr_active():game.player.rotation.y=lerp_angle(game.player.rotation.y,yaw,minf(1.,dt*13.))
		game.player.update_camera(dt)
	else:
		rig.global_position=deck*q
		rig.rotation.y=yaw
	rig.animate(dt,0.,0.)
	var lean:=sin(u*PI)
	rig.forward_bend(-.32*lean)
	if route.window!=0:
		# Flex the supporting leg on loading and landing. The body moves
		# first, then the trailing foot leaves the lower surface.
		var sk:Skeleton3D=rig.skeleton
		var hip:=sk.find_bone("Hips")
		var pelvis:=sk.get_bone_global_pose(hip)
		rig.place_joint(hip,pelvis.origin-sk.global_basis.inverse()*UP*(.201*lean))
		rig.gait.solved=true
	var sideaxis:=UP.cross(direction)
	for j in 2:
		var side:=1.-2.*j
		var t:=clampf((u-.392*j)/.604,0.,1.)
		var narrow:bool=route.window==1 or route.window==6
		var foot:=anchor.lerp(perch,smoothstep(.323 if narrow else .17,.883,t))+sideaxis*(.087 if narrow else .106)*side
		foot.y=lerpf(anchor.y,perch.y,smoothstep(.0,.549,t))+Feet.ANKLE+sin(PI*t)*.115
		rig.plant("Left" if j==0 else "Right",rig.to_local(deck*foot),Vector3(-side*.24,.224,-1.),1.)
		var contact:=edge if not descending else perch+direction*.185
		reach.place_hand(j,deck*(contact+sideaxis*side*.19),heading,UP,.213,smoothstep(.21,.88,u)*.39)
	if route.window==0 and u>.4 and u<.877:
		var seat=cabin.space.linen.pads.parts[2]
		seat.poke(q-seat.mesh.position,.814)
	var period:float=route.release if descending else route.hold
	if u>.4 and u-dt/period<=.4:game.sound.field.hit(&"ink",deck*perch,-18.,.78,2.)

func airborne(game,rig,dt:float,player:bool) -> Vector3:
	var p=game.player
	speed.y=maxf(-27.,speed.y-17.6*dt)
	var next:=world+speed*dt
	var hit:Dictionary=p.trace(world+UP*.08,next-UP*.035,3)
	if not hit.is_empty() and hit.normal.y>.446 and speed.y<0.:
		next=hit.position+UP*.014
		landed=true
	elif next.y<=game.land.height_at(next.x,next.z)+.018:
		next.y=game.land.height_at(next.x,next.z)+.018
		landed=true
	world=next
	if player:
		p.global_position=world
		p.velocity=speed
		p.update_camera(dt)
	else:rig.global_position=world
	rig.animate(dt,.31,0.)
	air_time+=dt
	var unfold:=smoothstep(.0,.291,air_time)
	var rise:=sin(air_time*4.621)
	var absorb:=1.-smoothstep(.0,2.382,world.y-game.land.height_at(world.x,world.z))
	rig.forward_bend(-.106-.21*absorb)
	for j in 2:
		var hand:="Left" if j==0 else "Right"
		var sign0:=2.*j-1.
		var sweep:=Vector3(sign0*(.544+.219*unfold),-.419+.743*unfold+.167*rise*sign0,-.439+.301*unfold)
		rig.orient(hand+"UpperArm",hand+"LowerArm",sweep,.91)
		rig.orient(hand+"LowerArm",hand+"Hand",sweep+Vector3(.0,.259,-.396),.879)
		rig.open_hand(hand,.441)
		rig.orient(hand+"UpperLeg",hand+"LowerLeg",Vector3(.148*sign0,-.79,-.386+.299*sign0*rise-.236*absorb),.951)
		rig.orient(hand+"LowerLeg",hand+"Foot",Vector3(.113*sign0,-.568,.274+.312*absorb-.193*rise*sign0),.883)
	if landed:
		land_age=0.
		impact=clampf(absf(speed.y)*.018,.141,.306)
		last_contact=world
		dropping=false
		count+=1
		game.sound.field.hit(&"joint",world,-11.,.872,2.98)
		if game.land.river.depth(game.land,world)>.04:
			game.land.river.disturb(game.land,world,-1.19,.456)
		speed=Vector3.ZERO
		if player:p.velocity=Vector3.ZERO
	return local_foot



func absorb(game,rig,dt:float):
	# Decelerate the physical pelvis and plant the two feet on the bank.
	# The supported foot is never driven by a camera bob or a tween.
	land_age+=dt
	var q:=smoothstep(.0,.073,land_age)*(1.-smoothstep(.084,.341,land_age))
	var arms:=1.-smoothstep(.0,.316,land_age)
	rig.animate(dt,0.,0.)
	var sk:Skeleton3D=rig.skeleton
	var hip:=sk.find_bone("Hips")
	var pose:=sk.get_bone_global_pose(hip)
	pose.origin.y-=impact*q+.041
	rig.place_joint(hip,pose.origin)
	rig.gait.solved=true
	rig.forward_bend(-q*.461)
	for j in 2:
		var direction:=2.*j-1.
		var label:="Left" if not j else "Right"
		var foot:=Vector3(direction*.154,.102,.121*direction)
		var at:Vector3=rig.to_global(foot)
		var ground:Dictionary=game.player.trace(at+UP*.38,at-UP*.52,3)
		if not ground.is_empty() and ground.normal.y>.54:foot.y=ground.position.y+.102-rig.global_position.y
		rig.plant(label,foot,Vector3(direction*.38,.0,-1.),1.)
		rig.orient(label+"UpperArm",label+"LowerArm",Vector3(direction*.87,.16-q*.28,-.39),arms)
