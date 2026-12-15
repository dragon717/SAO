extends RefCounted
## Each section is a closed mesh from the edited loaf or pastry. Grip,
## elastic recovery, a broken seam and the resting plate are separate states.
const Art=preload("res://scripts/world/art.gd")
const Strands=preload("res://scripts/world/howl/strands.gd")
const UP:=Vector3.UP
const STEP:=1./120.
const TITLES:={"Bread":"面包","Toast":"黄油吐司","Slice":"草莓芝士蛋糕","Cake":"蛋糕"}
enum State {TABLE, PRESS, CARRY, FALL, SHARED, EAT, GONE}
var portions:Array[Dictionary]=[]
var crumbs:Array[Dictionary]=[]
var dishes:=[-1,-1]
var active:=-1
var deck:Node3D
var grain:=Strands.new()
var rnd:=RandomNumberGenerator.new()
var dish_pos:Array[Vector3]=[]
var rest_angle:=Basis.IDENTITY
var time:=0.
var carry:=0.
var count:=0
var stress:=0.
var torn:=0
var pressed:=0.
var rising:=false

func setup(room):
	deck=room.deck
	dish_pos=[room.pins.sideplate-UP*.028,room.pins.cakeplate-UP*.009]
	for i in 5:add_piece("Bread",str(4-i),-1)
	for pair in [["Toast",""],["Slice",""],["Cake","0"],["Cake","1"]]:
		var slot:=portions.size()
		add_piece(pair[0],pair[1],slot+1)
		add_piece(pair[0],pair[1]+"B",slot)
	grain.install(deck,"BiscuitCrumbs",116,Art.material(Color("#d9a05a"),.0),true)
	reset()

func add_piece(kind:String,suffix:String,mate:int):
	var item:MeshInstance3D=deck.get_node("Move"+kind+suffix)
	var data:=item.mesh.surface_get_arrays(0)
	var dynamic:=ArrayMesh.new()
	dynamic.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,data,[],{},Mesh.ARRAY_FLAG_USE_DYNAMIC_UPDATE)
	var bounds:=item.mesh.get_aabb()
	dynamic.custom_aabb=bounds.grow(.049)
	item.mesh=dynamic
	var softness:float={"Bread":.271,"Toast":.211,"Slice":.317,"Cake":.33}[kind]
	var spring:float={"Bread":235.,"Toast":277.,"Slice":206.,"Cake":184.}[kind]
	var portion:={"model":item,"mesh":dynamic,"rest":item.transform,"state":State.TABLE,
		"kind":kind,"mate":mate,"raw":data[Mesh.ARRAY_VERTEX],"data":data[Mesh.ARRAY_VERTEX].duplicate(),
		"soft":softness,"spring":spring,"strain":.0,"rate":.0,"dent":.0,"box":bounds,
		"site":bounds.get_center(),"top":int(kind=="Cake"),"target":Vector3.ZERO,
		"v":Vector3.ZERO,"bounces":0,"split":false,"seat":item.transform,"seated":false}
	portions.append(portion)

func reset():
	time=0.
	active=-1
	rnd.seed=16929
	dishes=[-1,-1]
	count=0
	pressed=0.
	torn=0
	carry=0.
	stress=0.
	crumbs.clear()
	grain.reset()
	for part:Dictionary in portions:
		part.state=State.TABLE
		part.seated=false
		part.model.transform=part.rest
		part.seat=part.rest
		part.model.visible=true
		part.split=false
		part.dent=0.
		part.strain=0.
		part.rate=0.
		part.v=Vector3.ZERO
		part.mesh.surface_update_vertex_region(0,0,part.raw.to_byte_array())

