extends Node3D
## A ribbon of water with a continuous moving frame. The crown, whiskers
## and cheek fins ride the first frame instead of following the camera.
const Art=preload("res://scripts/world/art.gd")
const FORM=preload("res://shaders/sky_rite/current.gdshader")
const COUNT:=53
const SIDES:=16
const OFF=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
var surface:=ShaderMaterial.new()
var head_ink:=ShaderMaterial.new()
var head:=Node3D.new()
var orbit:=Curve3D.new()
var fall:=Curve3D.new()
var snake:=Curve3D.new()
var neck:MeshInstance3D
var spine:=PackedVector4Array()
var frames:=PackedVector4Array()
var builder:=SurfaceTool.new()
var index:=0
var batch:=SurfaceTool.new()

func _ready() -> void:
	for m in [surface,head_ink]:
		m.shader=FORM
		m.set_shader_parameter("field",preload("res://art/effects/jetstream.tres"))
	head_ink.set_shader_parameter("swimmer",false)
	add_child(head)
	_build_spine()
	_profile()
	_path(orbit,[Vector3(-8,9,-5),Vector3(-8,3,-8),Vector3(-4,-3,-7),Vector3(3,-2,-7),Vector3(7,1,-6),Vector3(4.5,4,-5.8),Vector3(-1.,3.3,-5.7),Vector3(-5.4,1.2,-3.4),Vector3(-4.,-2.7,-2.8),Vector3(1.4,-4.,-3.9),Vector3(5.8,-2.2,-6.4),Vector3(6.1,.4,-8.6),Vector3(3.,1.,-12.),Vector3(-.4,-6.3,-14.),Vector3(0,-15,-16.)])
	_path(fall,[Vector3(-6,34,-1),Vector3(5,27,2),Vector3(6,19,0),Vector3(-4.,16,-2.),Vector3(-5.,11.,-.7),Vector3(3.6,9.6,1.),Vector3(4.2,6.2,1.45),Vector3(.6,4.4,.7),Vector3(-1.1,1.9,.32),Vector3(0.,-.88,.0),Vector3(-.3,-13.2,0.)])
	_path(snake,[Vector3(-4,-.33,2),Vector3(-3.25,1.4,-.12),Vector3(-.96,2.69,-2.37),Vector3(2.66,2.05,-1.47),Vector3(2.14,.89,.22),Vector3(-1.56,1.81,1.12),Vector3(-2.9,2.8,-2.18),Vector3(-1.65,1.62,-5.1),Vector3(0.,1.01,-7.81),Vector3(.0,-1.2,-13.)])
	hide()

func _path(c:Curve3D,ps:Array) -> void:
	c.bake_interval=.14
	for i in ps.size():
		var tangent:Vector3=(ps[mini(i+1,ps.size()-1)]-ps[maxi(i-1,0)])/6.
		c.add_point(ps[i],-tangent,tangent)

func _build_spine() -> void:
	spine.resize(COUNT)
	frames.resize(COUNT)
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in COUNT:
		for j in SIDES+1:
			st.set_uv(Vector2(float(i)/(COUNT-1),float(j)/SIDES))
			st.set_normal(Vector3.UP)
			st.add_vertex(Vector3(float(i),0.,float(j)))
			if i>0 and j>0:
				var k:=i*(SIDES+1)+j
				for v:int in [k-SIDES-2,k-SIDES-1,k,k-SIDES-2,k,k-1]: st.add_index(v)
	neck=Art.model(self,st.commit(),Vector3.ZERO,surface)
	neck.custom_aabb=AABB(Vector3(-38,-38,-38),Vector3.ONE*76.)
	neck.cast_shadow=OFF

func _ellipsoid(p:Vector3,size_:Vector3,angle:=.0) -> void:
	var ball:=SphereMesh.new()
	ball.radius=1.
	ball.height=2.
	ball.radial_segments=18
	ball.rings=9
	batch.append_from(ball,0,Transform3D(Basis(Vector3.BACK,angle).scaled_local(size_),p))

func _fin(points:Array,radii:Array) -> void:
	const N:=8
	var normal:=Vector3.UP
	for i in points.size():
		var slope:Vector3=(points[mini(i+1,points.size()-1)]-points[maxi(i-1,0)]).normalized()
		if absf(normal.dot(slope))>.987: normal=Vector3.RIGHT
		var crosswise:=slope.cross(normal).normalized()
		normal=crosswise.cross(slope).normalized()
		for j in N:
			var a:=TAU*j/N
			var n:=normal*cos(a)+crosswise*sin(a)
			builder.set_normal(n)
			builder.set_uv(Vector2(float(i)/points.size(),float(j)/N))
			builder.add_vertex(points[i]+n*radii[i])
			if i>0:
				var x:=index+j
				var y:=index+(j+1)%N
				for v:int in [x-N,y-N,y,x-N,y,x]: builder.add_index(v)
		index+=N

