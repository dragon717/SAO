extends RefCounted
## Body-local two-bone solve with contacts remembered in world space. The
## correction moves the visual hips and feet only. Never steer an XR view.
var phase:=.21
var support:=[false,false]
var anchor:=[Vector3.ZERO,Vector3.ZERO]
var stride:=0.
var direction:=Vector3.FORWARD
var prev_yaw:=0.
var clean:=true
var solved:=false
var max_error:=0.
var max_drift:=0.
var contacts:=0
var last_foot:=[Vector3.ZERO,Vector3.ZERO]
var last_speed:=0.

func clear(rig) -> void:
	if solved:
		rig.skeleton.reset_bone_pose(rig.skeleton.find_bone("Hips"))
		rig.clear_feet()
		solved=false

func release() -> void:
	clean=true
	support.fill(false)
	stride=0.
	last_speed=0.
	phase=.21

func advance(rig,dt:float,world_motion:Vector3,player=null) -> void:
	if dt<=0.:return
	var sk:Skeleton3D=rig.skeleton
	var turn:float=rig.global_rotation.y
	var spin:float=.0 if clean else clampf(angle_difference(prev_yaw,turn)/dt,-8.,8.)
	prev_yaw=turn
	clean=false
	var movement:Vector3=rig.global_basis.inverse()*world_motion
	movement.y=.0
	var v:=movement.length()
	var rate:=clampf(v+.148*absf(spin),.0,7.5)
	last_speed=lerpf(last_speed,rate,1.-exp(-18.*dt))
	stride=move_toward(stride,smoothstep(.026,.493,last_speed),dt*6.8)
	var running:=smoothstep(1.91,4.3,last_speed)
	var cadence:=.766+minf(1.83,last_speed*.243)
	var planted:=minf(lerpf(.583,.251,running),.615*cadence/maxf(.065,last_speed))
	phase=fposmod(phase+dt*cadence*stride,1.)
	if v>.027:
		direction=movement.normalized()
	var roll:=sin(TAU*(phase-.12))
	var hip_shift:=Vector3(-.013*roll*stride,
		-.007-stride*(.025+running*.029+.019*cos(TAU*2.*phase-.93)),0.)
	var forward:=minf(.309,v*.5*planted/cadence)
	var goals:Array[Vector3]=[]
	var roll_off:=[.0,.0]
	var steady:=[false,false]
	for j in 2:
		var side:float=-1. if j==0 else 1.
		var u:=fposmod(phase+.5*j,1.)
		var contact:=u<=planted
		var swing:=clampf((u-planted)/(1.-planted),.0,1.)
		var progress:=1.-2.*u/planted if contact else -cos(PI*swing)
		var raise:=.0 if contact else (.064+.171*running)*pow(sin(PI*swing),1.37)
		roll_off[j]=.0 if contact else -.35*sin(PI*swing)*cos(PI*swing)*stride
		var p:=Vector3(side*.098,.102,.009)
		var target:Vector3=p+direction*forward*progress
		target.x=side*maxf(.062,target.x*side)
		target.y+=raise
		target.z-=spin*side*.014*progress
		target=p.lerp(target,stride)
		var on_floor:bool=stride>.89 and contact
		var hit_world:Vector3=rig.to_global(target)
		if player:
			var hit:Dictionary=player.trace(hit_world+Vector3.UP*.315,hit_world-Vector3.UP*.457,3)
			if not hit.is_empty() and hit.normal.y>.48:
				hit_world.y=hit.position.y+target.y
		if on_floor:
			if not support[j] or anchor[j].distance_to(hit_world)>.185:
				anchor[j]=hit_world
				contacts+=1
			else:
				steady[j]=true
				hit_world=anchor[j]
		support[j]=on_floor
		target=rig.to_local(hit_world)
		goals.append(target)
		var lateral:=Vector2(side*.088+hip_shift.x-target.x,target.z)
		var reach:=sqrt(maxf(.19,.7827*.7827-lateral.length_squared()))
		hip_shift.y=minf(hip_shift.y,target.y+reach-.883)
	hip_shift.y=clampf(hip_shift.y,-.159,.065)
	var id:=sk.find_bone("Hips")
	var pose:=sk.get_bone_global_pose(id)
	var delta:Basis=sk.global_basis.inverse()*rig.global_basis
	pose.origin+=delta*hip_shift
	sk.set_bone_global_pose(id,pose)
	solved=true
	for j in 2:
		var side:float=-1. if j==0 else 1.
		var label:="Left" if j==0 else "Right"
		var outside:=Vector3(side*.226,.0,-1.)
		rig.plant(label,goals[j],outside,1.)
		var foot:=sk.find_bone(label+"Foot")
		var xf:=sk.get_bone_global_pose(foot)
		xf.basis=Basis(delta.y,side*-.072)*Basis(delta.x,roll_off[j])*xf.basis
		sk.set_bone_global_pose(foot,xf)
		var here:=sk.to_global(xf.origin)
		max_error=maxf(max_error,here.distance_to(rig.to_global(goals[j])))
		if steady[j]:max_drift=maxf(max_drift,here.distance_to(last_foot[j]))
		last_foot[j]=here
	# Sway the chest in opposition. Arms still receive their upper-body
	# casting and contact overrides in the same physics step.
	if stride>.001:
		var chest:=sk.find_bone("Chest")
		var c:=sk.get_bone_global_pose(chest)
		c.basis=Basis(delta.y,-.077*stride*roll)*Basis(delta.x,-.065*stride)*c.basis
		sk.set_bone_global_pose(chest,c)
