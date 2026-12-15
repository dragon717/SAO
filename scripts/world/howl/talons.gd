extends RefCounted
## Additional articulation of the original Tripo sole vertices. No triangles,
## positions, texture coordinates or normals are generated here.
const Terrain=preload("res://scripts/world/landscape.gd")
const TOE_COUNT:=6
const PALMS:=[Vector3(-.03,-.686,-.20),Vector3(-.04,-.686,.17),Vector3(.10,-.754,-.12),Vector3(.135,-.641,.045)]
# Angles and reach measured at the six disjoint sections of each claw.
# Each row runs around the pad. The first two feet are aft.
const BEARINGS:=[[-177,-128,-72,10,65,109],[-112,-63,-8,60,130,169],[-175,-96,-46,24,84,128],[-140,-81,-11,43,130,171]]
const LENGTHS:=[[1.30,1.12,1.41,1.41,1.36,1.33],[1.25,1.31,1.39,1.36,1.30,1.31],[1.18,1.24,1.40,1.36,1.28,1.23],[1.22,1.16,1.38,1.44,1.28,1.33]]
const CROSS:=[-5.,3.,17.,-13.]
const DELAYS:=[.25,.37,.12,0.]

class Digit:
	var base:int
	var direction:Vector3
	var axis:Vector3
	var sign_side:float
	var knuckle:Vector3
	var hinge:Vector3
	var radius:Vector2
	var rest_angle:Vector2
	var palm_axis:Quaternion
	var splay:Quaternion
	var points:=PackedVector3Array()
	var weights:=PackedVector2Array()
	var max_bend:Dictionary={}
	var sole_points:=PackedVector3Array()
	var slope_correction:=0.

	func profile():
		# Retain the lowest edge of each plate and tip. UV splits can produce
		# many identical points, so keep a small support set at each joint.
		var cells:={}
		for n in points.size():
			if weights[n].y<.999:continue
			var v:=points[n]
			var key:=Vector2i(roundi(v.x*7.),roundi(v.z*7.))
			if not cells.has(key) or v.y<cells[key].y:cells[key]=v
		for v:Vector3 in cells.values():sole_points.append(v)
		# The tip is already sloped in the rest mesh. Measure its lever
		# before solving the two hinges so a loose digit need not curl shut.
		var blade:=Vector2.ZERO
		for v in sole_points:
			var span:=v-hinge
			if direction.dot(span)>blade.x:blade=Vector2(direction.dot(span),-span.y)
		var root:=Vector2(direction.dot(hinge-knuckle),knuckle.y-hinge.y)
		radius=Vector2(root.length(),maxf(.05,blade.length()))
		rest_angle=Vector2(root.angle(),blade.angle())

	func fall(state:Vector4,load:Vector3,dt:float) -> Vector4:
		# Project gravity into each digit's plane. Integrate absolute angles
		# and convert the distal one back to its parent's frame at the hinge.
		var g:=Vector2(load.dot(direction),-load.y)
		var a:=state.x+rest_angle.x
		var b:=state.y+rest_angle.y
		var torque:=Vector2(g.y*cos(a)-g.x*sin(a),g.y*cos(b)-g.x*sin(b))
		var rate:=(Vector2(state.z,state.w)+torque/radius*dt)*exp(-6.2*dt)
		var root:=clampf(state.x+rate.x*dt,0.,PI*.5)
		var tip:=clampf(state.y+rate.y*dt,root-.64,root+1.2)
		return Vector4(root,tip,rate.x,rate.y)

	func fit(ankle:Vector3,rotation:Basis):
		var angle:=.24
		for p in sole_points:
			var v:=ankle+rotation*p
			var diff:=v.y-Terrain.height_at(v.x,v.z)
			var lever:=maxf(.26,direction.dot(p-knuckle))
			angle=minf(angle,diff/lever)
		# A plate can only rock around its own knuckle, never stretch.
		slope_correction=clampf(angle,-.23,.19)

	func _init(s:Skeleton3D,foot:int,index:int,normal:Vector3):
		var a:=deg_to_rad(BEARINGS[foot][index])
		var pad:Vector3=PALMS[foot]
		palm_axis=Quaternion(Vector3.DOWN,pad.normalized())
		direction=Vector3(cos(a),0,sin(a))
		axis=direction.cross(Vector3.DOWN)
		sign_side=signf(normal.dot(direction))
		splay=Quaternion.IDENTITY.slerp(Quaternion(direction,normal*sign_side),.41)
		var length:float=LENGTHS[foot][index]
		knuckle=Vector3(pad.x,pad.y*.62,pad.z)+direction*.374
		hinge=Vector3(pad.x,pad.y*.69,pad.z)+direction*(length*.62)
		base=s.get_bone_count()
		for end in 2:
			s.add_bone("Claw_%d_%d_%d"%[foot,index,end])
			s.set_bone_parent(base+end,foot*3+3 if end==0 else base)
			s.set_bone_rest(base+end,Transform3D(Basis.IDENTITY,knuckle if end==0 else hinge-knuckle))

	func bend(u:float) -> Quaternion:
		return Quaternion.IDENTITY.slerp(splay,smoothstep(0.,.50,u))*Quaternion(axis,1.43*u)

	func tip(u:float) -> Quaternion:
		return Quaternion(axis,1.37*smoothstep(.16,1.,u))

	# Test the same blended surface the GPU renders against a cylinder in the
	# ankle frame. The closest vertex stops each digit independently.
	func gap(u:float,normal:Vector3,center:Vector3,radius:float,distal:float=-1.) -> float:
		var root:=Basis(bend(u))
		var last:=root*Basis(tip(u if distal<0. else distal))
		var center1:=knuckle-root*knuckle
		var center2:=center1+root*hinge-last*hinge
		var best:=INF
		for n in points.size():
			var p:=points[n]
			var w:=weights[n]
			var q:=p+(root*p+center1-p)*w.x+(last*p+center2-p)*w.y-center
			var cross_section:=normal.dot(q)
			best=minf(best,cross_section*cross_section+q.y*q.y)
		return sqrt(best)-radius

	func stop(normal:Vector3,center:Vector3,radius:float) -> Vector2:
		if max_bend.has(radius):return max_bend[radius]
		var low:=0.
		var high:=1.
		for n in range(1,17):
			var angle:=n/16.
			if gap(angle,normal,center,radius)<.002:
				high=angle
				break
			low=angle
		for n in 9:
			var mid:=(low+high)*.5
			if gap(mid,normal,center,radius)>.002:low=mid
			else:high=mid
		# A proximal contact must not freeze a free tip. It closes around the
		# handle until it too meets the surface, including on a thick rail.
		var root_stop:=low
		high=1.
		for n in range(1,13):
			var a:=lerpf(root_stop,1.,n/12.)
			if gap(root_stop,normal,center,radius,a)<.001:
				high=a
				break
			low=a
		for n in 8:
			var mid:=(low+high)*.5
			if gap(root_stop,normal,center,radius,mid)>.001:low=mid
			else:high=mid
		var result:=Vector2(root_stop,low)
		max_bend[radius]=result
		return result

