extends Node3D
## The island local. Body sections ride independent pairs of bogies.
## Physical seats are addressed in the car's local metre coordinates.
const Batch=preload("res://scripts/world/palette_batch.gd")
const Art=preload("res://scripts/world/art.gd")
const BLUE:="#197691"
const WHITE:="#f8edca"
const IRON:="#293b44"
const TIMBER:="#87452f"
const BRONZE:="#d49547"
const SEAT:="#1a637a"
const HALF:=6.74
const SEPARATION:=7.12
const SPEED:=13.2
const BOARDING:=11.
const SEAT_POSE:=Vector3(-.307,.894,-1.91)
var route
var cars:Array[Node3D]=[]
var doors:Array[Node3D]=[]
var windows:Array[MeshInstance3D]=[]
var cabins:Array[Node3D]=[]
var chime:=Node3D.new()
var curtains:=ShaderMaterial.new()
var glass:=ShaderMaterial.new()
var lamp:=OmniLight3D.new()
var stopped:=BOARDING
var station:=0.
var speed:=0.
var clock:=0.
var laps:=0
var riding:=false
var old_yaw:=0.
var view_restore:=false
var seats:=[SEAT_POSE,Vector3(.08,.901,-4.91),Vector3(.67,.87,2.03)]
var angles:=[1.343,0.,-1.32]
var seat:=0

func build(path) -> void:
	route=path
	glass.shader=preload("res://shaders/coast/glazing.gdshader")
	glass.set_shader_parameter("sky_map",preload("res://art/world/updraft.png"))
	curtains.shader=preload("res://shaders/coast/linen.gdshader")
	for i in 2:
		var car:=Node3D.new()
		add_child(car)
		cars.append(car)
		var inside:=Node3D.new()
		car.add_child(inside)
		cabins.append(inside)
		_carriage(car,i)
		_interior(inside,i)
	cars[0].add_child(lamp)
	lamp.position=Vector3(.0,2.73,-2.31)
	lamp.omni_range=4.1
	lamp.light_color=Color("#ffd2a0")
	lamp.light_energy=1.01
	present()

