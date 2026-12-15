extends Node3D
## Original wings and articulated toes. The remodelled Blender chassis has
## an open keel and five additional joints for the face and forehead.
const Terrain=preload("res://scripts/world/landscape.gd")
const Flight=preload("res://scripts/world/howl/flight.gd")
const NEAR=preload("res://art/world/howl/cowling.res")
const FAR=preload("res://art/world/howl/horizon.res")
const WING=preload("res://art/world/howl/wing.res")
const Works=preload("res://scripts/world/howl/shipyard.gd")
var works:=Works.new()
const MAP=preload("res://art/world/howl/enamel.webp")
const HD="res://art/world/howl/enamel-8k.webp"
const CLOUD=preload("res://art/world/howl/clouds.jpg")
const UP=Vector3.UP
const X=Vector3.RIGHT
const Z=Vector3.BACK
const Talons=preload("res://scripts/world/howl/talons.gd")
const Suspension=preload("res://scripts/world/howl/suspension.gd")
var talons:=Talons.new()
var legs:=Skeleton3D.new()
var wings:=Skeleton3D.new()
var leg_mesh:MeshInstance3D
var body:MeshInstance3D
var gears:Array[MeshInstance3D]=[]
var joints:Array[Dictionary]=[]
var enamel:=ShaderMaterial.new()
var sharp:=false
var pending:=false
var dwell:=0.
var windows:Array

static func vec(a:Array) -> Vector3:return Vector3(a[0],a[1],a[2])
static func mount(x:float,y:float,z:float) -> Vector3:return Vector3(x,y,z)*1.125-UP
static func slope(p:Vector3,r:float) -> Vector3:
	return Vector3(Terrain.height_at(p.x-r,p.z)-Terrain.height_at(p.x+r,p.z),2.*r,Terrain.height_at(p.x,p.z-r)-Terrain.height_at(p.x,p.z+r)).normalized()

func bone(s:Skeleton3D,at:Vector3,basis:=Basis.IDENTITY,parent:=-1) -> int:
	var i:=s.get_bone_count()
	s.add_bone("B%d"%i)
	if parent>=0:s.set_bone_parent(i,parent)
	s.set_bone_rest(i,Transform3D(basis,at))
	return i

func mesh(s:Skeleton3D,source:Mesh) -> MeshInstance3D:
	s.reset_bone_poses()
	var m:=MeshInstance3D.new()
	m.mesh=source
	m.material_override=enamel
	s.add_child(m)
	m.skeleton=NodePath("..")
	m.skin=s.create_skin_from_rest_transforms()
	m.custom_aabb=AABB(Vector3(-11,-14,-14),Vector3(22,27,28))
	return m

func build():
	var data:Dictionary=JSON.parse_string(FileAccess.get_file_as_string("res://art/world/howl/anchors.json"))
	windows=data.windows
	enamel.shader=preload("res://shaders/howl_enamel.gdshader")
	enamel.set_shader_parameter("paint",MAP)
	enamel.set_shader_parameter("clouds",CLOUD)
	add_child(legs)
	add_child(wings)
	bone(legs,Vector3.ZERO)
	for row in data.joints:
		var a:=vec(row[0])
		var b:=vec(row[1])
		var c:=vec(row[2])
		var pole:=(b-a).slide(a.direction_to(c)).normalized()
		joints.append({"hip":a,"knee":b,"ankle":c,"pole":pole,"height":c.y-float(row[3]),"reach":a.distance_to(b)+b.distance_to(c)})
		bone(legs,a,Basis(Quaternion(UP,a.direction_to(b))))
		bone(legs,b,Basis(Quaternion(UP,b.direction_to(c))))
		bone(legs,c)
	leg_mesh=mesh(legs,talons.bind(legs,preload("res://art/world/howl/bore.res"),joints))
	bone(wings,Vector3.ZERO)
	for side:float in [-1.,1.]:
		var shoulder:=mount(-4.18,-1.37,side*3.11)
		var arm:=bone(wings,shoulder)
		bone(wings,mount(-5.38,-1.03,side*4.43)-shoulder,Basis.IDENTITY,arm)
	bone(wings,Works.FACE)
	bone(wings,Works.BROW-Works.FACE,Basis.IDENTITY,5)
	bone(wings,Works.JAW-Works.FACE,Basis.IDENTITY,5)
	for side:float in [-1.,1.]:bone(wings,Vector3(6.764,-4.547,.46+1.508*side)-Works.FACE,Basis.IDENTITY,5)
	body=mesh(wings,NEAR)
	works.install(self)
	var copper:=ShaderMaterial.new()
	copper.shader=preload("res://shaders/howl_copper.gdshader")
	for v:Vector4 in [Vector4(.1,-2.95,3.81,.72),Vector4(1.6,-3.14,-3.34,.87),Vector4(-1.02,-2.6,3.81,.43)]:
		var wheel:=MeshInstance3D.new()
		wheel.mesh=preload("res://art/world/howl/wheel.res")
		wheel.position=mount(v.x,v.y,v.z)
		wheel.scale=Vector3.ONE*v.w*1.125
		wheel.rotation.y=PI if v.z<0 else 0.
		wheel.material_override=copper
		add_child(wheel)
		gears.append(wheel)

