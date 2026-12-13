extends Node3D
## A short score of world-space strokes. One mesh per form, shared by
## every instance. Timings are in simulation seconds, including the tails.
const Art=preload("res://scripts/world/art.gd")
const Forms=preload("res://scripts/gameplay/small_magic_forms.gd")
const OFF=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
var strip:ArrayMesh
var ink:=ShaderMaterial.new()
var crack:=ShaderMaterial.new()
var marks:Array[Dictionary]=[]
var light:=OmniLight3D.new()
var age:=0.
var colour:=Color.WHITE
var linear:=Vector3.ONE
var width_multiplier:=1.

func _ready() -> void:
	add_child(light)
	light.omni_range=7.
	light.hide()
	ink.shader=preload("res://shaders/sigil/brush.gdshader")
	ink.set_shader_parameter("field",preload("res://art/effects/jetstream.tres"))
	ink.render_priority=2
	crack.shader=preload("res://shaders/sigil/rift.gdshader")
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 73:
		for k in 5:
			st.set_uv(Vector2(float(i)/72.,k*.25))
			st.add_vertex(Vector3(i/72.,k/4.,0.))
			if i and k:
				var q:=i*5+k
				for j:int in [q-6,q-5,q,q-6,q,q-1]: st.add_index(j)
	strip=st.commit()

func clear() -> void:
	for entry in marks:
		if is_instance_valid(entry.mesh): entry.mesh.queue_free()
	marks.clear()
	age=0.
	light.hide()

func start(base:Transform3D,tint:Color) -> void:
	clear()
	global_transform=base
	colour=tint
	linear=Vector3(tint.r,tint.g,tint.b)
	light.light_color=tint
	light.visible=true

func _time(piece:MeshInstance3D,at:float,duration:float,layer:int,power:=1.) -> void:
	piece.cast_shadow=OFF
	piece.visible=false
	marks.append({"mesh":piece,"start":at,"span":duration,"layer":layer,"power":power})

func glyph(p:Vector3,start_at:float,duration:float,radius:float,n:int) -> void:
	var mesh:=Forms.seal(self,radius,0)
	mesh.position=p
	mesh.set_instance_shader_parameter("sides",float(n))
	mesh.set_instance_shader_parameter("hue",linear*1.46)
	_time(mesh,start_at,duration,1)

func stroke(p:Vector3,rotation_:Vector3,shape:Vector4,path:Vector4,kind:int,start_at:float,duration:float,opacity:=1.) -> MeshInstance3D:
	shape.w*=width_multiplier
	var mesh:=Art.model(self,strip,p,ink)
	mesh.custom_aabb=AABB(Vector3.ONE*-24.,Vector3.ONE*48.)
	mesh.rotation=rotation_
	mesh.set_instance_shader_parameter("sweep",shape)
	mesh.set_instance_shader_parameter("span",path)
	mesh.set_instance_shader_parameter("tint",linear)
	mesh.set_instance_shader_parameter("pattern",kind)
	mesh.set_instance_shader_parameter("strength",opacity)
	_time(mesh,start_at,duration,0)
	return mesh

func arc(p:Vector3,at:float,duration:float,radius:float,thickness:float,rot:Vector3,yaw:float,swing:float,lift:float) -> void:
	var params:=Vector4(yaw,swing,radius,thickness)
	stroke(p,rot,params,Vector4(lift,.41,.27,0.),0,at,duration)
	params.w*=.27
	params.z*=1.112
	stroke(p,rot+Vector3(.065,.027,.016),params,Vector4(lift,.19,.19,.37),0,at+.039,duration*.904,.86)
	params.w*=.41
	params.z*=.839
	stroke(p,rot+Vector3(.017,-.02,-.06),params,Vector4(lift-.13,.164,.17,.69),0,at+.061,duration,.82)

func bolt(p:Vector3,to:Vector3,at:float,duration:float,width:float,curl:float) -> void:
	var d:=p.direction_to(to)
	var aim:=Basis.looking_at(d,Vector3.UP if absf(d.y)<.92 else Vector3.RIGHT)
	for i in 4:
		var mesh:=stroke(p,Vector3.ZERO,Vector4(.0,.0,p.distance_to(to),width*(1. if i<2 else .42)),Vector4(.15*curl*i,.57,curl*float(i)/4.,i*.251),1,at+i*.014,duration)
		mesh.basis=aim*Basis(Vector3.BACK,PI*.5*i+.164*i)

func sunburst(at:Vector3,when:float,radius:float,duration:float,n:int,vertical:float) -> void:
	for i in n:
		var a:=i*2.39996
		var extent:=.37+.63*(.5+.5*sin(a*3.871))
		var ray:=stroke(at,Vector3(.0,-.43*cos(a),.0),
			Vector4(a,radius*extent,radius*vertical*(.46+.52*cos(a*7.14)),(.067+.29*extent)*radius),
			Vector4(sin(a),.0,.0,i*.129),2,when+.051*sin(a),duration*(.78+.19*sin(a*2.3)),.874)
		if i%2: ray.rotation.x=.27*sin(a)
	for i in 3:
		stroke(at,Vector3(.0,1.0472*i,0.),Vector4(.0,.0,radius*vertical*1.24,.236*radius),Vector4(.17,.0,.0,.17*i),2,when,duration*1.12)

func rift(game,point:Vector3,at:float,radius:float,duration:float) -> void:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var random:=RandomNumberGenerator.new()
	random.seed=7283
	var k:=0
	for i in 11:
		var a:=2.4*i
		var length:=radius*random.randf_range(.36,1.)
		var from:=point
		for n in 11:
			var u:=n/10.
			var d:=Vector3(cos(a),0.,sin(a))
			var p:=from+d*length*.099 if n>0 else from
			p.y=to_local(game._ground_point(to_global(p))).y+.045
			var side:=d.cross(Vector3.UP)*(.016+.139*(1.-u))
			for j in 2:
				st.set_uv(Vector2(u,j))
				st.add_vertex(p+side*(1. if j else -1.))
			if n:
				for idx:int in [k-2,k-1,k,k,k-1,k+1]: st.add_index(idx)
			k+=2
			a+=random.randf_range(-.49,.49)
			from=p
	var mesh:=Art.model(self,st.commit(),Vector3.ZERO,crack)
	mesh.set_instance_shader_parameter("tint",linear)
	_time(mesh,at,duration,2)

func sample(t:float,focus:Vector3,watts:float) -> void:
	age=t
	light.position=focus
	light.light_energy=maxf(.0,watts)
	light.visible=watts>.01
	for mark in marks:
		var mesh:MeshInstance3D=mark.mesh
		var u:float=(t-mark.start)/mark.span
		mesh.visible=u>0. and u<1.
		if not mesh.visible: continue
		if mark.layer==1:
			mesh.set_instance_shader_parameter("written",smoothstep(.0,.32,u))
			mesh.set_instance_shader_parameter("turn",u*.785)
			mesh.set_instance_shader_parameter("strength",.73*(1.-smoothstep(.63,.983,u)))
			mesh.scale=Vector3.ONE*(.69+.31*smoothstep(.0,.51,u))
		else:
			mesh.set_instance_shader_parameter("clock",u)