func _carriage(parent:Node3D,i:int) -> void:
	var b:=Batch.new()
	b.block(Vector3(0,.775,0),Vector3(2.96,.35,13.51),IRON)
	b.block(Vector3(0,.978,0),Vector3(2.934,.088,13.44),"#a46c45")
	b.block(Vector3(0,3.576,0),Vector3(2.928,.13,13.48),"#a8b4ac")
	b.add("rod",Vector3(.0,3.598,0.),Vector3(2.98,13.42,.41),"#7b8788",Basis(Vector3.RIGHT,PI*.5))
	for z:float in [-4.47,-1.69,1.69,4.47]:
		b.block(Vector3(0,3.837,z),Vector3(1.393,.261,1.308),"#536473")
		for v in 6: b.block(Vector3(0,3.975,z-.5+.2*v),Vector3(1.205,.028,.08),"#9fa7a2")
		for side:float in [-1.,1.]:
			var wheel:=Vector3(1.146*side,.537,z)
			b.rod(wheel-Vector3.RIGHT*.211,wheel+Vector3.RIGHT*.211,.337,IRON)
			b.rod(wheel-Vector3.RIGHT*.231,wheel+Vector3.RIGHT*.231,.172,"#675e54")
	for side:float in [-1.,1.]:
		var x:=side*1.449
		b.block(Vector3(x,.72,0),Vector3(.108,.31,13.36),BLUE)
		b.block(Vector3(x,3.41,0),Vector3(.124,.307,13.43),WHITE)
		b.block(Vector3(x,3.574,0),Vector3(.173,.089,13.6),IRON)
		b.block(Vector3(x,3.274,0),Vector3(.132,.048,13.42),BRONZE)
		for section:Array in [[-.0,8.32],[-6.05,1.38],[6.05,1.38]]:
			var z:float=section[0]
			var len_:float=section[1]
			for band:Array in [[1.369,.987,BLUE],[1.872,.048,"#f7b660"],[1.997,.212,WHITE]]:
				b.block(Vector3(x,band[0],z),Vector3(.112,band[1],len_),band[2])
			b.block(Vector3(x,2.053,z),Vector3(.179,.073,len_),IRON)
			var count:=6 if z==0. else 1
			for n in count+1:
				var pos:=z-len_*.5+len_*n/count
				b.block(Vector3(x,2.666,pos),Vector3(.127,1.26,.157),WHITE)
				b.block(Vector3(x+side*.011,2.653,pos),Vector3(.119,1.16,.188),IRON)
			var pane:=QuadMesh.new()
			pane.size=Vector2(len_,1.133)
			var w:=Art.model(parent,pane,Vector3(x,2.657,z),glass)
			w.rotation.y=side*PI*.5
			w.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			windows.append(w)
		for d:float in [-1.,1.]:
			var node:=Node3D.new()
			parent.add_child(node)
			node.position=Vector3(x+side*.082,0,d*4.76)
			doors.append(node)
			var gate:=Batch.new()
			gate.block(Vector3(0,1.382,0),Vector3(.072,.938,1.189),"#216882")
			gate.block(Vector3(0,1.992,0),Vector3(.09,.279,1.19),WHITE)
			gate.block(Vector3(0,2.665,0),Vector3(.046,1.07,1.117),"#3b6074")
			gate.block(Vector3(0,3.164,0),Vector3(.064,.23,1.166),WHITE)
			for u:float in [-1.,0.,1.]:
				gate.block(Vector3(0,2.237,u*.54),Vector3(.082,2.08,.088),WHITE)
			gate.flush(node)
			b.block(Vector3(x,.771,4.76*d),Vector3(.38,.113,1.3),"#d7a05b")
		b.rod(Vector3(x,3.59,-6.677),Vector3(x,3.59,6.677),.071,"#556667")
	for end:float in [-1.,1.]:
		var z:=HALF*end
		b.block(Vector3(0,1.352,z),Vector3(2.914,1.246,.143),BLUE)
		b.block(Vector3(0,1.864,z+.005*end),Vector3(2.92,.061,.156),BRONZE)
		b.block(Vector3(0,2.012,z),Vector3(2.937,.20,.161),WHITE)
		b.block(Vector3(0,3.341,z),Vector3(2.918,.353,.195),WHITE)
		b.block(Vector3(0,.78,z),Vector3(2.768,.28,.385),IRON)
		for x:float in [-1.367,-.432,.432,1.367]:
			b.block(Vector3(x,2.643,z),Vector3(.145,1.148,.155),WHITE)
		for x:float in [-.91,0.,.91]:
			if i==0 and end<0.:
				var glass_front:=QuadMesh.new()
				glass_front.size=Vector2(.822,1.095)
				var pane:=Art.model(parent,glass_front,Vector3(x,2.649,z),glass)
				pane.cast_shadow=OFF
				windows.append(pane)
			else:
				b.block(Vector3(x,2.649,z),Vector3(.811,1.093,.094),"#233c4a")
		for side:float in [-1.,1.]:
			var p:=Vector3(side,1.506,z+end*.102)
			b.rod(p,p+Vector3.BACK*end*.062,.194,IRON)
			b.rod(p+Vector3.BACK*end*.063,p+Vector3.BACK*end*.088,.148,"#fffacf" if end<0. else "#dc6339")
			b.block(Vector3(1.426*side,2.096,z),Vector3(.117,2.83,.15),WHITE)
			b.bar(Vector3(.729*side,2.173,z+.083*end),Vector3(.894*side,2.806,z+.083*end),.028,.026,IRON)
		b.block(Vector3(0,3.357,z+.119*end),Vector3(1.32,.276,.09),IRON)
		if (i==0 and end<0.) or (i==1 and end>0.):
			Batch.signboard(parent,"风 见   ·   澜 屿",Vector3(0,3.35,z+end*.178),PI if end<0. else 0.,.138,Color("#ffe4a8"))
		b.block(Vector3(0,1.01,z+.22*end),Vector3(.29,.218,.351),IRON)
	b.flush(parent)

