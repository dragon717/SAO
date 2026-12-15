extends RefCounted
## The root rides the bevelled walk surface. Visual feet land on the actual
## 18 oak treads. Contacts are stored in the deck frame, never in world axes.
const UP:=Vector3.UP
const COUNT:=18
const RUN:=4.88
const RISER:=3.45/COUNT
const TREAD:=RUN/COUNT
const FOOT_Z:=2.64
const ANKLE:=.101
# Signed sole extents in the character mesh; the wooden nose projects
# 14 mm plus half the plank's additional 42 mm depth (structure.py).
const TOE:=.205
const HEEL:=.071
const HALF_WIDTH:=.062
const NOSE:=.035
const MARGIN:=.009
const LABELS:=["Left","Right"]
var phase:=.0
var last:=Vector3.INF
var fixed:=[false,false]
var feet:=[Vector3.ZERO,Vector3.ZERO]
var from:=[Vector3.ZERO,Vector3.ZERO]
var destination:=[Vector3.ZERO,Vector3.ZERO]
var real:=[Vector3.ZERO,Vector3.ZERO]
var planted_frame:=[Basis.IDENTITY,Basis.IDENTITY]
var departure:=[Basis.IDENTITY,Basis.IDENTITY]
var active:=false
var grounded:=0
var max_error:=0.
var slide:=0.
var peak_vertical:=0.
var visited:Dictionary={}
var direction:=-1.
var uphill:=TOE
var going:=false

static func stair(p:Vector3) -> bool:
	return p.x>3.189 and p.x<5.051 and p.z> -2.476 and p.z<2.869 and absf(p.y-height(p.z))<.329
static func level(z:float) -> int:
	return clampi(ceili((FOOT_Z-z)/TREAD),0,COUNT)
static func height(z:float) -> float:
	return clampf((FOOT_Z-z)*3.45/RUN,0.,3.45)
static func step_at(z:float) -> float:
	return level(z)*RISER

func release(rig):
	if active:
		rig.gait.clear(rig)
		rig.gait.release()
	fixed.fill(false)
	last=Vector3.INF
	active=false
	phase=0.
	going=false

func place(q:Vector3,side:Vector3,target:=-1) -> Vector3:
	var at:=q+side
	at.x=clampf(at.x,3.454,4.784)
	# Position the entire boot, including its toe when facing up and
	# its heel when backing down. The low end can overhang the tread.
	var inset:=NOSE+maxf(.09,uphill+MARGIN)
	var step:=level(at.z-inset+TREAD*.5) if target<0 else target
	var support:=FOOT_Z-step*TREAD+inset
	if step==0:at.z=maxf(at.z,support)
	elif step==COUNT:at.z=minf(at.z,support)
	else:at.z=support
	at.y=RISER*step+ANKLE
	return at