func selected(room) -> int:
	var best:=-1
	var range0:=1.947
	for i in portions.size():
		var part:=portions[i]
		if part.state!=State.TABLE and part.state!=State.SHARED:continue
		var obj:MeshInstance3D=part.model
		var p:Vector3=obj.position
		if room.eye.distance_squared_to(p)>3.95:continue
		# Test the actual piece under the sight line, not just the table.
		var inverse:=obj.transform.affine_inverse()
		var pt:Variant=part.box.grow(.016).intersects_ray(inverse*room.eye,inverse.basis*room.view_dir)
		if pt==null:continue
		var distance:float=room.eye.distance_to(obj.transform*pt)
		if distance<range0:
			best=i
			range0=distance
	if best>=0 and portions[best].kind=="Cake":
		var piece:=portions[best]
		var center:Vector3=piece.model.transform*piece.box.get_center()
		var dot_aim:float=room.view_dir.dot(room.eye.direction_to(center))
		for at:Vector3 in [room.pins.balcony,room.pins.pot+UP*.146,room.pins.empty_cup+UP*.033]:
			if room.view_dir.dot(room.eye.direction_to(at))>dot_aim-.00013:return -1
	if best>=0 and portions[best].kind=="Bread" and portions[best].state==State.TABLE:
		# Pull the exposed end until the next scored section tears free.
		for i in 5:
			if portions[i].state==State.TABLE:return i
	return best

func prompt(i:int) -> String:
	var part:=portions[i]
	var title:String=TITLES[part.kind]
	if part.seated or part.split:return "吃一份"+title
	if dishes[part.top]>=0:return "吃小碟里的"+TITLES[portions[dishes[part.top]].kind]
	return "分一块"+title

func begin(game,i:int):
	if active>=0:return
	var part:=portions[i]
	if not part.seated and not part.split and dishes[part.top]>=0:
		i=dishes[part.top]
		part=portions[i]
	if part.state not in [State.TABLE,State.SHARED]:return
	active=i
	time=0.
	part.seat=part.model.transform
	part.state=State.EAT if part.seated or part.split else State.PRESS
	part.rate=.0
	part.bounces=0
	game.sound.field.hit(&"ink",part.model.global_position,-16.,.93+part.soft,1.42)

func deform(part:Dictionary,load:float,dt:float):
	# A damped compression mode with a local fingertip dent. The crust
	# spreads, while a frosted top recovers more slowly than the crumb.
	var k:float=part.spring
	part.rate+=(k*(load*part.soft-part.strain)-sqrt(k)*1.395*part.rate)*dt
	part.strain=clampf(part.strain+part.rate*dt,-.086,part.soft*1.13)
	pressed=maxf(pressed,part.strain)
	var box:AABB=part.box
	var center:=box.get_center()
	var vertices:PackedVector3Array=part.data
	var raw:PackedVector3Array=part.raw
	var h:=maxf(.001,box.size.y)
	var height:float=part.strain
	for j in vertices.size():
		var v:=raw[j]
		var u:=(v-center)/box.size
		var finger:=exp(-10.3*((u.x-.064)*(u.x-.064)+(u.z-.1)*(u.z-.1)))
		var t:=clampf((v.y-box.position.y)/h,0.,1.)
		var band:=sin(PI*t)
		var bulge:=height*(.061+.409*band)
		if absf(part.seat.basis.x.y)>.7 or (part.state==State.FALL and part.kind=="Bread"):
			v.x-=height*box.size.x*(u.x+.5)*(.523+.674*finger)
		else:v.y-=height*h*t*(.523+.674*finger)
		v.x+=(v.x-center.x)*bulge-.006*height*t
		v.z+=(v.z-center.z)*bulge*.91
		vertices[j]=v
	part.data=vertices
	part.mesh.surface_update_vertex_region(0,0,vertices.to_byte_array())

func shed(_part:Dictionary,p:Vector3,base:float,n:int):
	for i in n:
		if crumbs.size()>=104:crumbs.pop_front()
		var speed:=Vector3(rnd.randf_range(-.39,.39),rnd.randf_range(.124,.694),rnd.randf_range(-.48,.48))
		crumbs.append({"at":p,"v":speed,"r":rnd.randf_range(.0017,.0047),"floor":base,"settled":false})

func split(game,part:Dictionary):
	part.state=State.CARRY
	part.split=true
	part.v=Vector3.ZERO
	if part.mate>=0:portions[part.mate].split=true
	var q:Vector3=dish_pos[part.top]
	# Pick a stable support face, then solve its contact height after rotation.
	var half:Vector3=part.box.get_center()
	rest_angle=Basis(UP,-.324 if part.top==1 else .229)
	if part.kind=="Bread":
		rest_angle=Basis(UP,-.038)*Basis(Vector3.BACK,PI*.5)
	var lowest:=1.
	for point:Vector3 in part.raw:lowest=minf(lowest,(rest_angle*point).y)
	var middle:=rest_angle*half
	part.target=q-Vector3(middle.x,lowest-.003,middle.z)
	dishes[part.top]=active
	torn+=1
	game.sound.field.hit(&"ink",part.model.global_position,-12.,1.41,1.44)
	shed(part,part.model.position+half,part.rest.origin.y+part.box.position.y,8 if part.kind=="Slice" else 12)
	time=0.