func _interior(parent:Node3D,i:int) -> void:
	var b:=Batch.new()
	for side:float in [-1.,1.]:
		var x:=1.366*side
		b.block(Vector3(x,1.614,0),Vector3(.065,.845,8.33),"#bf8450")
		for strip in range(5):
			b.block(Vector3(x-.039*side,1.32+.132*strip,0),Vector3(.021,.01,8.372),"#714a37")
		b.block(Vector3(1.272*side,2.073,0),Vector3(.264,.114,8.362),TIMBER)
		b.block(Vector3(.84*side,3.186,0),Vector3(.42,.062,8.6),"#715241")
		b.rod(Vector3(.55*side,3.081,-4.),Vector3(.55*side,3.081,4.),.032,"#e4cd94")
		for j in range(-5,6,2):
			var cord:=Vector3(.55*side,3.062,.639*j)
			b.block(cord-Vector3.UP*.106,Vector3(.034,.266,.05),"#775035")
			b.add("loop",cord-Vector3.UP*.32,Vector3(.222,.149,.212),"#ffedce",Basis(Vector3.RIGHT,PI*.5))
		for zs:float in [-3.64,-.822,1.68,3.49]:
			var centre:=Vector3(.889*side,1.419,zs)
			b.block(centre-Vector3.UP*.242,Vector3(1.004,.41,.465),TIMBER)
			b.block(centre,Vector3(1.04,.174,.55),SEAT)
			b.oval(centre+Vector3.UP*.062,Vector3(1.066,.152,.572),"#247b89")
			var back:=centre+Vector3(0,.432,.302)
			b.block(back,Vector3(1.025,.85,.186),SEAT,Basis(Vector3.RIGHT,.107))
			b.block(back+Vector3.UP*.283,Vector3(.729,.279,.204),"#eadfbd",Basis(Vector3.RIGHT,.107))
			b.rod(centre+Vector3(-.512*side,.16,-.233),centre+Vector3(-.512*side,.16,.36),.039,TIMBER)
		var fabric:=_drape()
		for j in range(-3,4):
			var pos:=Vector3(1.29*side,3.283,1.392*j)
			var cloth:=Art.model(parent,fabric,pos,curtains)
			cloth.rotation.y=0. if side<0. else PI
			cloth.cast_shadow=OFF
	var timber:=ShaderMaterial.new()
	timber.shader=preload("res://shaders/coast/wood.gdshader")
	timber.set_shader_parameter("field",preload("res://art/effects/jetstream.tres"))
	var oak:=Batch.new(timber)
	var table:=Vector3(-1.029,2.041,-2.073)
	oak.block(table,Vector3(.612,.054,1.29),"#da934b")
	oak.block(table-Vector3.UP*.059,Vector3(.578,.066,1.253),TIMBER)
	oak.block(Vector3(0,1.969,-6.48),Vector3(2.74,.17,.412),"#985331")
	oak.flush(parent,false)
	if i==0:
		b.block(Vector3(.448,2.1,-6.498),Vector3(.65,.163,.205),IRON)
		for k in 7:
			b.rod(Vector3(.214+.078*k,2.182,-6.456),Vector3(.214+.078*k,2.2,-6.456),.023,["#68dcc0","#efce83","#ef9e57"][k%3])

	for j in 3:
		var v:=table+Vector3(-.009,.05+j*.052,-.321)
		b.block(v,Vector3(.311,.043,.211),"#ffe7b6",Basis(Vector3.UP,.13*j))
		b.block(v+Vector3.UP*.022,Vector3(.322,.008,.219),["#734534","#266777","#b75b39"][j],Basis(Vector3.UP,.13*j))
	b.block(table+Vector3(.119,.03,.016),Vector3(.178,.003,.32),"#ffffc9",Basis(Vector3.UP,-.43))
	var ticket:=Batch.signboard(parent,"风见 — 澜屿    01",table+Vector3(.118,.034,.018),.0,.026,Color("#285668"))
	ticket.rotation=Vector3(-PI*.5,-.43,PI*.5)
	var vase:=table+Vector3(.009,.029,.269)
	b.rod(vase,vase+Vector3.UP*.164,.083,"#24667f","taper")
	b.rod(vase+Vector3.UP*.126,vase+Vector3.UP*.252,.046,"#347f9d")
	for j in 9:
		var f:=vase+Vector3(cos(2.399*j)*.126,.431+.052*sin(j*3.41),sin(2.399*j)*.116)
		b.rod(vase+Vector3.UP*.224,f,.004,"#517c46")
		for k in 5:
			b.add("bud",f+Vector3(.019*cos(1.257*k),.008,.019*sin(1.257*k)),Vector3(.037,.034,.022),"#fffada")
		b.add("bud",f+Vector3.UP*.019,Vector3.ONE*.026,"#ffba28")
	b.flush(parent,false)
	if i==0:
		parent.add_child(chime)
		chime.position=Vector3(-1.184,3.099,-2.298)
		b.rod(Vector3.ZERO,Vector3.DOWN*.096,.005,BRONZE)
		b.oval(Vector3.DOWN*.15,Vector3(.147,.119,.146),"#66cfde")
		b.add("loop",Vector3.DOWN*.172,Vector3(.15,.056,.15),WHITE)
		b.rod(Vector3.DOWN*.16,Vector3.DOWN*.302,.003,BRONZE)
		b.block(Vector3.DOWN*.367,Vector3(.008,.146,.056),"#f8ebb9")
		b.flush(chime,false)

