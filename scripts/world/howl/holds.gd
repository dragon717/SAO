extends Node3D
## The same measured cylinder is the visible gripping surface, the physical
## collider and the reference frame for the talons. A free fork moves with the
## foot. The two attached rails are fixed in the landscape.
const Terrain=preload("res://scripts/world/landscape.gd")
const Art=preload("res://scripts/world/art.gd")
const UP=Vector3.UP
const AXIS=Vector3.BACK
const INITIAL=-.42
const BRANCH=0
const PIPE=1
const BOUGH=2
const RAIL=3
const TITLES=["分叉木","散放钢管","树枝停靠","栈架停靠"]
var oak:=ShaderMaterial.new()
var knot:=Art.material(Color("#432c27"))
var sap:=ShaderMaterial.new()
var foliage:=[Art.material(Color("#a3be30")),Art.material(Color("#769f2e")),Art.material(Color("#3f8539")),Art.material(Color("#599e50"))]
var iron:=ShaderMaterial.new()
var rim:=Art.material(Color("#bcc8c8"),.67)
var brass:=ShaderMaterial.new()
var inside:=Art.material(Color("#17202c"),.17)
var targets:Array[CollisionObject3D]=[]
var berths:Array[Transform3D]=[]
var loose:= [false,false]
var stored_velocity:=[Vector3.ZERO,Vector3.ZERO]
var stored_spin:=[Vector3.ZERO,Vector3.ZERO]
var paused:=false

func at(i:int) -> Transform3D:return targets[i].global_transform
func radius(i:int) -> float:return (targets[i].get_child(0) as CollisionShape3D).shape.radius
func fixed(i:int) -> bool:return targets[i] is StaticBody3D
func mass_of(i:int) -> float:return INF if fixed(i) else (targets[i] as RigidBody3D).mass

func _solid(parent:Node3D,a:Vector3,b:Vector3,r:float):
	var shape:=CollisionShape3D.new()
	var cylinder:=CylinderShape3D.new()
	cylinder.radius=r
	cylinder.height=a.distance_to(b)
	shape.shape=cylinder
	shape.position=(a+b)*.5
	shape.quaternion=Quaternion(UP,a.direction_to(b))
	parent.add_child(shape)

func _wood(parent:Node3D,a:Vector3,b:Vector3,r:float,tip:float):
	Art.rod(parent,a,b,r,tip,oak,22)
	var dir:=a.direction_to(b)
	Art.rod(parent,b,b+dir*.012,tip*.84,tip*.84,sap,17)

func _curve(host:Node3D,points:Array,radii:Array,solid:bool):
	for j in range(1,points.size()):
		var start:Vector3=points[j-1]
		var end:Vector3=points[j]
		var radius:float=radii[j]
		Art.rod(host,start,end,radii[j-1],radius,oak,16)
		if solid:_solid(host,start,end,radius*.9)
		if j+1<points.size():
			var bulb:=SphereMesh.new()
			bulb.radius=radius*1.015
			bulb.height=radius*2.
			bulb.radial_segments=14
			bulb.rings=8
			Art.model(host,bulb,end,oak)

func _sprig(host:Node3D,root:Vector3,tip:Vector3,seed_value:float):
	Art.rod(host,root,tip,.035,.009,oak,9)
	for j in 10:
		var a:=j*2.4+seed_value
		var dir:=Vector3(cos(a),.33+.25*cos(2.*a),sin(a)).normalized()
		var q:=root.lerp(tip,.28+j*.075)
		var m:=Art.gem(host,q+dir*.138,Vector3(.171,.035,.085),foliage[j%4],6)
		m.basis=Basis(Quaternion(Vector3.RIGHT,dir)).scaled_local(Vector3(.161,.035,.094))