var digits:Array[Digit]=[]
var normals:Array[Vector3]=[]
var closure:=[0.,0.,0.,0.]
var last_pad:=[Transform3D.IDENTITY,Transform3D.IDENTITY,Transform3D.IDENTITY,Transform3D.IDENTITY]
var contact_blend:=[-1.,-1.,-1.,-1.]
var holding:=[false,false,false,false]
var hanging:=[false,false,false,false]

func bind(s:Skeleton3D,raw:ArrayMesh,legs:Array[Dictionary]) -> ArrayMesh:
	for i in 4:
		var a:=deg_to_rad(CROSS[i])
		normals.append(Vector3(cos(a),0.,sin(a)))
		for j in TOE_COUNT:digits.append(Digit.new(s,i,j,normals[i]))
	var arr:=raw.surface_get_arrays(0)
	var positions:PackedVector3Array=arr[Mesh.ARRAY_VERTEX]
	var ids:PackedInt32Array=arr[Mesh.ARRAY_BONES]
	var weights:PackedFloat32Array=arr[Mesh.ARRAY_WEIGHTS]
	for k in positions.size():
		var v:=k*4
		# Only split fully foot-bound vertices, never the original shin blend.
		if weights[v+3]<.99999:continue
		var i:=int(ids[v+3]/3)-1
		var p:Vector3=positions[k]-legs[i].ankle
		var radial:Vector3=p-PALMS[i]
		radial.y=0.
		if radial.length_squared()<.09:continue
		var best:Digit
		var projection:=0.
		for j in range(i*TOE_COUNT,(i+1)*TOE_COUNT):
			var d:=digits[j].direction.dot(radial)
			if d>projection:
				best=digits[j]
				projection=d
		var start:=smoothstep(.33,.56,projection)
		if start<=0.:continue
		var end:=smoothstep(-.10,.10,best.direction.dot(p-best.hinge))
		ids[v]=3+3*i
		ids[v+1]=best.base
		ids[v+2]=best.base+1
		ids[v+3]=0
		weights[v]=1.-start
		weights[v+1]=start*(1.-end)
		weights[v+2]=start*end
		weights[v+3]=0.
		best.points.append(p)
		best.weights.append(Vector2(weights[v+1],weights[v+2]))
	arr[Mesh.ARRAY_BONES]=ids
	arr[Mesh.ARRAY_WEIGHTS]=weights
	var articulated:=ArrayMesh.new()
	articulated.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arr)
	for d in digits:d.profile()
	return articulated

