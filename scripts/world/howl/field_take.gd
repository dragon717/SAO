extends Node3D
## The same shot can be taken during play. Wind and focus use simulation time.
const Land=preload("res://scripts/world/landscape.gd")
const UP=Vector3.UP
var material:=ShaderMaterial.new()
var count:=0
var active:=false
var elapsed:=0.
var old_fov:=40.
var old_attributes:CameraAttributes
var optics:=CameraAttributesPractical.new()
var ring:=Vector3(-5.16,0.,5.47)
var heading:=0.
var rng:=RandomNumberGenerator.new()

func triangle(st:SurfaceTool,a:Vector3,b:Vector3,c:Vector3,amount:float):
	var n:=(b-a).cross(c-a).normalized()
	if n.y<0.:n=-n
	for v in [a,b,c]:
		st.set_uv(Vector2(amount,0))
		st.set_normal(n)
		st.add_vertex(v)

func flower(petals:int) -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_color(Color.WHITE)
	var top:=Vector3(.044,.58,.021)
	for i in 4:
		var base:=Vector3(.00275,0.,0.).rotated(UP,i*PI*.5)
		var end:=base.rotated(UP,PI*.5)
		triangle(st,base,end,top+base,0.)
		triangle(st,end,top+end,top+base,0.)
		var p:=top*(.24+.115*i)
		var u:=base.normalized()
		var v:=UP.cross(u)
		triangle(st,p,p+u*.095+v*.023+UP*.05,p+u*.17+UP*.08,0.)
		triangle(st,p,p+u*.17+UP*.08,p+u*.087-v*.019+UP*.04,0.)
	for i in petals:
		var u:=Vector3.RIGHT.rotated(UP,TAU*i/petals)
		var v:=UP.cross(u)
		var r:=.068+.009*sin(float(i)*15.74)
		var side:=v*(.227/float(petals))
		var base:=top+u*.006
		var lip:=.012+.008*cos(float(i)*3.43)+.021*u.z
		var a:=top+u*r*.63+side+UP*(lip*.64+.007)
		var b:=top+u*r*.63-side+UP*(lip*.64+.007)
		var mid:=top+u*r*.64+UP*lip*.41
		var tip:=top+u*r+UP*lip
		var left:=tip+side*.68-u*.006+UP*.005
		var right:=tip-side*.68-u*.006+UP*.003
		triangle(st,base,a,mid,.87)
		triangle(st,base,mid,b,.89)
		triangle(st,mid,a,left,.98)
		triangle(st,mid,left,tip,1.)
		triangle(st,mid,tip,right,.97)
		triangle(st,mid,right,b,.96)
		var core:=top+UP*.019
		triangle(st,core,top+u*.019,top+u.rotated(UP,TAU/petals)*.019,.4)
	return st.commit()

func plant(game,k):
	rng.seed=817369
	ring=k.ground(ring)
	material.shader=preload("res://shaders/howl_field.gdshader")
	material.set_shader_parameter("field",game.land.texture)
	var palette:=[Color("ffebc2"),Color("feae31"),Color("e34738"),Color("9474ef"),Color("e995ba"),Color("fff3e3")]
	var batches:=[[],[],[]]
	var clusters:=132 if game.xr_active() or OS.has_feature("mobile") else 358
	for j in clusters:
		var center:=Vector3(rng.randf_range(-17.,7.4),0.,rng.randf_range(3.9,21.4))
		if j<40:center=ring+Vector3(rng.randf_range(-3.,3.),0.,rng.randf_range(-2.8,2.8))
		var species:=rng.randi_range(0,5)
		for n in rng.randi_range(9,24):
			var p:=center+Vector3(rng.randfn(0.,.72),0.,rng.randfn(0.,.73))
			if game.land.path_distance(p.x,p.z)<.79 or Land.shore(p.x,p.z)<.73:continue
			var occupied:=false
			for rect:Rect2 in k.buildings.values():
				if rect.grow(.24).has_point(Vector2(p.x,p.z)):occupied=true;break
			if occupied:continue
			p=k.ground(p)
			var s:=rng.randf_range(.59,1.29)
			var tr:=Transform3D(Basis(UP,rng.randf_range(0.,TAU)).scaled(Vector3.ONE*s),p-UP*.023)
			batches[species%3].append([tr,palette[species].srgb_to_linear(),Color(rng.randf(),rng.randf(),0.)])
	for j in 3:
		var batch:=MultiMesh.new()
		batch.transform_format=MultiMesh.TRANSFORM_3D
		batch.use_colors=true
		batch.use_custom_data=true
		batch.mesh=flower([12,9,6][j])
		batch.instance_count=batches[j].size()
		for n in batch.instance_count:
			var row=batches[j][n]
			batch.set_instance_transform(n,row[0])
			batch.set_instance_color(n,row[1])
			batch.set_instance_custom_data(n,row[2])
		count+=batch.instance_count
		var inst:=MultiMeshInstance3D.new()
		inst.multimesh=batch
		inst.material_override=material
		inst.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		inst.extra_cull_margin=.72
		add_child(inst)