func _profile() -> void:
	builder.begin(Mesh.PRIMITIVE_TRIANGLES)
	batch.begin(Mesh.PRIMITIVE_TRIANGLES)
	_ellipsoid(Vector3(.0,.0,0),Vector3(.84,.78,.95))
	_ellipsoid(Vector3(.0,-.11,-.88),Vector3(.563,.405,.93))
	_ellipsoid(Vector3(.0,-.06,-1.56),Vector3(.54,.319,.41))
	_ellipsoid(Vector3(0.,-.582,-.95),Vector3(.49,.15,.86))
	var pupils:=Art.material(Color("#322134"),.16,.08)
	var spark:=Art.material(Color("#ffffc3"),.02,1.23)
	for s:float in [-1.,1.]:
		_ellipsoid(Vector3(.58*s,.299,-.53),Vector3(.355,.196,.55),s*.38)
		_ellipsoid(Vector3(.548*s,-.132,-.27),Vector3(.36,.35,.65))
		_fin([Vector3(.48*s,.5,-.03),Vector3(.71*s,.97,.42),Vector3(.758*s,1.29,.94),Vector3(1.026*s,1.585,1.38)],[.22,.15,.074,.003])
		_fin([Vector3(.717*s,.93,.38),Vector3(1.06*s,1.14,.49),Vector3(1.267*s,1.39,.86)],[.126,.07,.003])
		_fin([Vector3(.37*s,.01,-1.46),Vector3(.795*s,-.041,-1.673),Vector3(1.69*s,.12,-1.61),Vector3(2.05*s,.628,-1.33),Vector3(2.41*s,.789,-.62),Vector3(2.61*s,.64,.25)],[.065,.053,.045,.032,.019,.002])
		for i in 5:
			var h:=.59-i*.221
			_fin([Vector3(.531*s,h,-.235),Vector3(.87*s,h*1.1,.164),Vector3((1.12+.17*sin(i*1.46))*s,h*1.77,.601),Vector3(1.38*s,h*2.2,.883+.3*sin(i)),Vector3(1.2*s,h*2.48+.23,1.25+.21*sin(i))],[.184,.232,.164,.096,.001])
		for config:Array in [
			[Vector3(.703*s,.134,-.841),Vector3(.14,.109,.201),pupils],
			[Vector3(.75*s,.163,-.943),Vector3(.088,.07,.109),spark],
			[Vector3(.275*s,.085,-1.846),Vector3(.115,.051,.056),pupils]]:
			var part:=Art.gem(head,config[0],config[1],config[2],9)
			part.cast_shadow=OFF
		for i in 3:
			var fang:=Art.spindle(head,Vector3(.373*s,-.408,-1.52+.24*i),.073,.002,.251,spark,8)
			fang.cast_shadow=OFF
	batch.append_from(builder.commit(),0,Transform3D.IDENTITY)
	var body:=Art.model(head,batch.commit(),Vector3.ZERO,head_ink)
	body.cast_shadow=OFF
	var inner:=Art.gem(head,Vector3(.0,-.442,-1.18),Vector3(.438,.18,.537),pupils,12)
	inner.cast_shadow=OFF

func show_path(c:Curve3D,fraction:float,reach:float,thickness:float,age:float,gold:float) -> void:
	visible=thickness>.01
	if not visible: return
	var length:=c.get_baked_length()
	var distance:=clampf(fraction*length,.03,length)
	var tail:=minf(distance,reach)
	var previous:=Vector3.ZERO
	var edge:=Vector3.RIGHT
	var origin:=c.sample_baked(distance,true)
	var direction:=c.sample_baked(distance-.028,true).direction_to(origin)
	edge=direction.cross(Vector3.UP).normalized()
	if edge.length_squared()<.9: edge=Vector3.RIGHT
	head.position=origin
	head.basis=Basis.looking_at(direction,edge.cross(direction).normalized()).scaled_local(Vector3.ONE*(thickness*1.02))
	for i in COUNT:
		var u:=float(i)/(COUNT-1)
		var point:=c.sample_baked(distance-u*tail,true)
		var tangent:Vector3=-direction if i==0 else previous.direction_to(point)
		edge=edge.slide(tangent).normalized()
		var radius:=thickness*pow(1.-u,.56)*(.73+.084*sin(u*22.-age*8.))
		spine[i]=Vector4(point.x,point.y,point.z,maxf(.002,radius))
		frames[i]=Vector4(edge.x,edge.y,edge.z,.19*sin(11.*u+age))
		previous=point
	surface.set_shader_parameter("spine",spine)
	surface.set_shader_parameter("axis",frames)
	for m in [surface,head_ink]:
		m.set_shader_parameter("gold",gold)
		m.set_shader_parameter("age",age)