const OFF=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
func _drape() -> ArrayMesh:
	var st:=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for k in 18:
		var u:=k/17.
		for j in 27:
			var v:=j/26.
			st.set_uv(Vector2(v,u))
			st.set_normal(Vector3.RIGHT)
			st.add_vertex(Vector3(0.,-u*1.173,(v-.5)*(.273-.146*sin(u*PI))))
			if k and j:
				var x:=k*27+j
				for idx:int in [x-28,x-27,x,x-28,x,x-1]: st.add_index(idx)
	return st.commit()

func present() -> void:
	for i in 2:
		var tr:Transform3D=route.pose(station+(SEPARATION if i==0 else -SEPARATION),4.7)
		tr.origin.y+=.055+(.011*sin(station*2.531)+.007*sin(station*6.1))*speed/SPEED
		cars[i].transform=tr
	var openness:=smoothstep(.3,1.49,stopped)
	for i in doors.size():
		var side:float=1. if i%2 else -1.
		doors[i].position.z=side*(4.76-1.287*openness) if doors[i].position.x<0. else side*4.76
	curtains.set_shader_parameter("tick",clock)
	curtains.set_shader_parameter("wind",.39+.58*speed/SPEED+.13*sin(clock))
	chime.rotation.z=.062*sin(clock*3.)+.147*speed/SPEED*sin(clock*5.27)
	chime.rotation.x=.052*cos(clock*3.73)
	lamp.visible=riding
	for w in windows: w.visible=not riding

func advance(dt:float) -> void:
	clock+=dt
	if stopped>0.:
		stopped=maxf(0.,stopped-dt)
		speed=0.
	else:
		var distance:float=route.length-station
		speed=minf(SPEED,minf(speed+dt*3.25,maxf(.82,sqrt(distance*6.4))))
		station+=speed*dt
		if station>=route.length:
			station=0.
			laps+=1
			speed=0.
			stopped=BOARDING
	present()

func snapshot() -> Array:
	return [stopped,station,speed,clock,laps]

func restore(data:Array) -> void:
	stopped=data[0]
	station=data[1]
	speed=data[2]
	clock=data[3]
	laps=data[4]
	present()