func begin(k):
	if active:return
	active=true
	elapsed=0.
	heading=k.yaw
	old_fov=k.lens.fov
	old_attributes=k.lens.attributes
	optics.dof_blur_far_enabled=true
	optics.dof_blur_near_enabled=true
	optics.dof_blur_amount=.096
	k.lens.attributes=optics

func stop(k):
	if not active:return
	active=false
	k.lens.fov=old_fov
	k.lens.attributes=old_attributes

func update_field(game,k,dt:float):
	material.set_shader_parameter("world_time",game.land.weather_time)
	material.set_shader_parameter("breeze",k.grasp.pressure)
	material.set_shader_parameter("walker",game.player.global_position)
	material.set_shader_parameter("hull",k.origin)
	material.set_shader_parameter("opening",game.flight.opening)
	material.set_shader_parameter("pad",k.floor_cut)
	if not active:return
	if not k.engaged() or game.xr_active() or k.cabin.active():stop(k);return
	elapsed+=dt
	var t:=elapsed
	var orbit_pose:Transform3D=k.lens.global_transform
	var u:=smoothstep(2.6,10.6,t)
	var v:=smoothstep(10.7,16.6,t)
	var a:=Basis(UP,heading)
	var target:Vector3=k.origin+UP*k.flight.height
	var close:=ring+Vector3(-2.68+minf(t,6.)*.68,.0,-1.57)
	close=k.ground(close)+UP*(.832+.055*sin(t*1.36))
	var aim:Vector3=k.ground(close+Vector3(-.09,0.,1.21))+UP*.458
	var bearing:=lerpf(.61,.32,u)+.48*v
	var dist:=lerpf(12.21,32.6,u)-14.3*v
	var wide:=target+a*Vector3(sin(bearing)*dist,1.51+4.3*u+v*3.,-cos(bearing)*dist)
	var reveal:=smoothstep(2.38,5.69,t)
	var eye:=close.lerp(wide,reveal)+UP*(sin(PI*reveal)*3.15)
	var look:Vector3=aim.lerp(target+UP*(1.7+6.98*u),reveal)
	eye.y=maxf(eye.y,Land.height_at(eye.x,eye.z)+.571)
	eye+=Vector3(.007*sin(t*3.),.006*cos(3.7*t),.004*sin(2.43*t))
	var focus:=eye.distance_to(look)
	optics.dof_blur_far_distance=focus+.22+u*8.
	optics.dof_blur_far_transition=1.46+u*22.
	optics.dof_blur_near_distance=maxf(.032,focus*.36)
	optics.dof_blur_near_transition=maxf(.08,focus*.35)
	optics.dof_blur_amount=lerpf(.104,.019,reveal)
	k.lens.fov=lerpf(33.,46.,reveal)-v*7.+.116*sin(.93*t)
	k.lens.global_position=eye
	k.lens.look_at(look,UP)
	var handback:=smoothstep(16.37,18.,t)
	k.lens.global_transform=k.lens.global_transform.interpolate_with(orbit_pose,handback)
	k.lens.fov=lerpf(k.lens.fov,old_fov,handback)
	optics.dof_blur_amount*=1.-handback
	if t>=18.:stop(k)