func detail(dt:float,cam:Camera3D,allow_hd:bool,dusk:float,rain:float):
	enamel.set_shader_parameter("sunset",dusk)
	enamel.set_shader_parameter("rain",rain)
	if not cam:return
	var distance:=global_position.distance_to(cam.global_position)
	var size:=get_viewport().get_visible_rect().size
	var threshold:=48.*minf(1.,size.x/maxf(size.y,1.))
	var target:=FAR if distance>threshold+(4. if body.mesh==NEAR else -4.) else NEAR
	if works.inside:target=NEAR
	if target!=body.mesh:body.mesh=target
	works.brass.set_shader_parameter("dusk",dusk)
	dwell=dwell+dt if allow_hd and distance<17. else 0.
	if dwell>.65 and not pending and not sharp:
		pending=ResourceLoader.load_threaded_request(HD)==OK
	if pending:
		var state:=ResourceLoader.load_threaded_get_status(HD)
		if state==ResourceLoader.THREAD_LOAD_LOADED:
			enamel.set_shader_parameter("paint",ResourceLoader.load_threaded_get(HD))
			sharp=true
			pending=false
		elif state!=ResourceLoader.THREAD_LOAD_IN_PROGRESS:pending=false

func finish_loading():
	if pending:
		ResourceLoader.load_threaded_get(HD)
		pending=false

func link(i:int,a:Vector3,b:Vector3,rest:Vector3):
	var delta:=b-a
	var rot:=Quaternion(rest.normalized(),delta.normalized())*legs.get_bone_rest(i).basis.get_rotation_quaternion()
	legs.set_bone_pose_position(i,a)
	legs.set_bone_pose_rotation(i,rot.normalized())
	legs.set_bone_pose_scale(i,Vector3(1,delta.length()/rest.length(),1))

# Only supported or actively gathered feet need a knee target. A dangling
# knee and ankle come directly from the moving, fixed-length links.
func bend_leg(j:Dictionary,ankle:Vector3) -> Vector3:
	var hip:Vector3=j.hip
	var axis:=hip.direction_to(ankle)
	var bend:Vector3=j.pole.slide(axis).normalized()
	var dist:=maxf(.0001,ankle.distance_to(hip))
	var upper:Vector3=j.knee-hip
	var shin:Vector3=j.ankle-j.knee
	var excess:float=dist-j.reach
	var stretch:float=1.+.5*(excess+sqrt(excess*excess+.0676))/j.reach
	var along:=(dist*dist+(upper.length_squared()-shin.length_squared())*stretch*stretch)/(2.*dist)
	return hip+axis*along+bend*sqrt(maxf(0.,upper.length_squared()*stretch*stretch-along*along))