func _fork(host:Node3D,r:float,rooted:bool):
	var end:=2.22 if rooted else 2.08
	_wood(host,-AXIS*end,AXIS*end,r,r)
	if not rooted:Art.rod(host,-AXIS*(end+.01),-AXIS*(end+.02),r*.83,r*.83,sap,18)
	for side:float in [-1.,1.]:
		var p:=Vector3(.0,.015,side*1.48)
		var top:=1.08 if side<0. else .62
		var q:=p+Vector3(.38*side,top,side*.97)
		var elbow:=p+Vector3(.19*side,top*.32,side*.57)
		_curve(host,[p,elbow,q],[.154,.105,.056],true)
		_sprig(host,elbow,q+Vector3(-.38,.29,-.14*side),side)
		_sprig(host,q,q+Vector3(.48,.41,.34*side),side*2.)
		_sprig(host,q,q+Vector3(-.32,.25,.58*side),side*5.)
		if side>0.:
			var tip:=q+Vector3(-.23,.24,.87)
			_curve(host,[q,tip],[.065,.032],false)
			_sprig(host,tip,tip+Vector3(.38,.21,.32),.6)
			_sprig(host,tip,tip+Vector3(-.41,-.08,.38),1.5)

func _pipe(host:Node3D,r:float):
	var barrel:=Art.rod(host,-AXIS*2.18,AXIS*2.18,r,r,iron,36)
	barrel.mesh.cap_top=false
	barrel.mesh.cap_bottom=false
	var bore:=Art.rod(host,-AXIS*2.18,AXIS*2.18,r-.044,r-.044,inside,36)
	bore.mesh.flip_faces=true
	bore.mesh.cap_top=false
	bore.mesh.cap_bottom=false
	for side:float in [-1.,1.]:
		for z:float in [1.32,1.40,1.98,2.18]:
			var ring:=TorusMesh.new()
			ring.inner_radius=r-.049 if z>2.1 else r-.015
			ring.outer_radius=r+.028
			ring.ring_segments=36
			ring.rings=10
			Art.model(host,ring,AXIS*z*side,brass if z<1.5 else rim).rotation.x=PI*.5

func _bracket(t:Transform3D,r:float,raised:bool):
	var fixed_body:=StaticBody3D.new()
	fixed_body.collision_layer=2
	add_child(fixed_body)
	fixed_body.transform=t
	for side:float in [-1.,1.]:
		var p:=Vector3(0.,-r,side*1.73)
		var world:=t*p
		var h:=maxf(.12,world.y-Terrain.height_at(world.x,world.z)+.12)
		var size:=Vector3(.31 if raised else .53,h,.26)
		var mat:=iron if raised else oak
		Art.box(fixed_body,p-UP*h*.5,size,mat)
		var shape:=CollisionShape3D.new()
		shape.shape=BoxShape3D.new()
		shape.shape.size=size
		shape.position=p-UP*h*.5
		fixed_body.add_child(shape)
		Art.box(fixed_body,p+UP*(.10-h),Vector3(.81,.31,.61),knot)
		Art.box(fixed_body,p-UP*.064,Vector3(r*2.+.31,.137,.31),brass if raised else knot)
		for s:float in [-1.,1.]:
			Art.box(fixed_body,p+Vector3(s*(r+.033),r*.34,0),Vector3(.065,r*.8,.29),brass)
			if raised:
				Art.rod(fixed_body,p-UP*.53,p+Vector3(.71*s,-h+.22,0.),.064,.098,iron,12)
		if raised:
			Art.rod(fixed_body,p+Vector3(0,r,-side*.12),p+Vector3(0,r,side*.12),r+.061,r+.061,brass,28)
			Art.rod(fixed_body,p-UP*1.55,Vector3(0,-r,-side*.33),.089,.089,iron,12)