func walk(rig,deck:Transform3D,root:Vector3,dt:float):
	if not stair(root):
		release(rig)
		return
	var sk:Skeleton3D=rig.skeleton
	var base:Transform3D=deck.affine_inverse()*rig.global_transform
	var facing:=Basis(UP,atan2(base.basis.z.x,base.basis.z.z))
	uphill=TOE*maxf(0.,base.basis.z.z)+HEEL*maxf(0.,-base.basis.z.z)+HALF_WIDTH*absf(base.basis.x.z)
	var delta:=Vector3.ZERO if last==Vector3.INF else root-last
	if delta.length()>.236:
		release(rig)
		delta=Vector3.ZERO
	var speed:=absf(delta.z)/maxf(dt,.002)
	if absf(delta.z)>.0018:direction=signf(delta.z)
	var moving:=speed>.093
	if not active or not going and moving:
		for j in 2:
			var at:=place(root,base.basis.x*(.099*(2.*j-1.)))
			feet[j]=at
			real[j]=at
			destination[j]=at
			from[j]=at
			fixed[j]=true
			planted_frame[j]=facing
			departure[j]=facing
		phase=0.
	if moving:phase=fposmod(phase+absf(delta.z)/(2.*TREAD),1.)
	last=root
	active=true
	going=moving
	var steady:=[false,false]
	var sweep:=[.0,.0]
	for j in 2:
		var side:Vector3=base.basis.x*(.104*(2.*j-1.))
		var t:=fposmod(phase+j*.5,1.)
		var stance:=t<.5 or not moving
		if stance:
			if not moving:
				feet[j]=place(root,side)
				planted_frame[j]=facing
			elif not fixed[j] or absf(root.z-feet[j].z)>.446:
				feet[j]=destination[j] if absf(root.z-destination[j].z)<.365 else place(root,side)
				planted_frame[j]=facing
			else:steady[j]=true
			fixed[j]=true
		else:
			if fixed[j]:
				from[j]=feet[j]
				departure[j]=planted_frame[j]
				# Count from the other foot. Rounding the forward velocity
				# separately on every frame can skip a tread at toe-off.
				var other:=roundi((destination[1-j].y-ANKLE)/RISER)
				var next:=clampi(other-int(direction),0,COUNT)
				destination[j]=place(root+Vector3.BACK*(direction*TREAD),side,next)
				fixed[j]=false
			var u:=(t-.5)*2.
			planted_frame[j]=departure[j].slerp(facing,smoothstep(.21,.804,u))
			var a:Vector3=from[j]
			var b:Vector3=destination[j]
			# Clear the high riser before swinging forward. Descending,
			# delay the drop until the heel is beyond the old step.
			var ascending:=b.y>a.y
			var progress:=smoothstep(.216,.925,u) if ascending else smoothstep(.076,.721,u)
			var q:=a.lerp(b,progress)
			var high:=maxf(a.y,b.y)+.086
			q.y=lerpf(a.y,high,smoothstep(.0,.338 if ascending else .441,u))
			q.y=lerpf(q.y,b.y,smoothstep(.56 if ascending else .673,1.,u))
			q.y=maxf(q.y,step_at(q.z-NOSE-uphill)+ANKLE+.008*sin(PI*u))
			feet[j]=q
			sweep[j]=sin(PI*u)*.116
	# Plant each foot against the actual deck pose. Limit pelvis height
	# using both reachable leg lengths before solving either knee.
	var hip:=sk.find_bone("Hips")
	var original:=sk.get_bone_global_pose(hip)
	var lower_body:Vector3=rig.to_local(sk.to_global(original.origin))
	var dy:=.012
	for j in 2:
		var point:Vector3=rig.to_local(deck*feet[j])
		var lateral:=Vector2(point.x-(.087*(2.*j-1.)),point.z).length_squared()
		dy=minf(dy,point.y+sqrt(maxf(.145,.778*.778-lateral))-lower_body.y-.006)
	var hip_drop:=clampf(dy,-.357,.067)
	original.origin+=sk.global_basis.inverse()*UP*hip_drop
	rig.place_joint(hip,original.origin)
	rig.gait.solved=true
	for j in 2:
		var target:Vector3=rig.to_local(deck*feet[j])
		rig.plant(LABELS[j],target,Vector3((2.*j-1.)*.19,.0,-1.),1.)
		var foot:=sk.find_bone(LABELS[j]+"Foot")
		var tf:=sk.get_bone_global_pose(foot)
		# The animated toe and ankle share one rigid sole on every tread.
		# Pivot at the ankle, never scale a bone or warp the boot mesh.
		var boot:Basis=deck.basis*planted_frame[j]*Basis(Vector3.RIGHT,sweep[j])*Basis(UP,PI)
		tf.basis=sk.global_basis.inverse()*boot*sk.get_bone_global_rest(foot).basis
		rig.turn_joint(foot,tf.basis)
		sk.reset_bone_pose(sk.find_bone(LABELS[j]+"Toes"))
		var actual:=deck.affine_inverse()*sk.to_global(tf.origin)
		if fixed[j]:
			var n:=level(feet[j].z)
			grounded+=1
			visited[n]=true
			max_error=maxf(max_error,actual.distance_to(feet[j]))
			peak_vertical=maxf(peak_vertical,absf(actual.y-ANKLE-step_at(actual.z)))
			if steady[j]:slide=maxf(slide,actual.distance_to(real[j]))
		real[j]=actual