func simulate(game,part:Dictionary,forces,dt:float):
	time+=dt
	var model:MeshInstance3D=part.model
	var motion:=0.
	var base:Transform3D=part.seat
	var center:Vector3=part.box.get_center()
	match part.state:
		State.PRESS:
			var u:=smoothstep(.0,.245,time)
			motion=u
			model.position=base.origin+Vector3((.021 if part.kind=="Bread" else -.013)*u*u,.002*u,.006*u)
			model.rotation.z=-.083*u
			stress=u*u
			if time>.274:split(game,part)
		State.CARRY:
			var u:=smoothstep(0.,.495,time)
			motion=.274
			var reach:Vector3=part.target+UP*.083
			var twist:=smoothstep(.15,.98,u)
			var contact:=base.origin+Vector3(.021 if part.kind=="Bread" else -.013,.002,.006)
			model.position=contact.lerp(reach,u)+Vector3(.025,.214,.0)*sin(PI*u)
			model.basis=Basis(Vector3.BACK,-.083*(1.-twist)-.119*sin(u*PI))*base.basis.slerp(rest_angle,twist)
			if time>.494:
				part.state=State.FALL
				part.v=Vector3(-.009,-.081,.017)
				time=0.
		State.FALL:
			var accel:Vector3=forces.at(model.position,part.v)
			part.v+=dt*accel
			model.position+=dt*part.v
			if model.position.y<=part.target.y and part.v.y<=0.:
				model.position.y=part.target.y
				var hit:float=absf(part.v.y)
				if part.bounces==0:
					game.sound.field.hit(&"ink",model.global_position,-22.,.784,.87)
					shed(part,model.position+center,dish_pos[part.top].y,5)
				part.v*=Vector3(.06,-.08,.06)
				part.rate+=hit*part.soft*9.
				part.bounces+=1
			if time>.509:
				part.state=State.SHARED
				part.seated=true
				model.basis=rest_angle
				part.seat=model.transform
				active=-1
		State.EAT:
			var view:Transform3D=game.xr.head.global_transform if game.xr_active() else game.player.eye.global_transform
			var face:Vector3=deck.to_local(view*Vector3(.12,-.139,-.159))
			var u:=smoothstep(.072,.741,time)
			motion=.46+.4*sin(time*6.22)
			model.basis=Basis(Vector3.BACK,-.126*u)*base.basis
			model.position=base.origin.lerp(face-model.basis*center,u)+UP*.154*sin(PI*u)
			if time>.687:
				game.sound.field.hit(&"ink",model.global_position,-17.,1.11,.98)
				model.hide()
				if dishes[part.top]==active:dishes[part.top]=-1
				part.state=State.GONE
				count+=1
				active=-1
	if active>=0:deform(part,motion,dt)
	else:
		part.mesh.surface_update_vertex_region(0,0,part.raw.to_byte_array())
		part.strain=0.
		part.rate=0.

func step(game,forces,dt:float):
	if active<0 and not rising:return
	carry=minf(.072,carry+dt)
	while carry>=STEP:
		carry-=STEP
		if active>=0:simulate(game,portions[active],forces,STEP)
		for crumb:Dictionary in crumbs:
			if crumb.settled:continue
			crumb.v+=forces.gravity*STEP
			crumb.at+=crumb.v*STEP
			if crumb.at.y<crumb.floor+crumb.r and crumb.v.y<0.:
				crumb.at.y=crumb.floor+crumb.r
				crumb.v*=Vector3(.44,-.19,.44)
				if crumb.v.y<.036:crumb.settled=true
	rising=false
	grain.start()
	for crumb:Dictionary in crumbs:
		if not crumb.settled:rising=true
		grain.dot(crumb.at,crumb.r,Vector3(.38*crumb.r,0.,0.))
	grain.finish()