func solve(i:int,foot:Dictionary,f:Flight,grasp,dt:float):
	var j:=joints[i]
	var hip:Vector3=j.hip
	var upper:Vector3=j.knee-hip
	var shin:Vector3=j.ankle-j.knee
	var normal:=slope(foot.at,.2)
	var lift:=maxf(0.,f.height-foot.extension)
	var clear:=smoothstep(0.,Flight.CLEAR_HEIGHT-foot.extension,lift)
	if f.stage==Flight.Stage.DESCEND:
		# Each foot, including the first to meet the slope, arrives at rest.
		var u:=minf(1.,lift/.65)
		lift*=u*(2.-u)
	var yaw:=Quaternion(UP,foot.yaw)
	var inv:=global_basis.get_rotation_quaternion().inverse()
	var sole_frame:=Transform3D(Basis(Quaternion(UP,normal)*yaw),foot.at+normal*j.height)
	var ankle:=to_local(sole_frame.origin+UP*lift)
	var sole:=(inv*sole_frame.basis.get_rotation_quaternion()).normalized()
	var brace:=f.gather(Talons.DELAYS[i])
	var free:=clear*(1.-brace)
	var curl:=.54*brace*smoothstep(.48,3.05,lift)
	if brace>0.:
		# Draw back into a load-bearing crouch, then find the slope.
		var tucked:Vector3=hip+inv*(UP*(-.66*j.reach)-yaw*X*.46)
		ankle=ankle.lerp(tucked,clear)
		sole=sole.slerp((inv*yaw*Quaternion(Z,-.32)).normalized(),clear)
	var knee:=bend_leg(j,ankle) if free<1. else Vector3.ZERO
	# The stance solver can span a low patch of ground. Relinquish that
	# extra reach as soon as the pad unloads, before it swings under the hip.
	if lift>0. and free<1.:
		var unload:=smoothstep(0.,.65,lift)
		var lower:=(ankle-knee).lerp(knee.direction_to(ankle)*shin.length(),unload)
		knee=knee.lerp(hip+hip.direction_to(knee)*upper.length(),unload)
		ankle=knee+lower
	var air:Dictionary=foot.get("air",{})
	if free>0.:
		var pin:=to_global(hip)
		var pad:Vector3=Talons.PALMS[i]
		if air.is_empty():
			# Release from the last support pose, including the local slope.
			var thigh_start:=hip.direction_to(knee)*upper.length() if free<1. else upper
			var shin_start:=knee.direction_to(ankle)*shin.length() if free<1. else shin
			air=Suspension.release(pin,global_basis*thigh_start,global_basis*shin_start,global_basis*(sole*pad),Talons.TOE_COUNT)
			foot.air=air
		Suspension.step(air,pin,grasp.pressure,dt)
		var p:PackedVector3Array=air.p
		var axis:=Quaternion(Vector3.DOWN,p[1].direction_to(p[2]))*yaw
		var palm:=axis*Quaternion(pad.normalized(),Vector3.DOWN)
		var load:Vector3=axis.inverse()*air.load
		if dt>0.:
			for n in Talons.TOE_COUNT:
				var digit:=talons.digits[i*Talons.TOE_COUNT+n]
				air.toes[n]=digit.fall(air.toes[n],load,dt)
		if free==1.:
			knee=hip+inv*p[0]
			ankle=hip+inv*p[1]
			sole=inv*palm
		else:
			var lower:=(ankle-knee).slerp(inv*(p[1]-p[0]),free)
			knee=hip+(knee-hip).slerp(inv*p[0],free)
			ankle=knee+lower
			sole=sole.slerp((inv*palm).normalized(),free)
	elif not air.is_empty() and dt>0.:
		foot.erase("air")
	var stops:=PackedVector2Array()
	var gap:float=foot.at.y+lift-Terrain.height_at(foot.at.x,foot.at.z)
	var contact:=1.-smoothstep(.0,.27,gap)
	if grasp.uses(i):
		var natural:=Transform3D(Basis(sole),ankle)
		var pose:Transform3D=global_transform.affine_inverse()*grasp.hand(global_transform*natural)
		ankle=pose.origin
		sole=pose.basis.get_rotation_quaternion()
		var recover:float=grasp.recovery() if grasp.free_open() else 0.
		knee=bend_leg(j,ankle).lerp(knee,recover*free)
		contact*=recover
		free*=recover
		if not grasp.free_open():
			stops=grasp.stops
			curl=grasp.flex
	talons.pose(legs,i,curl,stops,sole_frame,contact,air,free)
	var index:=1+3*i
	link(index,hip,knee,upper)
	link(index+1,knee,ankle,shin)
	legs.set_bone_pose_position(index+2,ankle)
	legs.set_bone_pose_rotation(index+2,sole.normalized())

func animate(w,dt:float):
	var f:Flight=w.flight
	var t:float=w.clock
	var n:=slope(w.origin,5.).lerp(UP,f.clearance()).normalized()
	var u:float=w.phase*TAU
	var y:float=9.88+f.heave()+sin(u*2.)*.075*w.speed-w.lift+.036*sin(t*1.8)
	position=w.origin+UP*(y+f.height-8.)+n*8.
	basis=Basis(Quaternion(UP,n))*Basis.from_euler(Vector3(f.bank+.014*sin(u)*w.speed,w.yaw,f.pitch+.012*cos(u*2.)*w.speed),EULER_ORDER_YXZ)
	for i in gears.size():gears[i].rotation.z=(1.6 if i==2 else -.65)*(t+w.phase*1.7)
	var q:=f.beat+.23*(1.-cos(f.beat))
	for i in 2:
		var side:=2.*i-1.
		var stroke:=(.34+.26*f.power)*cos(q)+side*f.bank*.34
		wings.set_bone_pose_scale(i*2+1,Vector3(1,1,1.+f.spread*1.16))
		wings.set_bone_pose_rotation(i*2+1,Quaternion(X,-side*f.spread*(stroke-.08)))
		wings.set_bone_pose_rotation(i*2+2,Quaternion(X,-side*f.spread*(.21*sin(q-.16)-.06)))
	works.expression(w)
	if not w.grasp.lift.visible:works.align(self,Vector3(w.origin.x,position.y,w.origin.z),Basis(UP,w.yaw))
	for i in 4:solve(i,w.feet[i],f,w.grasp,dt)
