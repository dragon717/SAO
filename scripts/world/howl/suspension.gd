extends RefCounted
## A free leg has three links (thigh, shin, palm) and two hinges per toe.
## Coordinates translate with the hip but never bank or pitch with the hull.
const Forces=preload("res://scripts/world/howl/deck_forces.gd")
const UP:=Vector3.UP

static func release(pin:Vector3,thigh:Vector3,shin:Vector3,palm:Vector3,count:int) -> Dictionary:
	var toes:=PackedVector4Array()
	toes.resize(count)
	return {"pin":pin,"velocity":Vector3.ZERO,"inertia":Vector3.ZERO,"load":Forces.DOWN,
		"p":PackedVector3Array([thigh,thigh+shin,thigh+shin+palm]),
		"v":PackedVector3Array([Vector3.ZERO,Vector3.ZERO,Vector3.ZERO]),
		"length":Vector3(thigh.length(),shin.length(),palm.length()),"toes":toes}

# The middle node shares corrections from both ends. After convergence
# project down the chain once to keep the painted metal links exactly rigid.
static func constrain(p:PackedVector3Array,length:Vector3):
	for iteration in 5:
		p[0]=p[0].normalized()*length.x
		for j in range(1,3):
			var link:=p[j]-p[j-1]
			var error:=link-link.normalized()*length[j]
			var share:=.5 if j==1 else .25
			p[j-1]+=error*share
			p[j]-=error*(1.-share)
	p[0]=p[0].normalized()*length.x
	p[1]=p[0]+p[0].direction_to(p[1])*length.y
	p[2]=p[1]+p[1].direction_to(p[2])*length.z

static func step(state:Dictionary,pin:Vector3,wind:Vector3,dt:float):
	if dt<=0.:return
	var velocity:Vector3=(pin-state.pin)/dt
	# Match the deck accelerometer's response to abrupt steering and to
	# terrain sampling discontinuities, but sample each moving hip separately.
	var inertia:Vector3=((velocity-state.velocity)/dt).limit_length(5.2)
	state.inertia=state.inertia.lerp(inertia,1.-exp(-7.*dt))
	state.pin=pin
	state.velocity=velocity
	var gravity:Vector3=Forces.DOWN-state.inertia+(wind-velocity).slide(UP)*.058
	var p:PackedVector3Array=state.p
	var v:PackedVector3Array=state.v
	var steps:=maxi(1,ceili(dt*90.))
	var h:=dt/steps
	var drag:=exp(-2.15*h)
	var last:Vector3=v[2]
	for n in steps:
		var knee:=p[0]
		var ankle:=p[1]
		var pad:=p[2]
		# Dissipate fast rocking of the lighter palm and shin.
		v[2]=v[2].lerp(v[1],1.-exp(-2.9*h))
		v[1]=v[1].lerp(v[0],1.-exp(-1.2*h))
		for j in 3:p[j]+=(v[j]*drag+gravity*h)*h
		constrain(p,state.length)
		v[0]=(p[0]-knee)/h
		v[1]=(p[1]-ankle)/h
		v[2]=(p[2]-pad)/h
	# Toe joints feel the acceleration of the palm, not that of the hull.
	var load:Vector3=gravity-(v[2]-last)/dt
	state.load=state.load.lerp(load.limit_length(24.),1.-exp(-17.*dt))
