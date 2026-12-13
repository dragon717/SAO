extends Node3D
## A palm-sized lantern swift. Each articulated part is a single coloured mesh.
const BLUE:=Color("#175273")
const JADE:=Color("#3ebebb")
const IVORY:=Color("#fff1d2")
const GOLD:=Color("#ffae38")
const INK:=Color("#122235")
var head:=Node3D.new()
var wings:Array[Node3D]=[]
var eyes:Array[Node3D]=[]
var tail:=Node3D.new()
var ball:=SphereMesh.new()
var plumage:=ShaderMaterial.new()
var feather:=SurfaceTool.new()
var light:=OmniLight3D.new()

func _ready() -> void:
	ball.radius=1
	ball.height=2
	ball.radial_segments=16
	ball.rings=8
	plumage.shader=preload("res://shaders/feather.gdshader")
	feather.begin(Mesh.PRIMITIVE_TRIANGLES)
	_oval(Vector3.ZERO,Vector3(.054,.05,.075),BLUE)
	_oval(Vector3(0,-.013,.019),Vector3(.052,.047,.060),IVORY)
	_oval(Vector3(0,.019,.02),Vector3(.057,.023,.059),GOLD)
	for side in [-1.,1.]:
		_oval(Vector3(.018*side,-.056,.021),Vector3(.008,.005,.016),GOLD)
	_finish(self)
	add_child(head)
	head.position=Vector3(0,.047,.032)
	_oval(Vector3.ZERO,Vector3(.059,.052,.05),BLUE)
	_oval(Vector3(0,-.008,.019),Vector3(.057,.043,.043),IVORY)
	_oval(Vector3(0,-.012,.064),Vector3(.011,.007,.014),GOLD)
	for side in [-1.,1.]:
		_oval(Vector3(.039*side,-.016,.049),Vector3(.012,.005,.004),Color("#ee8d54"),-.14*side)
		_oval(Vector3(.026*side,.034,-.013),Vector3(.012,.045,.011),JADE,-.55*side,-.68)
		_oval(Vector3(.041*side,.058,-.03),Vector3(.009,.019,.008),GOLD,-.55*side,-.68)
		var eye:=Node3D.new()
		head.add_child(eye)
		eye.position=Vector3(.027*side,.001,.057)
		eyes.append(eye)
	_finish(head)
	for eye in eyes:
		_oval(Vector3.ZERO,Vector3(.008,.011,.006),INK)
		_oval(Vector3(-.001,.004,.005),Vector3.ONE*.0028,Color.WHITE)
		_finish(eye)
	for side in [-1.,1.]:
		var wing:=Node3D.new()
		add_child(wing)
		wings.append(wing)
		wing.position=Vector3(.039*side,.015,.008)
		for j in 5:
			var base:=Vector3(side*(.068-.008*j),.008-.004*j,-.010-.016*j)
			_oval(base,Vector3(.085-j*.009,.009,.018),[GOLD,JADE,JADE,BLUE,BLUE][j],.11*side,0.,side*(.12+j*.135))
		_oval(Vector3(.035*side,.014,-.016),Vector3(.055,.014,.045),BLUE,.11*side)
		_finish(wing)
	for side in [-1.,1.]:
		_oval(Vector3(.028*side,0,-.064),Vector3(.014,.008,.076),JADE,0.,0.,-.36*side)
		_oval(Vector3(.045*side,0,-.116),Vector3(.011,.008,.028),GOLD,0.,0.,-.36*side)
	add_child(tail)
	tail.position=Vector3(0,0,-.041)
	_finish(tail)
	var lantern:=MeshInstance3D.new()
	lantern.position=Vector3(0,-.015,.075)
	lantern.mesh=ball
	lantern.scale=Vector3(.011,.016,.011)
	lantern.material_override=preload("res://scripts/world/art.gd").material(Color("#ffc751"),.12,.87)
	add_child(lantern)
	add_child(light)
	light.position=Vector3(0,-.045,.059)
	light.light_color=Color("#ffbd57")
	light.omni_range=.46
	light.shadow_enabled=false

func _oval(at:Vector3,r:Vector3,c:Color,roll:=0.,pitch:=0.,yaw:=0.) -> void:
	var basis:=Basis.from_euler(Vector3(pitch,yaw,roll))*Basis.from_scale(r)
	var normals:=basis.inverse().transposed()
	var mesh:=ball.get_mesh_arrays()
	feather.set_color(c)
	for n in mesh[Mesh.ARRAY_INDEX]:
		feather.set_normal((normals*mesh[Mesh.ARRAY_NORMAL][n]).normalized())
		feather.add_vertex(at+basis*mesh[Mesh.ARRAY_VERTEX][n])

func _finish(parent:Node3D) -> void:
	var part:=MeshInstance3D.new()
	feather.index()
	part.mesh=feather.commit()
	part.material_override=plumage
	parent.add_child(part)
	feather.begin(Mesh.PRIMITIVE_TRIANGLES)

func pose(t:float,flying:float,pet:float) -> void:
	var flap:=sin(t*32.)*.85+.22
	for j in wings.size():
		var side:=float(j*2-1)
		wings[j].rotation=Vector3(0,side*1.17*(1.-flying),side*lerpf(-.42,flap,flying))
	head.rotation=Vector3(-.115+.05*sin(t*3.)+.26*pet,.19*sin(t*1.8),.09*sin(t*2.1)+.16*pet)
	tail.rotation.x=.19*sin(t*5.)-.12
	var blink:=smoothstep(.0,.083,absf(fposmod(t,3.7)-1.51))
	for eye in eyes: eye.scale.y=lerpf(.12,1.,blink*(1.-pet))
	light.light_energy=.018+.003*sin(5.*t)+pet*.016