func center(i:int,radius:float) -> Vector3:
	return PALMS[i]+Vector3.DOWN*(radius+.012)

func limits(i:int,radius:float) -> PackedVector2Array:
	var result:=PackedVector2Array()
	for j in range(i*TOE_COUNT,(i+1)*TOE_COUNT):
		result.append(digits[j].stop(normals[i],center(i,radius),radius))
	return result

func pose(s:Skeleton3D,i:int,amount:float,grip:PackedVector2Array,pad:Transform3D,contact:float,air:Dictionary,free:float):
	amount=clampf(amount,0.,1.)
	var changed:bool=contact>0. and not last_pad[i].is_equal_approx(pad)
	if free==0. and not hanging[i] and closure[i]==0. and amount==0. and not holding[i] and not changed and contact==contact_blend[i]:return
	hanging[i]=free>0.
	if changed:last_pad[i]=pad
	contact_blend[i]=contact
	closure[i]=amount
	holding[i]=not grip.is_empty()
	for j in TOE_COUNT:
		var d:=digits[i*TOE_COUNT+j]
		if grip.is_empty():
			if changed:d.fit(pad.origin,pad.basis)
			var root:=Quaternion(d.axis,smoothstep(0.,1.,amount)*.98+d.slope_correction*contact)
			var tip:=smoothstep(.18,1.,amount)*.98
			if free>0.:
				var q:Vector4=air.toes[j]
				root=root.slerp(d.palm_axis*Quaternion(d.axis,q.x),free)
				tip=lerpf(tip,q.y-q.x,free)
			s.set_bone_pose_rotation(d.base,root)
			s.set_bone_pose_rotation(d.base+1,Quaternion(d.axis,tip))
		else:
			s.set_bone_pose_rotation(d.base,d.bend(minf(amount,grip[j].x)))
			s.set_bone_pose_rotation(d.base+1,d.tip(minf(amount,grip[j].y)))

func socket(i:int,radius:float) -> Transform3D:
	var n:=normals[i]
	return Transform3D(Basis(n,Vector3.UP,n.cross(Vector3.UP)),center(i,radius))

# Only contacts below the equator on opposing sides can take load. An open
# palm resting on top, even at exactly zero gap, cannot tow or moor anything.
func counterhold(i:int,radius:float,stops:PackedVector2Array,amount:float) -> bool:
	var sides:=0
	var middle:=center(i,radius)
	for j in TOE_COUNT:
		var d:=digits[i*TOE_COUNT+j]
		var q:=minf(amount,stops[j].x)
		var root:=Transform3D(Basis(d.bend(q)),d.knuckle)
		var tip_pose:=root*Transform3D(Basis(d.tip(minf(amount,stops[j].y))),d.hinge-d.knuckle)
		for k in d.points.size():
			var p:=d.points[k]
			var w:=d.weights[k]
			var v:=p+(root*(p-d.knuckle)-p)*w.x+(tip_pose*(p-d.hinge)-p)*w.y-middle
			var x:=v.dot(normals[i])
			if v.y<-.018 and absf(Vector2(x,v.y).length()-radius)<.018:
				sides|=1 if x>0. else 2
				break
	return sides==3
