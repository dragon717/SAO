extends RefCounted
## Accelerometer in the suspended room. The same apparent weight drives a
## drop of tea, a tub of water, loose paper, fabric and sewing thread.
const DOWN:=Vector3(0,-9.81,0)
var warm:=0
var velocity:=Vector3.ZERO
var last:=Transform3D.IDENTITY
var spin:=Vector3.ZERO
var angular:=Vector3.ZERO
var inertia:=Vector3.ZERO
var wind:=Vector3.ZERO
var gravity:=DOWN

func reset():
	warm=0
	velocity=Vector3.ZERO
	angular=Vector3.ZERO
	spin=Vector3.ZERO
	inertia=Vector3.ZERO
	wind=Vector3.ZERO
	gravity=DOWN

func sample(game,deck:Node3D,dt:float):
	var pose:=deck.global_transform
	if dt<.000001 or dt>.122 or pose.origin.distance_to(last.origin)>2.1:
		reset()
	if warm<1:
		last=pose
		warm=1
		return
	var next:Vector3=(pose.origin-last.origin)/dt
	var delta:Basis=last.basis.inverse()*pose.basis
	var rate:=Vector3.UP*(atan2(delta.z.x,delta.z.z)/dt)
	if warm>1:
		var g:=pose.basis.inverse()*((next-velocity)/dt)
		var w:float=1.-exp(-7.*dt)
		inertia=inertia.lerp(g.limit_length(5.2),w)
		angular=angular.lerp(((rate-spin)/dt).limit_length(.854),w)
	gravity=DOWN-inertia
	wind=pose.basis.inverse()*(Vector3(.628,0.,.193)+game.keep.grasp.pressure-next)
	velocity=next
	spin=rate
	last=pose
	warm=2

func at(p:Vector3,v:=Vector3.ZERO) -> Vector3:
	var arm:=p-Vector3(0.,0.,2.95)
	return gravity-(angular.cross(arm)+spin.cross(spin.cross(arm))+2.*spin.cross(v)).limit_length(3.4)