func build():
	oak.shader=preload("res://shaders/howl_timber.gdshader")
	sap.shader=oak.shader
	sap.set_shader_parameter("cut",true)
	iron.shader=preload("res://shaders/howl_mooring.gdshader")
	brass.shader=iron.shader
	brass.set_shader_parameter("gold",true)
	# Heavy crossbar at the south meadow and a live branch from the real elm.
	# Socket Z is the axis of each handle. End supports leave the centre free.
	var axis:=Basis(UP,INITIAL+PI*.5)
	var locations:=[Vector3(-2.38,0,8.02),Vector3(-12.92,0,16.97),Vector3(-10.28,4.24,3.42),Vector3(-12.,5.68,20.6)]
	for i in 4:
		var p:Vector3=locations[i]
		axis=Basis(UP,1.40 if i==BRANCH else INITIAL+PI*.5)
		var r:float=[.21,.315,.255,.32][i]
		var body:CollisionObject3D
		if i<2:
			body=RigidBody3D.new()
			body.mass=48. if i==BRANCH else 128.
			body.freeze=true
			body.continuous_cd=true
			body.collision_mask=3
			body.physics_material_override=PhysicsMaterial.new()
			body.physics_material_override.friction=.85
			body.physics_material_override.bounce=.065
			p.y=Terrain.height_at(p.x,p.z)+1.13
			for sign_z:float in [-1.,1.]:
				var edge:=p+axis.z*1.74*sign_z
				p.y=maxf(p.y,Terrain.height_at(edge.x,edge.z)+r+.53)
		else:body=StaticBody3D.new()
		body.name=["Fork","Conduit","ElmBough","MooringRail"][i]
		body.collision_layer=2
		add_child(body)
		body.transform=Transform3D(axis,p)
		_solid(body,-AXIS*2.08,AXIS*2.08,r)
		if i==BRANCH or i==BOUGH:_fork(body,r,i==BOUGH)
		else:_pipe(body,r)
		if i==BOUGH:
			var tree:=body.to_local(Vector3(-14.,2.42,5.))
			var elbow:=tree.lerp(Vector3(0,0,-2.18),.62)+UP*.27
			_curve(body,[tree,elbow,Vector3(.0,-.12,-2.31),Vector3(0,0,-1.62)],[.525,.392,.315,r],true)
			_sprig(body,elbow,elbow+Vector3(-.2,.69,.24),.31)
		else:_bracket(body.transform,r,i==RAIL)
		targets.append(body)
		berths.append(body.transform)

func take(i:int):
	var load:=targets[i] as RigidBody3D
	loose[i]=false
	load.freeze=true
	load.collision_layer=0

func drop(i:int,velocity:Vector3,spin:Vector3,put_back:bool):
	var load:=targets[i] as RigidBody3D
	load.collision_layer=2
	loose[i]=not put_back
	if put_back:
		load.transform=berths[i]
		load.freeze=true
	else:
		load.freeze=false
		load.linear_velocity=velocity
		load.angular_velocity=spin
		load.sleeping=false

func stop(stopped:bool):
	if paused==stopped:return
	paused=stopped
	for i in 2:
		if not loose[i]:continue
		var b:=targets[i] as RigidBody3D
		if stopped:
			stored_velocity[i]=b.linear_velocity
			stored_spin[i]=b.angular_velocity
		b.freeze=stopped
		if not stopped:
			b.linear_velocity=stored_velocity[i]
			b.angular_velocity=stored_spin[i]

func capture() -> Array:
	var result:=[]
	for i in 2:
		var b:=targets[i] as RigidBody3D
		result.append([b.transform,loose[i],b.collision_layer,stored_velocity[i] if paused else b.linear_velocity,stored_spin[i] if paused else b.angular_velocity])
	return result

func restore(data:Array):
	for i in 2:
		var b:=targets[i] as RigidBody3D
		var src:Array=data[i]
		b.freeze=true
		b.transform=src[0]
		loose[i]=src[1]
		b.collision_layer=src[2]
		stored_velocity[i]=src[3]
		stored_spin[i]=src[4]
		if loose[i] and not paused:
			b.freeze=false
			b.linear_velocity=src[3]
			b.angular_velocity=src[4]
